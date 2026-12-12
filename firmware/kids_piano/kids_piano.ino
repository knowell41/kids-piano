/*
  Kids Piano — firmware for LilyGO TTGO T8 (ESP32-WROVER) + MAX98357A + 15 Gateron KS-9 keys.

  Keys: A3 .. B4 (9 white + 6 black), each switch wired between its GPIO and GND.
  Sound: polyphonic additive "piano-ish" synth, 32 kHz, 16-bit, I2S to MAX98357A (synth.h).
  Demo: J.S. Bach, Prelude in C major BWV 846. Hold A3 + B4 together for 1 s to play it;
        any key press stops it. Over USB serial (115200): 'd' = play, 's' = stop.
  Volume: hold the left A (A3) on its own for 3 s. The piano says "Volume control";
        then press a white key, B3 (quietest, -18 dB) .. B4 (loudest, +3 dB), 3 dB per
        step; A4 = normal. Left A again, or 8 s without a choice, cancels. Saved across
        power-off. Serial: 'v' = volume mode, '0'..'7' = set a level directly.
  Power: low-battery warning + shutdown via the T8's VBAT/2 divider on IO35.

  Wiring (see wiring.html):
    MAX98357A  Vin -> T8 5V, GND -> GND, BCLK -> IO26, LRC -> IO25, DIN -> IO27
    IO34 and IO39 are input-only: add a 10k pull-up from each to 3V3.

  Board: "ESP32 Wrover Module" (esp32:esp32:esp32wrover), PSRAM not needed.
*/

#include <Arduino.h>
#include <WiFi.h>
#include <ESP_I2S.h>      // arduino-esp32 3.x / 4.x I2S library
#include <Preferences.h>  // NVS storage: remembers the volume across power-off
#include "synth.h"

// ---------------- pins ----------------
static const int PIN_BCLK = 26;
static const int PIN_LRC  = 25;
static const int PIN_DIN  = 27;
static const int PIN_LED  = 21;   // on-board green LED (through 1k to GND)
static const int PIN_VBAT = 35;   // VBAT / 2

static const int DEBOUNCE_MS   = 6;
static const int VBAT_WARN_MV  = 3500;
static const int VBAT_OFF_MV   = 3300;

static const int DEMO_KEY_LO = 0;               // A3
static const int DEMO_KEY_HI = NKEYS - 1;       // B4
static const uint32_t DEMO_HOLD_MS = 1000;

// debounce state
static bool     stableState[NKEYS];
static bool     lastRaw[NKEYS];
static uint32_t lastChange[NKEYS];

static int16_t  i2sBuf[BLOCK * 2];   // stereo interleaved
static Preferences prefs;

// White keys B3 C4 D4 E4 F4 G4 A4 B4 (KEYS indices) -> volume levels 0..7
static const int VOL_KEYS[NVOL] = {2, 3, 5, 7, 8, 10, 12, 14};
static const uint32_t VOL_HOLD_MS = 3000;   // hold the left A alone this long
static const uint32_t VOL_MODE_MS = 8000;   // volume mode gives up after this
static int volKeyLevel(int k) {
  for (int i = 0; i < NVOL; i++) if (VOL_KEYS[i] == k) return i;
  return -1;
}
static I2SClass i2s;

// ------------------------------------------------------------------
static uint32_t maxRenderUs = 0;   // worst-case synth time per 4 ms block

static void renderBlock() {
  if (demoTick()) {
    Serial.printf("DEMO finished (%u notes, %u voice steals, worst render %u us of 4000)\n",
                  (unsigned)demoNotes, (unsigned)demoSteals, (unsigned)maxRenderUs);
    maxRenderUs = 0;
  }
  uint32_t t0 = micros();
  bool any = renderMix(i2sBuf);
  uint32_t dt = micros() - t0;
  if (dt > maxRenderUs) maxRenderUs = dt;
  digitalWrite(PIN_LED, any ? HIGH : LOW);
  i2s.write((const uint8_t *)i2sBuf, sizeof(i2sBuf));   // blocks until DMA has room
}

static void startDemo() {
  maxRenderUs = 0;
  demoStart();
  Serial.println("DEMO start: J.S. Bach, Prelude in C major BWV 846");
}

static void playTune(const int *keys, int n, int ms);

static void applyVolume(int lvl, bool confirm) {
  setVolumeLevel(lvl);
  prefs.putUChar("vol8", (uint8_t)volumeLevel);
  Serial.printf("VOLUME level %d (%+.0f dB, gain %.3f) saved\n",
                volumeLevel, VOL_DB[volumeLevel], masterGain);
  if (confirm) { int k = VOL_KEYS[volumeLevel]; playTune(&k, 1, 120); }
}

