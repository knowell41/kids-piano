// synth.h — sound engine + demo sequencer for the kids piano.
// Pure C++ (no Arduino calls) so the exact same code also builds on a computer
// for offline listening tests (see host_test.cpp).
#pragma once
#include <stdint.h>
#include <math.h>
#include "voice_volume.h"

struct Key {
  uint8_t pin;
  float   freq;
  bool    inputOnly;   // IO34..39: needs external 10k pull-up
  const char *name;
};

// If your G# and A# keys play each other's note, their two wires (GPIO34 / GPIO39) are
// swapped. Set this to 1 instead of re-soldering. The wiring guide has G# = 34, A# = 39.
#ifndef SWAP_GSHARP_ASHARP
#define SWAP_GSHARP_ASHARP 0
#endif
#if SWAP_GSHARP_ASHARP
static const uint8_t PIN_GS4 = 39, PIN_AS4 = 34;
#else
static const uint8_t PIN_GS4 = 34, PIN_AS4 = 39;
#endif

// Left-to-right order on the instrument: A A# B C C# D D# E F F# G G# A A# B
static const Key KEYS[] = {
  {32, 220.00f, false, "A3"},
  {18, 233.08f, false, "A#3"},
  {33, 246.94f, false, "B3"},
  {14, 261.63f, false, "C4"},
  { 5, 277.18f, false, "C#4"},
  {12, 293.66f, false, "D4"},
  { 4, 311.13f, false, "D#4"},
  {13, 329.63f, false, "E4"},
  {15, 349.23f, false, "F4"},
  { 2, 369.99f, false, "F#4"},
  {22, 392.00f, false, "G4"},
  {PIN_GS4, 415.30f, true, "G#4"},
  {19, 440.00f, false, "A4"},
  {PIN_AS4, 466.16f, true, "A#4"},
  {23, 493.88f, false, "B4"},
};
static const int NKEYS = sizeof(KEYS) / sizeof(KEYS[0]);

// Octave shift for everything the piano plays (keys, demo, tunes).
// 1.0 = as labelled above (A3..B4); 2.0 = one octave up (A4..B5); 0.5 = one down.
static const float PITCH_SHIFT = 1.0f;

// ---------------- audio settings ----------------
static const int   SAMPLE_RATE   = 32000;
static const int   BLOCK         = 128;      // frames per I2S write (4 ms)
static const float MASTER_GAIN   = 0.22f;    // volume level 5 (0 dB); kid-safe default
static const float DEMO_GAIN     = 0.60f;    // demo voices relative to played keys
static const float ATTACK_S      = 0.004f;
static const float DECAY_TAU_S   = 1.4f;     // sustain decay while held
static const float RELEASE_TAU_S = 0.09f;    // fade after release

// ---------------- wavetable + harmonics ----------------
static const int   TABLE_BITS = 11;
static const int   TABLE_SIZE = 1 << TABLE_BITS;
static float       sineTable[TABLE_SIZE];

static const int   NHARM = 5;
static const float HARM_AMP[NHARM]   = {1.00f, 0.45f, 0.22f, 0.12f, 0.06f};
static const float HARM_DECAY[NHARM] = {1.0f,  1.6f,  2.3f,  3.2f,  4.5f};

struct Voice {
  float phase;      // 0..1
  float phaseInc;   // freq / SAMPLE_RATE
  float env;        // master envelope 0..1
  float harmEnv[NHARM];
  bool  held;
  bool  active;
  float attackStep;
};

static Voice voices[NKEYS];          // one per key
static const int NDEMO = 12;
static Voice   demoVoices[NDEMO];    // free voices for the demo piece (any pitch)
static uint8_t demoMidi[NDEMO];

static float decayMul[NHARM];
static float releaseMul;

// ---------------- volume ----------------
// 8 levels in 3 dB steps, one per white key B3..B4. Level 6 (A4) = MASTER_GAIN.
static const int   NVOL = 8;
static const int   VOL_DEFAULT = 6;
static const float VOL_DB[NVOL] = {-18.0f, -15.0f, -12.0f, -9.0f, -6.0f, -3.0f, 0.0f, 3.0f};
static float masterGain = MASTER_GAIN;
static int   volumeLevel = VOL_DEFAULT;

static void setVolumeLevel(int lvl) {
  if (lvl < 0) lvl = 0;
  if (lvl >= NVOL) lvl = NVOL - 1;
  volumeLevel = lvl;
  masterGain = MASTER_GAIN * powf(10.0f, VOL_DB[lvl] / 20.0f);
}

static inline float tableSine(float ph) {           // ph in [0,1)
  int idx = (int)(ph * TABLE_SIZE) & (TABLE_SIZE - 1);
  return sineTable[idx];
}

