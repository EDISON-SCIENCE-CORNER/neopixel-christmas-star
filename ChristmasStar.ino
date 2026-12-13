/*
  Christmas Star - WS2812 on Waveshare ESP32-S3-Zero
  ---------------------------------------------------
  LED chain (DIN on GPIO1), starting at the green inner corner, going clockwise:
     7 -> 5 -> 7 -> 6 -> 14 -> 12 -> 7 -> 6 -> 7 -> 6   = 77 outline LEDs
     + 1 centre LED at the end                           = 78 LEDs total

  Control app:
     - Join WiFi "Christmas-Star" (password merry2026) and open http://192.168.4.1
     - or add your home WiFi in the app (Wi-Fi card), then open http://star.local
  BOOT button: short press = next effect, hold 1.5 s = power on/off

  Arduino IDE: board "ESP32S3 Dev Module", USB CDC On Boot = Enabled
  Libraries:   FastLED 3.9 or newer (ESP32 Arduino core 3.x)
*/

#include <FastLED.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "webpage.h"

// ---------------- HARDWARE ----------------
#define DATA_PIN       1
#define BUTTON_PIN     0          // BOOT button on ESP32-S3-Zero, -1 = none
#define MAX_MILLIAMPS  2000       // keep below your 5V supply rating
#define LED_TYPE       WS2812B
#define COLOR_ORDER    GRB

const uint8_t SEG_LEN[10] = { 7, 5, 7, 6, 14, 12, 7, 6, 7, 6 };
#define OUTLINE   77
#define NUM_LEDS  78
#define CENTER    77

const char* AP_SSID  = "Christmas-Star";
const char* AP_PASS  = "merry2026";   // min 8 characters
const char* HOSTNAME = "star";        // http://star.local
// ------------------------------------------

CRGB leds[NUM_LEDS];
WebServer server(80);
Preferences prefs;

// geometry (computed once from the segment layout)
float   lx[NUM_LEDS], ly[NUM_LEDS];
uint8_t ang8[OUTLINE], rad8[OUTLINE], tip8[OUTLINE], arm[OUTLINE];

const char* effectNames[] = {
  "Warm Twinkle", "Star Burst", "Rainbow Spin", "Rainbow Flow", "Point by Point",
  "Shooting Stars", "Candy Cane", "Tip Waves", "Radar", "Colour Wipe",
  "Breathe", "Sparkle", "Solid"
};
const uint8_t NUM_EFFECTS = sizeof(effectNames) / sizeof(effectNames[0]);

// settings
bool     power      = true;
uint8_t  effect     = 0;
uint8_t  brightness = 140;
uint8_t  speed      = 5;            // 1..10
bool     autoCycle  = false;
uint16_t cycleSecs  = 30;
CRGB     col1       = CRGB(255, 160, 40);
CRGB     col2       = CRGB(200, 0, 0);
CRGB     centerCol  = CRGB(255, 200, 120);
uint8_t  centerMode = 1;            // 0 steady, 1 pulse, 2 rainbow, 3 off
String   wifiSsid, wifiPass;

uint32_t tick       = 0;            // animation clock, advances by `speed` every frame
bool     dirty      = false;
uint32_t dirtySince = 0;
uint32_t lastCycle  = 0;
bool     staOK      = false;

// ---------------- GEOMETRY ----------------
void buildGeometry() {
  // 10 star corners in chain order. V0 = green inner corner, V9 = top point.
  float vx[11], vy[11];
  for (int k = 0; k < 10; k++) {
    float deg = -54 + 36 * k;
    float r = (k % 2) ? 1.0f : 0.42f;   // outer points / inner corners
    if (k == 5) r = 1.55f;              // long bottom tail
    vx[k] = r * cosf(deg * DEG_TO_RAD);
    vy[k] = r * sinf(deg * DEG_TO_RAD);
  }
  vx[10] = vx[0]; vy[10] = vy[0];

  float rr[OUTLINE], maxr = 0;
  int i = 0;
  for (int s = 0; s < 10; s++) {
    for (int j = 0; j < SEG_LEN[s]; j++) {
      float t = (j + 0.5f) / SEG_LEN[s];
      lx[i] = vx[s] + (vx[s + 1] - vx[s]) * t;
      ly[i] = vy[s] + (vy[s + 1] - vy[s]) * t;
      float d = (s % 2 == 0) ? 1 - t : t;       // 0 at the tip, 1 at inner corner
      tip8[i] = d * 255;
      arm[i]  = s / 2;
      rr[i]   = sqrtf(lx[i] * lx[i] + ly[i] * ly[i]);
      if (rr[i] > maxr) maxr = rr[i];
      float a = atan2f(ly[i], lx[i]);
      ang8[i] = (uint8_t)((a + PI) / (2 * PI) * 255);
      i++;
    }
  }
  for (i = 0; i < OUTLINE; i++) rad8[i] = rr[i] / maxr * 255;
  lx[CENTER] = 0; ly[CENTER] = 0;
}