// ---------------- volume mode ----------------
static bool     volMode = false;
static uint32_t volModeAt = 0;
static bool     comboBlocked = false;   // keys still held from volume mode must not start the demo

static void enterVolumeMode() {
  if (demoOn) demoStop();
  for (int k = 0; k < NKEYS; k++) noteOff(k);
  volMode = true;
  volModeAt = millis();
  comboBlocked = true;
  voiceStart();
  Serial.println("VOLUME mode: press a white key B..B (quiet..loud), left A cancels");
}

static void leaveVolumeMode(bool cancelled) {
  volMode = false;
  if (cancelled) {
    Serial.println("VOLUME mode cancelled");
    const int bye[] = {7, 3};            // E4 C4: falling "never mind"
    playTune(bye, 2, 110);
  }
}

static void scanKeys() {
  uint32_t now = millis();
  for (int k = 0; k < NKEYS; k++) {
    bool pressed = digitalRead(KEYS[k].pin) == LOW;
    if (pressed != lastRaw[k]) { lastRaw[k] = pressed; lastChange[k] = now; }
    if (pressed != stableState[k] && (now - lastChange[k]) >= DEBOUNCE_MS) {
      stableState[k] = pressed;
      if (pressed) {
        Serial.printf("KEY %s (GPIO%d)\n", KEYS[k].name, KEYS[k].pin);
        if (volMode) {                   // keys choose a level instead of playing
          int lvl = volKeyLevel(k);
          if (k == DEMO_KEY_LO) leaveVolumeMode(true);
          else if (lvl >= 0) { leaveVolumeMode(false); applyVolume(lvl, true); }
          continue;
        }
        if (demoOn) { demoStop(); Serial.println("DEMO stopped by key"); }
        noteOn(k);
      } else {
        noteOff(k);
      }
    }
  }
  if (!stableState[DEMO_KEY_LO]) comboBlocked = false;

  if (volMode && !voicePlaying() && now - volModeAt > VOL_MODE_MS) leaveVolumeMode(true);

  // Hold the left A on its own for 3 s to enter volume mode. Any other key down
  // restarts the wait, so chords and the demo combo never trigger it.
  static uint32_t aloneSince = 0;
  bool othersDown = false;
  for (int k = 1; k < NKEYS; k++) othersDown |= stableState[k];
  if (!volMode && stableState[DEMO_KEY_LO] && !othersDown && !comboBlocked) {
    if (aloneSince == 0) aloneSince = now ? now : 1;
    if (now - aloneSince >= VOL_HOLD_MS) { aloneSince = 0; enterVolumeMode(); }
  } else {
    aloneSince = 0;
  }

  // Hold the two end keys (A3 + B4) together for 1 s to start the demo.
  static uint32_t comboSince = 0;
  static bool comboUsed = false;
  if (!volMode && !comboBlocked && stableState[DEMO_KEY_LO] && stableState[DEMO_KEY_HI]) {
    if (comboSince == 0) comboSince = now ? now : 1;
    if (!comboUsed && now - comboSince >= DEMO_HOLD_MS) {
      comboUsed = true;
      noteOff(DEMO_KEY_LO);
      noteOff(DEMO_KEY_HI);
      startDemo();
    }
  } else {
    comboSince = 0;
    comboUsed = false;
  }
}

static void serialCommands() {
  while (Serial.available()) {
    int c = Serial.read();
    if (c == 'd') startDemo();
    else if (c == 'v' && !volMode) enterVolumeMode();
    else if (c >= '0' && c < '0' + NVOL) applyVolume(c - '0', true);
    else if (c == 's' && demoOn) { demoStop(); Serial.println("DEMO stopped"); }
  }
}

// Plays a short tune by driving the key voices directly (startup / low battery).
static void playTune(const int *keys, int n, int ms) {
  for (int j = 0; j < n; j++) {
    noteOn(keys[j]);
    uint32_t t0 = millis();
    while (millis() - t0 < (uint32_t)ms) renderBlock();
    noteOff(keys[j]);
  }
  uint32_t t0 = millis();
  while (millis() - t0 < 400) renderBlock();
}

static int readBatteryMv() {
  uint32_t sum = 0;
  for (int i = 0; i < 8; i++) sum += analogReadMilliVolts(PIN_VBAT);
  return (int)(sum / 8) * 2;   // divider is 100k/100k
}