static void synthInit() {
  const float TWO_PI_F = 6.28318530718f;
  for (int i = 0; i < TABLE_SIZE; i++) sineTable[i] = sinf(TWO_PI_F * i / TABLE_SIZE);
  for (int h = 0; h < NHARM; h++)
    decayMul[h] = expf(-HARM_DECAY[h] / (DECAY_TAU_S * SAMPLE_RATE));
  releaseMul = expf(-1.0f / (RELEASE_TAU_S * SAMPLE_RATE));
  for (int k = 0; k < NKEYS; k++) voices[k].active = false;
  for (int d = 0; d < NDEMO; d++) demoVoices[d].active = false;
}

// (Re)strike a voice. A voice that is still sounding keeps its phase and level,
// so a repeated note never clicks.
static void startVoice(Voice &v, float freq) {
  if (!v.active) { v.phase = 0.0f; v.env = 0.0f; }
  v.phaseInc = freq / SAMPLE_RATE;
  for (int h = 0; h < NHARM; h++) v.harmEnv[h] = 1.0f;
  v.attackStep = 1.0f / (ATTACK_S * SAMPLE_RATE);
  v.held = true;
  v.active = true;
}

static void noteOn(int k)  { startVoice(voices[k], KEYS[k].freq * PITCH_SHIFT); }
static void noteOff(int k) { voices[k].held = false; }

static bool renderVoice(Voice &v, float gain, float *mix) {
  if (!v.active) return false;
  for (int i = 0; i < BLOCK; i++) {
    if (v.held) {
      if (v.env < 1.0f) { v.env += v.attackStep; if (v.env > 1.0f) v.env = 1.0f; }
    } else {
      v.env *= releaseMul;
    }
    float s = 0.0f;
    float ph = v.phase;
    for (int h = 0; h < NHARM; h++) {
      float hp = ph * (h + 1);
      hp -= (int)hp;
      s += HARM_AMP[h] * v.harmEnv[h] * tableSine(hp);
      v.harmEnv[h] *= decayMul[h];
    }
    mix[i] += s * v.env * gain;
    v.phase += v.phaseInc;
    if (v.phase >= 1.0f) v.phase -= 1.0f;
  }
  if (v.env < 0.0005f || v.harmEnv[0] < 0.0005f) v.active = false;
  return true;
}

// ---------------- spoken prompt ----------------
// "Volume control", 16 kHz 8-bit, played at SAMPLE_RATE with linear interpolation.
static const float VOICE_GAIN = 2.0f;     // about as loud as one key at the same volume level
static float voicePos = -1.0f;           // < 0: not playing
static void voiceStart() { voicePos = 0.0f; }
static bool voicePlaying() { return voicePos >= 0.0f; }

static bool renderSpeech(float *mix) {
  if (voicePos < 0.0f) return false;
  const float step = (float)VOICE_VOL_RATE / SAMPLE_RATE;
  for (int i = 0; i < BLOCK; i++) {
    int j = (int)voicePos;
    if (j >= VOICE_VOL_LEN - 1) { voicePos = -1.0f; break; }
    float f = voicePos - j;
    float s = (VOICE_VOL[j] * (1.0f - f) + VOICE_VOL[j + 1] * f) * (1.0f / 127.0f);
    mix[i] += s * VOICE_GAIN;
    voicePos += step;
  }
  return true;
}

// Renders one block of stereo 16-bit samples. Returns true if anything is sounding.
static bool renderMix(int16_t *out) {
  static float mix[BLOCK];
  for (int i = 0; i < BLOCK; i++) mix[i] = 0.0f;
  bool any = false;
  for (int k = 0; k < NKEYS; k++) any |= renderVoice(voices[k], 1.0f, mix);
  for (int d = 0; d < NDEMO; d++) any |= renderVoice(demoVoices[d], DEMO_GAIN, mix);
  any |= renderSpeech(mix);
  for (int i = 0; i < BLOCK; i++) {
    float x = mix[i] * masterGain;
    x = x / (1.0f + fabsf(x));          // soft limiter: chords never clip harshly
    int16_t s = (int16_t)(x * 32000.0f);
    out[2 * i]     = s;
    out[2 * i + 1] = s;
  }
  return any;
}