// ---------------- EFFECTS (outline LEDs 0..76) ----------------
CRGB scaled(CRGB c, uint8_t s) { c.nscale8_video(s); return c; }

void fxTwinkle() {
  fadeToBlackBy(leds, OUTLINE, 10);
  if (random8() < 50 + speed * 10)
    leds[random8(OUTLINE)] = (random8() < 170) ? CRGB(255, 150, 50) : col1;
}

void fxBurst() {                       // rings expanding from the centre
  uint8_t p = tick >> 1;
  for (int i = 0; i < OUTLINE; i++) {
    uint8_t w = sin8(rad8[i] * 2 - p);
    leds[i] = blend(scaled(col2, 30), col1, scale8(w, w));
  }
}

void fxRainbowSpin() {
  uint8_t p = tick >> 2;
  for (int i = 0; i < OUTLINE; i++) leds[i] = CHSV(ang8[i] + p, 240, 255);
}

void fxRainbowFlow() {
  uint8_t p = tick >> 2;
  for (int i = 0; i < OUTLINE; i++) leds[i] = CHSV((uint16_t)i * 255 / OUTLINE - p, 240, 255);
}

void fxPoints() {                      // arms light up one by one
  uint8_t s = (tick / 150) % 10;
  for (int i = 0; i < OUTLINE; i++) {
    uint8_t k = arm[i];
    CRGB target = (s < 5) ? (k <= s ? col1 : CRGB::Black)
                          : (k <= s - 5 ? col2 : col1);
    leds[i] = blend(leds[i], target, 40);
  }
}

void fxComets() {                      // two shooting stars chasing the outline
  uint16_t head = (tick / 10) % OUTLINE;
  fadeToBlackBy(leds, OUTLINE, 45);
  leds[head] = col1;
  leds[(head + OUTLINE / 2) % OUTLINE] = col2;
}

void fxCandy() {
  uint16_t off = tick / 40;
  for (int i = 0; i < OUTLINE; i++)
    leds[i] = (((i + off) / 4) % 2) ? CRGB(255, 0, 0) : CRGB(255, 255, 255);
}

void fxTipWaves() {                    // waves run from the tips to the inner corners
  uint8_t p = tick >> 1;
  for (int i = 0; i < OUTLINE; i++) leds[i] = blend(col2, col1, sin8(tip8[i] - p));
}

void fxRadar() {                       // rotating sweep
  uint8_t p = tick >> 2;
  for (int i = 0; i < OUTLINE; i++) {
    uint8_t w = 255 - (uint8_t)(p - ang8[i]);
    w = scale8(w, w);
    leds[i] = blend(scaled(col2, 25), col1, w);
  }
}

void fxWipe() {
  uint16_t pos = (tick / 8) % (OUTLINE * 2);
  for (int i = 0; i < OUTLINE; i++) {
    if (pos < OUTLINE) leds[i] = (i <= pos) ? col1 : col2;
    else               leds[i] = (i <= pos - OUTLINE) ? col2 : col1;
  }
}

void fxBreathe() {
  uint8_t w = 15 + scale8(quadwave8(tick >> 2), 240);
  fill_solid(leds, OUTLINE, scaled(col1, w));
}

void fxSparkle() {
  fill_solid(leds, OUTLINE, scaled(col1, 90));
  if (random8() < 60 + speed * 10) leds[random8(OUTLINE)] = CRGB::White;
}

void fxSolid() { fill_solid(leds, OUTLINE, col1); }

void runEffect() {
  switch (effect) {
    case 0:  fxTwinkle();     break;
    case 1:  fxBurst();       break;
    case 2:  fxRainbowSpin(); break;
    case 3:  fxRainbowFlow(); break;
    case 4:  fxPoints();      break;
    case 5:  fxComets();      break;
    case 6:  fxCandy();       break;
    case 7:  fxTipWaves();    break;
    case 8:  fxRadar();       break;
    case 9:  fxWipe();        break;
    case 10: fxBreathe();     break;
    case 11: fxSparkle();     break;
    default: fxSolid();       break;
  }
}