static void shutdownLowBattery() {
  demoStop();
  const int down[] = {14, 10, 7, 3};   // B4 G4 E4 C4
  playTune(down, 4, 220);
  i2s.end();
  digitalWrite(PIN_LED, LOW);
  esp_deep_sleep_start();              // stays off until the power switch is cycled
}

// Wiring check at power-up: with no key touched every key pin must read HIGH.
static void keySelfTest() {
  delay(5);
  int lows[NKEYS] = {0};
  for (int s = 0; s < 40; s++) {
    for (int k = 0; k < NKEYS; k++) if (digitalRead(KEYS[k].pin) == LOW) lows[k]++;
    delay(1);
  }
  int bad = 0;
  for (int k = 0; k < NKEYS; k++) {
    if (lows[k] == 0) continue;
    bad++;
    Serial.printf("SELFTEST %s (GPIO%d): %s (%d/40 low)\n", KEYS[k].name, KEYS[k].pin,
                  KEYS[k].inputOnly ? "reads LOW - check its 10k pull-up to 3V3"
                  : lows[k] == 40 ? "stuck LOW - short to GND or key held" : "FLAKY - loose wire",
                  lows[k]);
  }
  if (bad == 0) Serial.println("SELFTEST all 15 key pins idle HIGH: OK");
  // IO34/IO39 have no internal pull-up; their idle voltage shows the 10k pull-up directly.
  for (int k = 0; k < NKEYS; k++) {
    if (!KEYS[k].inputOnly) continue;
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(KEYS[k].pin);
    Serial.printf("SELFTEST %s (GPIO%d) idle voltage %u mV (expect ~3300)\n",
                  KEYS[k].name, KEYS[k].pin, (unsigned)(sum / 16));
    pinMode(KEYS[k].pin, INPUT);   // hand the pin back to digital input after the ADC read
  }
}

static void setupI2S() {
  i2s.setPins(PIN_BCLK, PIN_LRC, PIN_DIN);
  if (!i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    Serial.println("I2S init failed");
    while (true) { digitalWrite(PIN_LED, !digitalRead(PIN_LED)); delay(150); }   // fast blink = audio fault
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_OFF);
  btStop();
  setCpuFrequencyMhz(160);

  pinMode(PIN_LED, OUTPUT);
  for (int k = 0; k < NKEYS; k++) {
    pinMode(KEYS[k].pin, KEYS[k].inputOnly ? INPUT : INPUT_PULLUP);
    stableState[k] = false;
    lastRaw[k] = false;
    lastChange[k] = 0;
  }
  analogSetPinAttenuation(PIN_VBAT, ADC_11db);
  keySelfTest();

  synthInit();
  prefs.begin("piano", false);
  // "vol8" = 8-level scale. Older firmware saved "vol" on a 7-level scale starting
  // one step higher (-15 dB), so the same loudness is that value + 1.
  if (prefs.isKey("vol8"))     setVolumeLevel(prefs.getUChar("vol8", VOL_DEFAULT));
  else if (prefs.isKey("vol")) setVolumeLevel(prefs.getUChar("vol", VOL_DEFAULT - 1) + 1);
  else                         setVolumeLevel(VOL_DEFAULT);
  setupI2S();

  int mv = readBatteryMv();
  Serial.printf("Kids piano ready. Battery %d mV. Volume level %d (%+.0f dB)\n",
                mv, volumeLevel, VOL_DB[volumeLevel]);
  if (mv > 1000 && mv < VBAT_OFF_MV) shutdownLowBattery();   // >1000: ignore when no battery (USB only)

  const int hello[] = {3, 7, 10, 12};   // C4 E4 G4 A4
  playTune(hello, 4, 140);
}

void loop() {
  serialCommands();
  scanKeys();
  renderBlock();   // blocks ~4 ms on I2S DMA, which paces the loop

  static uint32_t lastBat = 0;
  static uint8_t lowCount = 0;
  static uint32_t lastWarn = 0;
  if (millis() - lastBat > 5000) {
    lastBat = millis();
    int mv = readBatteryMv();
    if (mv > 1000 && mv < VBAT_OFF_MV) { if (++lowCount >= 3) shutdownLowBattery(); }
    else lowCount = 0;
    if (mv > 1000 && mv < VBAT_WARN_MV && millis() - lastWarn > 60000 && !demoOn) {
      lastWarn = millis();
      const int warn[] = {12, 7};        // A4 E4 "uh-oh"
      playTune(warn, 2, 150);
    }
  }
}