// ======================================================================
// Demo piece: J.S. Bach, Prelude in C major, BWV 846 (Well-Tempered Clavier I).
// Public domain. MIDI note numbers (60 = middle C).
// Bars 1-32: one 5-note chord per bar, played as the figure 1 2 3 4 5 3 4 5, twice.
// ======================================================================
static const uint8_t PRELUDE[32][5] = {
  {60,64,67,72,76}, {60,62,69,74,77}, {59,62,67,74,77}, {60,64,67,72,76},   //  1- 4
  {60,64,69,76,81}, {60,62,66,69,74}, {59,62,67,74,79}, {59,60,64,67,72},   //  5- 8
  {57,60,64,67,72}, {50,57,62,66,72}, {55,59,62,67,71}, {55,58,64,67,73},   //  9-12
  {53,57,62,69,74}, {53,56,62,65,71}, {52,55,60,67,72}, {52,53,57,60,65},   // 13-16
  {50,53,57,60,65}, {43,50,55,59,65}, {48,52,55,60,64}, {48,55,58,60,64},   // 17-20
  {41,53,57,60,64}, {42,48,57,60,63}, {44,53,59,60,62}, {43,53,55,59,62},   // 21-24
  {43,52,55,60,64}, {43,50,55,60,65}, {43,50,55,59,65}, {43,51,57,60,66},   // 25-28
  {43,52,55,60,67}, {43,50,55,60,65}, {43,50,55,59,65}, {36,48,55,58,64},   // 29-32
};
// Bars 33-34: bass pair held, then a written-out 14-note run.
static const uint8_t ENDING[2][16] = {
  {36,48, 53,57,60,65,60,57,60,57,53,57,53,50,53,50},   // 33: C pedal, F/D run
  {36,47, 67,71,74,77,74,71,74,71,67,71,62,65,64,62},   // 34: C pedal, G7 run
};
static const uint8_t FINAL_CHORD[5] = {36,48,64,67,72};  // 35: C major

static const float DEMO_QPM      = 76.0f;                              // quarter notes per minute
static const float DEMO_STEP     = SAMPLE_RATE * 60.0f / (DEMO_QPM * 4.0f);  // one 16th, in samples
static const float DEMO_RIT      = 0.7f;   // last two bars slow to 1.7x
static const int   DEMO_FINAL_S  = 4;      // final chord rings this many seconds

static bool     demoOn = false;
static int      demoBar = 0, demoStep = 0;
static uint32_t demoSamples = 0, demoNextAt = 0;
static uint32_t demoNotes = 0, demoSteals = 0;

static float midiHz(int m) { return PITCH_SHIFT * 440.0f * powf(2.0f, (m - 69) / 12.0f); }

static void demoPedal() { for (int d = 0; d < NDEMO; d++) demoVoices[d].held = false; }

static void demoPlay(uint8_t m) {
  int pick = -1;
  for (int d = 0; d < NDEMO; d++)                       // same pitch still ringing: restrike it
    if (demoVoices[d].active && demoMidi[d] == m) { pick = d; break; }
  if (pick < 0)
    for (int d = 0; d < NDEMO; d++) if (!demoVoices[d].active) { pick = d; break; }
  if (pick < 0) {                                       // all busy: take the quietest
    float best = 1e9f;
    for (int d = 0; d < NDEMO; d++) {
      float lvl = demoVoices[d].env * demoVoices[d].harmEnv[0];
      if (lvl < best) { best = lvl; pick = d; }
    }
    demoSteals++;
    demoVoices[pick].active = false;                    // fresh start, not a restrike
  }
  demoMidi[pick] = m;
  startVoice(demoVoices[pick], midiHz(m));
  demoNotes++;
}

static void demoStart() {
  for (int d = 0; d < NDEMO; d++) demoVoices[d].active = false;
  demoOn = true; demoBar = 0; demoStep = 0;
  demoSamples = 0; demoNextAt = 0; demoNotes = 0; demoSteals = 0;
}

static void demoStop() { demoPedal(); demoOn = false; }

// One sequencer step. Returns true when the piece has just finished.
static bool demoStepNow() {
  float stretch = 1.0f;
  if (demoBar < 32) {
    static const uint8_t FIG[8] = {0, 1, 2, 3, 4, 2, 3, 4};
    int pos = demoStep % 8;
    if (pos == 0) demoPedal();                          // pedal change every half bar
    demoPlay(PRELUDE[demoBar][FIG[pos]]);
  } else if (demoBar < 34) {
    if (demoStep == 0) demoPedal();
    demoPlay(ENDING[demoBar - 32][demoStep]);
    stretch = 1.0f + DEMO_RIT * (((demoBar - 32) * 16 + demoStep) / 32.0f);
  } else if (demoBar == 34) {
    demoPedal();
    for (int i = 0; i < 5; i++) demoPlay(FINAL_CHORD[i]);
    demoNextAt += (uint32_t)(DEMO_FINAL_S * SAMPLE_RATE);
    demoBar = 35;
    return false;
  } else {
    demoPedal();
    demoOn = false;
    return true;
  }
  demoNextAt += (uint32_t)(DEMO_STEP * stretch + 0.5f);
  if (++demoStep == 16) { demoStep = 0; demoBar++; }
  return false;
}

// Call once per audio block, before renderMix(). Returns true when the piece ends.
static bool demoTick() {
  if (!demoOn) return false;
  bool ended = false;
  while (demoOn && demoSamples >= demoNextAt) ended |= demoStepNow();
  demoSamples += BLOCK;
  return ended;
}