void drawCenter() {
  switch (centerMode) {
    case 0:  leds[CENTER] = centerCol; break;
    case 1:  leds[CENTER] = scaled(centerCol, 50 + scale8(quadwave8(millis() / 12), 205)); break;
    case 2:  leds[CENTER] = CHSV(millis() / 20, 255, 255); break;
    default: leds[CENTER] = CRGB::Black; break;
  }
}

// ---------------- SAVE / LOAD ----------------
uint32_t toHex(CRGB c) { return ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | c.b; }
CRGB fromHex(uint32_t v) { return CRGB((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF); }
CRGB parseHex(const String& s) { return fromHex(strtoul(s.c_str(), nullptr, 16)); }
String hexStr(CRGB c) { char b[7]; snprintf(b, sizeof(b), "%02x%02x%02x", c.r, c.g, c.b); return String(b); }

void markDirty() { dirty = true; dirtySince = millis(); }

void loadSettings() {
  prefs.begin("star", true);
  power      = prefs.getBool("pwr", true);
  effect     = prefs.getUChar("fx", 0) % NUM_EFFECTS;
  brightness = prefs.getUChar("bri", 140);
  speed      = constrain(prefs.getUChar("spd", 5), 1, 10);
  autoCycle  = prefs.getBool("auto", false);
  cycleSecs  = prefs.getUShort("cyc", 30);
  col1       = fromHex(prefs.getUInt("c1", 0xFFA028));
  col2       = fromHex(prefs.getUInt("c2", 0xC80000));
  centerCol  = fromHex(prefs.getUInt("cc", 0xFFC878));
  centerMode = prefs.getUChar("cm", 1) % 4;
  wifiSsid   = prefs.getString("ssid", "");
  wifiPass   = prefs.getString("pass", "");
  prefs.end();
}

void saveSettings() {
  prefs.begin("star", false);
  prefs.putBool("pwr", power);
  prefs.putUChar("fx", effect);
  prefs.putUChar("bri", brightness);
  prefs.putUChar("spd", speed);
  prefs.putBool("auto", autoCycle);
  prefs.putUShort("cyc", cycleSecs);
  prefs.putUInt("c1", toHex(col1));
  prefs.putUInt("c2", toHex(col2));
  prefs.putUInt("cc", toHex(centerCol));
  prefs.putUChar("cm", centerMode);
  prefs.end();
  dirty = false;
}

void setEffect(uint8_t n) {
  effect = n % NUM_EFFECTS;
  fill_solid(leds, OUTLINE, CRGB::Black);
  lastCycle = millis();
  markDirty();
}

// ---------------- WEB ----------------
String jsonEscape(const String& s) {
  String o;
  for (char c : s) { if (c == '"' || c == '\\') o += '\\'; o += c; }
  return o;
}

void sendState() {
  String j;
  j.reserve(700);
  j  = "{\"power\":" + String(power) + ",\"effect\":" + String(effect);
  j += ",\"bri\":" + String(brightness) + ",\"speed\":" + String(speed);
  j += ",\"auto\":" + String(autoCycle) + ",\"cycle\":" + String(cycleSecs);
  j += ",\"c1\":\"" + hexStr(col1) + "\",\"c2\":\"" + hexStr(col2) + "\",\"cc\":\"" + hexStr(centerCol) + "\"";
  j += ",\"cm\":" + String(centerMode);
  j += ",\"sta\":" + String(staOK) + ",\"ssid\":\"" + jsonEscape(wifiSsid) + "\"";
  j += ",\"ip\":\"" + (staOK ? WiFi.localIP().toString() : String("")) + "\"";
  j += ",\"ap\":\"" + WiFi.softAPIP().toString() + "\",\"names\":[";
  for (uint8_t i = 0; i < NUM_EFFECTS; i++) {
    j += "\"" + String(effectNames[i]) + "\"";
    if (i < NUM_EFFECTS - 1) j += ",";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void sendLayout() {                    // LED positions for the live preview in the app
  String j = "{\"x\":[";
  for (int i = 0; i < NUM_LEDS; i++) { j += String((int)(lx[i] * 100)); if (i < NUM_LEDS - 1) j += ","; }
  j += "],\"y\":[";
  for (int i = 0; i < NUM_LEDS; i++) { j += String((int)(ly[i] * 100)); if (i < NUM_LEDS - 1) j += ","; }
  j += "]}";
  server.send(200, "application/json", j);
}

void sendLeds() {                      // current colours, 6 hex chars per LED
  String s;
  s.reserve(NUM_LEDS * 6 + 1);
  for (int i = 0; i < NUM_LEDS; i++) s += power ? hexStr(leds[i]) : String("000000");
  server.send(200, "text/plain", s);
}

void handleSet() {
  if (server.hasArg("power"))  { power = server.arg("power").toInt(); if (!power) { FastLED.clear(true); } markDirty(); }
  if (server.hasArg("effect")) { autoCycle = false; setEffect(server.arg("effect").toInt()); }
  if (server.hasArg("bri"))    { brightness = constrain(server.arg("bri").toInt(), 3, 255); FastLED.setBrightness(brightness); markDirty(); }
  if (server.hasArg("speed"))  { speed = constrain(server.arg("speed").toInt(), 1, 10); markDirty(); }
  if (server.hasArg("auto"))   { autoCycle = server.arg("auto").toInt(); lastCycle = millis(); markDirty(); }
  if (server.hasArg("cycle"))  { cycleSecs = constrain(server.arg("cycle").toInt(), 5, 600); markDirty(); }
  if (server.hasArg("c1"))     { col1 = parseHex(server.arg("c1")); markDirty(); }
  if (server.hasArg("c2"))     { col2 = parseHex(server.arg("c2")); markDirty(); }
  if (server.hasArg("cc"))     { centerCol = parseHex(server.arg("cc")); markDirty(); }
  if (server.hasArg("cm"))     { centerMode = server.arg("cm").toInt() % 4; markDirty(); }
  sendState();
}

void handleWifi() {
  wifiSsid = server.arg("ssid");
  wifiPass = server.arg("pass");
  prefs.begin("star", false);
  prefs.putString("ssid", wifiSsid);
  prefs.putString("pass", wifiPass);
  prefs.end();
  server.send(200, "application/json", "{\"ok\":1}");
  if (dirty) saveSettings();
  delay(800);
  ESP.restart();
}

void startWifi() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(HOSTNAME);
  if (wifiSsid.length()) {
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) {
      // gentle "connecting" glow on the centre LED
      leds[CENTER] = CRGB(0, 0, beatsin8(60, 10, 120));
      FastLED.show();
      delay(20);
    }
    staOK = WiFi.status() == WL_CONNECTED;
  }
  WiFi.softAP(AP_SSID, AP_PASS);       // hotspot always available as a fallback
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  Serial.printf("Hotspot: %s  ->  http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
  if (staOK) Serial.printf("Home WiFi: http://%s  or  http://%s.local\n", WiFi.localIP().toString().c_str(), HOSTNAME);
}

// ---------------- BUTTON ----------------
void checkButton() {
#if BUTTON_PIN >= 0
  static bool wasDown = false, longDone = false;
  static uint32_t downAt = 0;
  bool down = digitalRead(BUTTON_PIN) == LOW;
  if (down && !wasDown) { downAt = millis(); longDone = false; }
  if (down && !longDone && millis() - downAt > 1500) {
    power = !power; longDone = true; markDirty();
    if (!power) FastLED.clear(true);
  }
  if (!down && wasDown && !longDone && millis() - downAt > 40) {
    if (!power) power = true;
    autoCycle = false;
    setEffect(effect + 1);
  }
  wasDown = down;
#endif
}

// ---------------- SETUP / LOOP ----------------
void setup() {
  Serial.begin(115200);
#if BUTTON_PIN >= 0
  pinMode(BUTTON_PIN, INPUT_PULLUP);
#endif
  loadSettings();
  buildGeometry();

  FastLED.addLeds<LED_TYPE, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MILLIAMPS);
  FastLED.setBrightness(brightness);
  FastLED.clear(true);

  startWifi();

  server.on("/",       [] { server.send_P(200, "text/html", PAGE); });
  server.on("/state",  sendState);
  server.on("/layout", sendLayout);
  server.on("/leds",   sendLeds);
  server.on("/set",    handleSet);
  server.on("/wifi",   handleWifi);
  server.begin();

  random16_add_entropy(esp_random());
  lastCycle = millis();
}

void loop() {
  server.handleClient();
  checkButton();

  if (power && autoCycle && millis() - lastCycle > cycleSecs * 1000UL) {
    effect = (effect + 1) % (NUM_EFFECTS - 1);     // skip "Solid"
    fill_solid(leds, OUTLINE, CRGB::Black);
    lastCycle = millis();
  }

  EVERY_N_MILLISECONDS(16) {                         // ~60 fps
    if (power) {
      tick += speed;
      runEffect();
      drawCenter();
      FastLED.show();
    }
  }

  if (dirty && millis() - dirtySince > 3000) saveSettings();
}
