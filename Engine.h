#pragma once

// Song-Position in 96-PPQN-Ticks seit Start (Core 0). Basis fuer SPP und LFO-Phasenkopplung.
volatile uint32_t songTicks = 0;
// Phasenfehler (Soll - Ist, 32-Bit-Phase) je LFO, vom Sequencer-Tick gesetzt (Core 0),
// in updateFrequencies() als kleine Frequenzkorrektur angewendet.
volatile int32_t lfoPhaseErr[LFO_COUNT];

// ==================== ISR / TIMER (im RAM) ====================

static inline uint32_t __not_in_flash_func(fastRandLfo)() {
  uint32_t x = rngLfoState;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  rngLfoState = x;
  return x;
}

static inline void __not_in_flash_func(adsrTick)(uint8_t i) {
  uint8_t src = adsrIn[i].source;
  bool g;
  bool retrig = false;
  if (src >= 3 && src <= (2 + SEQ_COUNT)) {
    uint8_t sq = src - 3;
    g = seqGateActive[sq];
    uint32_t cnt = seqNoteOnSeq[sq];
    if (cnt != adsrLastSeqCnt[i]) {
      adsrLastSeqCnt[i] = cnt;
      if (g) {
        retrig = true;
      }
    }
  } else {
    g = adsrGate[i];
  }

  if (retrig || g != adsrPrevGate[i]) {
    adsrStage[i] = g ? ENV_ATTACK : ENV_RELEASE;
    adsrPrevGate[i] = g;
  }

  uint32_t l = adsrLevel[i];
  uint32_t sus = adsrSus[i];

  switch (adsrStage[i]) {
    case ENV_ATTACK:
      l += adsrAtk[i];
      if (l >= ADSR_MAX) {
        l = ADSR_MAX;
        adsrStage[i] = ENV_DECAY;
      }
      break;
    case ENV_DECAY:
      if (l > sus + adsrDec[i]) {
        l -= adsrDec[i];
      } else {
        l = sus;
        adsrStage[i] = ENV_SUSTAIN;
      }
      break;
    case ENV_SUSTAIN:
      if (l > sus) {
        l = (l - sus > adsrDec[i]) ? (l - adsrDec[i]) : sus;
      } else if (l < sus) {
        l = (sus - l > adsrAtk[i]) ? (l + adsrAtk[i]) : sus;
      }
      break;
    case ENV_RELEASE:
      if (l > adsrRel[i]) {
        l -= adsrRel[i];
      } else {
        l = 0;
        adsrStage[i] = ENV_IDLE;
      }
      break;
    default:
      break;
  }

  adsrLevel[i] = l;
  uint32_t l12 = l >> 12;
  adsrOut[i] = (adsrCurve[i] == 0) ? (uint16_t)((l12 * l12) >> 12) : (uint16_t)l12;
}

bool __not_in_flash_func(lfoCallback)(repeating_timer_t* rt) {
  (void)rt;
  bool active = playbackActive();

  if (active) {
    for (int i = 0; i < LFO_COUNT; i++) {
      if (LFO_Retrigger[i] >= 4 && LFO_Retrigger[i] < (4 + SEQ_COUNT)) {
        uint8_t sq = LFO_Retrigger[i] - 4;
        uint32_t cnt = seqNoteOnSeq[sq];
        if (cnt != lfoLastSeqCnt[i]) {
          lfoLastSeqCnt[i] = cnt;
          if (seqGateActive[sq]) {
            phase[i] = (uint32_t)LFO_PhaseStart[i] << 20;
          }
        }
      }

      uint32_t prevPh = phase[i];
      phase[i] += phaseInc[i];
      uint16_t raw = 0;

      switch (LFO_Wave[i]) {
        case 0:
          raw = (phase[i] & 0x80000000) ? 4095 : 0;
          break;
        case 1:
          {
            uint16_t t = (phase[i] >> 19) & 0x0FFF;
            raw = (phase[i] & 0x80000000) ? (4095 - t) : t;
          }
          break;
        case 2:
          {
            uint32_t ph = phase[i];
            uint32_t idx = ph >> INDEX_SHIFT;
            int32_t a = sineTable[idx];
            int32_t b2 = sineTable[(idx + 1) & (TABLE_SIZE - 1)];
            raw = (uint16_t)(a + (((b2 - a) * (int32_t)((ph >> 16) & 0xFF)) >> 8));
          }
          break;
        case 3:
          raw = phase[i] >> 20;
          break;
        case 4:
          raw = 4095 - (phase[i] >> 20);
          break;
        case 5:
          if ((phase[i] & 0x80000000) && !(prevPh & 0x80000000)) {
            randomSH[i] = (uint16_t)(fastRandLfo() & 0x0FFF);
          }
          raw = randomSH[i];
          break;
      }

      uint32_t temp = ((uint32_t)raw * LFO_Amp[i]) >> 12;
      temp += LFO_Offset[i];
      if (temp > 4095) {
        temp = 4095;
      }
      LFO[i] = temp;
    }

    for (int i = 0; i < ENV_COUNT; i++) {
      adsrTick(i);
    }
    for (int s = 0; s < SEQ_COUNT; s++) {
      seqOut12[s] = seqTgt12[s];
    }
  } else {
    for (int i = 0; i < LFO_COUNT; i++) {
      LFO[i] = 0;
    }
    for (int i = 0; i < ENV_COUNT; i++) {
      adsrOut[i] = 0;
    }
    for (int s = 0; s < SEQ_COUNT; s++) {
      seqOut12[s] = 0;
    }
  }

  for (int k = 0; k < DAC_COUNT; k++) {
    int32_t tgt = (int32_t)dcvTarget[k] << 8;
    int32_t d = tgt - dcvCur[k];
    dcvCur[k] += (d > 0) ? ((d + 255) >> 8) : (d >> 8);
  }

  uint16_t cv[DAC_COUNT] = { 0, 0 };
  if (active) {
    for (int i = 0; i < LFO_COUNT; i++) {
      uint8_t t = lfoRoute[i].target;
      if (t == TGT_CV0 || t == TGT_CV1) {
        cv[t - TGT_CV0] = LFO[i];
      }
    }
    for (int i = 0; i < ENV_COUNT; i++) {
      uint8_t t = adsrRoute[i].target;
      if (t == TGT_CV0 || t == TGT_CV1) {
        cv[t - TGT_CV0] = adsrOut[i];
      }
    }
    for (int s = 0; s < SEQ_COUNT; s++) {
      uint8_t t = seqRoute[s].target;
      if (t == TGT_CV0 || t == TGT_CV1) {
        cv[t - TGT_CV0] = seqOut12[s];
      }
    }
    for (int k = 0; k < DAC_COUNT; k++) {
      if (directCV[k].source != 0) {
        cv[k] = (uint16_t)(dcvCur[k] >> 8);
      }
    }
  }

  if (cv[0] != lastDacOut[0]) {
    lastDacOut[0] = cv[0];
    MCP.fastWriteA(cv[0]);
  }
  if (cv[1] != lastDacOut[1]) {
    lastDacOut[1] = cv[1];
    MCP.fastWriteB(cv[1]);
  }

  return true;
}

// ==================== ENCODER (bereichsadaptive Beschleunigung) ====================

bool encoderTimerCallback(repeating_timer_t* rt) {
  (void)rt;
  if (encUpdating) {
    return true;
  }
  for (int i = 0; i < ENCODER_Count; i++) {
    encoders[i]->update();
  }
  return true;
}

void encoderRotate(uint8_t n, EEncoder& enc) {
  if (encUpdating) {
    return;
  }
  int rawInc = enc.getIncrement();
  int dir = (rawInc > 0) ? 1 : ((rawInc < 0) ? -1 : 0);
  if (dir == 0) {
    return;
  }

  uint32_t now = millis();
  uint32_t dt = now - encLastTickMs[n];
  encLastTickMs[n] = now;

  if (dir != encLastDir[n] || dt > 120) {
    encFastSteps[n] = 0;
    encLastDir[n] = (int8_t)dir;
  } else if (dt < 85) {
    if (encFastSteps[n] < 255) {
      encFastSteps[n]++;
    }
  } else {
    encFastSteps[n] = 0;
  }

  int range = enc_maxValue[n] - enc_minValue[n];
  int step = 1;
  if (!enc_stepOnly[n] && range > 20) {
    if (range <= 250) {
      if (encFastSteps[n] >= 6 && dt < 45) {
        step = 4;
      } else if (encFastSteps[n] >= 3 && dt < 65) {
        step = 2;
      }
    } else {
      if (encFastSteps[n] >= 11 && dt < 30) {
        step = 150;
      } else if (encFastSteps[n] >= 7 && dt < 42) {
        step = 60;
      } else if (encFastSteps[n] >= 4 && dt < 58) {
        step = 20;
      } else if (encFastSteps[n] >= 2 && dt < 75) {
        step = 5;
      }
    }
  }

  int v = enc_currentValue[n] + dir * step;
  if (v < enc_minValue[n]) {
    v = enc_minValue[n];
  }
  if (v > enc_maxValue[n]) {
    v = enc_maxValue[n];
  }
  enc_currentValue[n] = v;
  if (enc_lastValue[n] != v) {
    encValueChangeFlag[n] = true;
    enc_lastValue[n] = v;
  }
}

void onEncoder_0_Rotate(EEncoder& enc) {
  encoderRotate(0, enc);
}

void onEncoder_1_Rotate(EEncoder& enc) {
  encoderRotate(1, enc);
}

void onEncoder_2_Rotate(EEncoder& enc) {
  encoderRotate(2, enc);
}

void onEncoder_3_Rotate(EEncoder& enc) {
  encoderRotate(3, enc);
}

void onEncoder_4_Rotate(EEncoder& enc) {
  encoderRotate(4, enc);
}

void (*encoderHandlers[ENCODER_Count])(EEncoder&) = {
  onEncoder_0_Rotate, onEncoder_1_Rotate, onEncoder_2_Rotate,
  onEncoder_3_Rotate, onEncoder_4_Rotate
};

// ==================== LFO / FREQUENZEN ====================

void initSineTable() {
  for (int i = 0; i < TABLE_SIZE; i++) {
    float angle = 2.0f * PI * i / TABLE_SIZE;
    float s = (sinf(angle) + 1.0f) * 0.5f;
    sineTable[i] = (uint16_t)(s * 4095.0f);
  }
}

float getDividerFactor(uint8_t div) {
  switch (div) {
    case 0: return 16.0f;
    case 1: return 12.0f;
    case 2: return 8.0f;
    case 3: return 6.0f;
    case 4: return 5.0f;
    case 5: return 4.0f;
    case 6: return 3.0f;
    case 7: return 2.0f;
    case 8: return 1.0f;
    case 9: return 0.5f;
    case 10: return 0.25f;
    case 11: return 0.125f;
    case 12: return 0.0625f;
    case 13: return 0.03125f;
    case 14: return 0.015625f;
  }
  return 1.0f;
}

float applyExtension(float base, uint8_t ext) {
  switch (ext) {
    case 0: return base;
    case 1: return base * 2.0f / 3.0f;
    case 2: return base * 1.5f;
  }
  return base;
}

void updateFrequencies() {
  bool lockOk = seqIsClockActive();
  float samplesPerTick = (float)SAMPLE_RATE * quarterNoteTime / (float)SEQ_PPQN;
  if (samplesPerTick < 1.0f) {
    samplesPerTick = 1.0f;
  }

  for (int i = 0; i < LFO_COUNT; i++) {
    float freq;
    bool locked = false;
    if (LFO_Sync[i] == 0) {
      float factor = getDividerFactor(LFO_Div[i]);
      factor = applyExtension(factor, LFO_DivExt[i]);
      float period = quarterNoteTime * factor * 4.0f;
      freq = 1.0f / period;
      locked = (LFO_Retrigger[i] == 1);
    } else {
      freq = LFO_Freq[i];
    }
    uint32_t base = (uint32_t)((freq * 4294967296.0f) / SAMPLE_RATE);
    if (locked && lockOk) {
      int32_t corr = (int32_t)((float)lfoPhaseErr[i] / (16.0f * samplesPerTick));
      int32_t lim = (int32_t)(base >> 2);
      if (corr > lim) {
        corr = lim;
      }
      if (corr < -lim) {
        corr = -lim;
      }
      base = (uint32_t)((int32_t)base + corr);
    }
    phaseInc[i] = base;
  }
}

// ==================== MIDI SENDEN ====================

uint8_t midiMsgLen(uint8_t status) {
  if (status >= 0xF8) {
    return 1;
  }
  uint8_t t = status & 0xF0;
  if (t == 0xC0 || t == 0xD0) {
    return 2;
  }
  return 3;
}

#include <hardware/sync.h>

#define HW_TXQ_SIZE 128
#define MOD_SLOTS (LFO_COUNT + ENV_COUNT + SEQ_COUNT)
#define HW_STATUS_REFRESH_MS 250

struct HwMsg {
  uint8_t b[3];
  uint8_t len;
};

struct HwCcPend {
  uint8_t status;
  uint8_t cc;
  uint8_t val;
  bool valid;
};

static HwMsg hwQ[HW_TXQ_SIZE];
static volatile uint8_t hwQHead = 0;
static volatile uint8_t hwQTail = 0;
static HwCcPend hwCcPend[MOD_SLOTS];
static uint8_t hwCcRR = 0;
static spin_lock_t* hwQLock = nullptr;
static uint8_t hwLastStatus = 0;
static uint32_t hwLastStatusMs = 0;

static inline void hwQInit() {
  if (!hwQLock) {
    hwQLock = spin_lock_init(spin_lock_claim_unused(true));
  }
}

static void hwPush(uint8_t status, uint8_t d1, uint8_t d2) {
  hwQInit();
  uint32_t sv = spin_lock_blocking(hwQLock);
  uint8_t next = (hwQHead + 1) % HW_TXQ_SIZE;
  if (next != hwQTail) {
    HwMsg& m = hwQ[hwQHead];
    m.b[0] = status;
    m.b[1] = d1;
    m.b[2] = d2;
    m.len = midiMsgLen(status);
    hwQHead = next;
  }
  spin_unlock(hwQLock, sv);
}

static bool hwPop(HwMsg& out) {
  hwQInit();
  bool ok = false;
  uint32_t sv = spin_lock_blocking(hwQLock);
  if (hwQTail != hwQHead) {
    out = hwQ[hwQTail];
    hwQTail = (hwQTail + 1) % HW_TXQ_SIZE;
    ok = true;
  }
  spin_unlock(hwQLock, sv);
  return ok;
}

void hwTxPump() {
  static uint8_t cur[3];
  static uint8_t curLen = 0;
  static uint8_t curIdx = 0;

  for (;;) {
    if (curIdx >= curLen) {
      HwMsg m;
      bool have = hwPop(m);
      if (!have) {
        for (uint8_t k = 0; k < MOD_SLOTS && !have; k++) {
          uint8_t s = (hwCcRR + k) % MOD_SLOTS;
          if (hwCcPend[s].valid) {
            hwCcPend[s].valid = false;
            m.b[0] = hwCcPend[s].status;
            m.b[1] = hwCcPend[s].cc;
            m.b[2] = hwCcPend[s].val;
            m.len = 3;
            hwCcRR = (s + 1) % MOD_SLOTS;
            have = true;
          }
        }
      }
      if (!have) {
        return;
      }

      uint32_t nowMs = millis();
      curLen = 0;
      curIdx = 0;
      if (m.b[0] >= 0xF8) {
        cur[curLen++] = m.b[0];
      } else {
        bool useRunning = (m.b[0] == hwLastStatus) &&
                          ((uint32_t)(nowMs - hwLastStatusMs) < HW_STATUS_REFRESH_MS);
        if (!useRunning) {
          cur[curLen++] = m.b[0];
          hwLastStatus = m.b[0];
          hwLastStatusMs = nowMs;
        }
        for (uint8_t i = 1; i < m.len; i++) {
          cur[curLen++] = m.b[i];
        }
      }
    }
    while (curIdx < curLen) {
      if (Serial1.availableForWrite() <= 0) {
        return;
      }
      Serial1.write(cur[curIdx++]);
    }
  }
}

// ==================== USB MIDI ZUGRIFF (nur ueber diese zwei Funktionen!) ====================
// MIDIUSB ruft TinyUSB ohne Sperre auf. Der USB-Interrupt des Cores (tud_task, jede 1 ms)
// kann den Zugriff dann mitten in einem TinyUSB-internen Mutex unterbrechen und wartet im
// Interrupt endlos darauf -> Freeze, Watchdog-Reset. USB.mutex verhindert das: Solange er
// belegt ist, setzt der Interrupt einfach aus. Voraussetzung: MidiUSB.begin() in setup().
// Nie MidiUSB.read()/sendMIDI() direkt aufrufen.

volatile uint8_t usbPendingCount = 0;

bool usbMidiRead(midiEventPacket_t& rx) {
  CoreMutex lock(&USB.mutex, false);
  if (!lock) {
    return false;
  }
  tud_task();
  midiEventPacket_t p = MidiUSB.read();
  rx = p;
  return p.header != 0;
}

void usbMidiFlush() {
  if (!usbDirty) {
    return;
  }
  CoreMutex lock(&USB.mutex, false);
  if (!lock) {
    return;
  }
  MidiUSB.flush();
  usbDirty = false;
  usbPendingCount = 0;
}

void usbMidiWrite(const midiEventPacket_t& p, bool isUrgent) {
  if (!isUrgent && usbPendingCount >= 14) {
    return;
  }
  CoreMutex lock(&USB.mutex, false);
  if (!lock) {
    return;
  }
  MidiUSB.sendMIDI(p);
  usbDirty = true;
  if (usbPendingCount < 255) {
    usbPendingCount++;
  }
  if (usbPendingCount >= 8) {
    MidiUSB.flush();
    usbDirty = false;
    usbPendingCount = 0;
  }
}

void sendMidiRaw(uint8_t target, uint8_t status, uint8_t d1, uint8_t d2) {
  if (target == 1) {
    uint8_t type = status & 0xF0;
    bool isUrgent = (status >= 0xF8) || (type == 0x80) || (type == 0x90 && d2 == 0);
    midiEventPacket_t p = { (uint8_t)((status >= 0xF8) ? 0x0F : (status >> 4)), status, d1, d2 };
    usbMidiWrite(p, isUrgent);
  } else if (target == 2) {
    hwPush(status, d1, d2);
  }
}

void sendModValue(uint8_t slot, const OutRoute& r, uint16_t v12) {
  if (r.target != TGT_USB && r.target != TGT_HW) {
    modLast[slot] = -1;
    hwCcPend[slot].valid = false;
    return;
  }
  uint8_t v7 = v12 >> 5;
  if (modLast[slot] == v7) {
    return;
  }
  modLast[slot] = v7;
  uint8_t status = 0xB0 | ((r.ch - 1) & 0x0F);
  if (r.target == TGT_HW) {
    hwCcPend[slot] = { status, r.cc, v7, true };
  } else {
    hwCcPend[slot].valid = false;
    sendMidiRaw(r.target, status, r.cc, v7);
  }
}

void sendModulationMidi() {
  if (!playbackActive()) {
    return;
  }

  static uint32_t lastRun = 0;
  uint32_t now = millis();
  if (now - lastRun < 8) {
    return;
  }
  lastRun = now;

  for (uint8_t i = 0; i < LFO_COUNT; i++) {
    sendModValue(i, lfoRoute[i], LFO[i]);
  }
  for (uint8_t i = 0; i < ENV_COUNT; i++) {
    sendModValue(LFO_COUNT + i, adsrRoute[i], adsrOut[i]);
  }
  for (uint8_t i = 0; i < SEQ_COUNT; i++) {
    OutRoute r = seqRoute[i];
    if (r.mode != SEQ_MODE_CC || r.cc > 127) {
      r.target = TGT_OFF;
    }
    sendModValue(LFO_COUNT + ENV_COUNT + i, r, seqOut12[i]);
  }
}

// ==================== STEP SEQUENCER & SONG ENGINE (Core 0) ====================

inline bool seqFeedsInternal(uint8_t s) {
  uint8_t adsrWant = 3 + s;
  for (uint8_t i = 0; i < ENV_COUNT; i++) {
    if (adsrIn[i].source == adsrWant) {
      return true;
    }
  }
  uint8_t lfoWant = 4 + s;
  for (uint8_t i = 0; i < LFO_COUNT; i++) {
    if (LFO_Retrigger[i] == lfoWant) {
      return true;
    }
  }
  return false;
}

uint16_t modTicks(uint16_t t, uint8_t mod) {
  if (mod == 1) {
    return (uint16_t)(t * 2 / 3);
  }
  if (mod == 2) {
    return (uint16_t)(t * 3 / 2);
  }
  return t;
}

inline void seqClearRecState(uint8_t s) {
  recActive[s] = false;
  for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
    polyRec[s][v].active = false;
  }
}

void seqClearPattern(uint8_t s, uint8_t p) {
  SeqPattern& pat = seqPat[s][p];
  uint8_t defAttr = polyPackAttr(1, 0, 1);
  for (int i = 0; i < SEQ_MAX_STEPS; i++) {
    pat.val[i] = 60;
    pat.gate[i] = 0;
    pat.gateMod[i] = 0;
    pat.vel[i] = 100;
    pat.ratN[i] = 1;
    pat.mute[i] = 1;
    for (int v = 0; v < SEQ_POLY_VOICES; v++) {
      pat.polyNote[i][v] = 60;
      pat.polyVel[i][v] = 0;
      pat.polyAttr[i][v] = defAttr;
    }
  }
  pat.stepsIdx = 2;
  pat.base = 4;
  pat.baseMod = 0;
  pat.dir = 0;
  pat.ratLenIdx = 3;
}

void seqDeleteNotes(uint8_t s, uint8_t p) {
  SeqPattern& pat = seqPat[s][p];
  seqClearRecState(s);
  if (seqRoute[s].mode == SEQ_MODE_POLY || seqRoute[s].mode == SEQ_MODE_DRUM) {
    uint8_t defAttr = polyPackAttr(1, 0, 1);
    for (int i = 0; i < SEQ_MAX_STEPS; i++) {
      for (int v = 0; v < SEQ_POLY_VOICES; v++) {
        pat.polyNote[i][v] = 60;
        pat.polyVel[i][v] = 0;
        pat.polyAttr[i][v] = defAttr;
      }
    }
  } else {
    for (int i = 0; i < SEQ_MAX_STEPS; i++) {
      pat.val[i] = 60;
      pat.gate[i] = 0;
      pat.gateMod[i] = 0;
      pat.vel[i] = 100;
      pat.ratN[i] = 1;
      pat.mute[i] = 1;
    }
  }
}

void seqShiftPattern(uint8_t s, uint8_t p, int delta) {
  SeqPattern& pat = seqPat[s][p];
  int n = seqStepsOf(pat);
  if (n < 2) {
    return;
  }
  int d = ((delta % n) + n) % n;
  if (d == 0) {
    return;
  }
  uint8_t tmp[SEQ_MAX_STEPS];
  uint8_t* arrs[6] = { pat.val, pat.gate, pat.gateMod, pat.vel, pat.ratN, pat.mute };
  for (int a = 0; a < 6; a++) {
    for (int i = 0; i < n; i++) {
      tmp[(i + d) % n] = arrs[a][i];
    }
    for (int i = 0; i < n; i++) {
      arrs[a][i] = tmp[i];
    }
  }
  uint8_t tmpPoly[SEQ_MAX_STEPS][SEQ_POLY_VOICES];
  uint8_t (*polyArrs[3])[SEQ_POLY_VOICES] = {
    pat.polyNote, pat.polyVel, pat.polyAttr
  };
  for (int a = 0; a < 3; a++) {
    for (int v = 0; v < SEQ_POLY_VOICES; v++) {
      for (int i = 0; i < n; i++) {
        tmpPoly[(i + d) % n][v] = polyArrs[a][i][v];
      }
    }
    for (int v = 0; v < SEQ_POLY_VOICES; v++) {
      for (int i = 0; i < n; i++) {
        polyArrs[a][i][v] = tmpPoly[i][v];
      }
    }
  }
}

void setSeqDefaults() {
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    activePat[s] = 0;
    pendingPat[s] = -1;
    seqPatStepsDone[s] = 0;
    for (uint8_t p = 0; p < SEQ_PATTERNS; p++) {
      seqClearPattern(s, p);
    }
    seqRecMode[s] = 0;
    seqTranspose[s] = 0;
    seqRestartTrig[s] = 0;
    seqOneShot[s] = 0;
    seqOSPlaying[s] = false;
    seqInSrc[s] = 3;
    seqInCh[s] = 0;
    seqDrumMap[s] = 0;
    seqCur[s] = -1;
    seqDirSign[s] = 1;
    seqStepLeft[s] = 0;
    seqTgt12[s] = 0;
    seqOut12[s] = 0;
    seqActiveNotes[s] = 0;
    seqGateActive[s] = false;
    seqNoteOnSeq[s] = 0;
    seqClearRecState(s);
    seqSel[s] = 0;
    pianoDefGate[s] = 1;
    pianoDefGateMod[s] = 0;
    pianoDefVel[s] = 100;
    pianoDefRat[s] = 1;
    pianoKeyIdx[s] = seqNoteToKeyIdx(s, 60);
    pianoViewBottom[s] = (pianoKeyIdx[s] >= 5) ? (pianoKeyIdx[s] - 5) : 0;
    seqClampView(s);
    for (int i = 0; i < SEQ_EV_MAX; i++) {
      seqEv[s][i].type = 0;
    }
  }
}

// ---- Song Clip & Timeline Engine ----

void songClearAll() {
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    songRecActive[s] = false;
    for (uint8_t c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
      songClips[s][c] = { 0, 0, 0, 0 };
    }
  }
}

void setSongDefaults() {
  songClearAll();
  songGridIdx = 1;  // Default 1/16
  songInSrc = 3;
  songInCh = 0;
  songTimeMode = 0;
  songLoopMode = 0;
  songPlayTick = 0;
  songCursor32 = 0;
  songViewStart32 = 0;
  songSelSeq = 0;
  songPrePat = 0;
  songPreLen = 0;
  songRecMode = false;
}

uint32_t songGetEndTick() {
  uint32_t maxEnd32 = 0;
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    for (uint8_t c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
      uint16_t len = songClips[s][c].len32;
      if (len > 0) {
        uint32_t e = (uint32_t)songClips[s][c].start32 + (uint32_t)len;
        if (e > maxEnd32) {
          maxEnd32 = e;
        }
      }
    }
  }
  return maxEnd32 * 12UL;
}

uint32_t songPatternFullTicks(uint8_t s, uint8_t patIdx) {
  const SeqPattern& pat = seqPat[s][patIdx];
  uint16_t st = modTicks(BASE_TICKS[pat.base], pat.baseMod);
  if (st < 1) {
    st = 1;
  }
  return (uint32_t)seqStepsOf(pat) * (uint32_t)st;
}

uint16_t songCalcClipLen32(uint8_t s, uint8_t patIdx, uint8_t lenMode) {
  uint32_t fullTicks = songPatternFullTicks(s, patIdx);
  uint32_t div = 1;
  if (lenMode == 1) {
    div = 2;
  } else if (lenMode == 2) {
    div = 4;
  } else if (lenMode == 3) {
    div = 8;
  } else if (lenMode == 4) {
    div = 16;
  }
  uint32_t ticks = fullTicks / div;
  if (ticks < 12) {
    ticks = 12;
  }
  uint32_t l32 = (ticks + 6) / 12;
  if (l32 < 1) {
    l32 = 1;
  }
  if (l32 > SONG_MAX_32) {
    l32 = SONG_MAX_32;
  }
  return (uint16_t)l32;
}

int8_t songFindClipAt32(uint8_t s, uint16_t pos32) {
  for (uint8_t c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
    uint16_t len = songClips[s][c].len32;
    if (len == 0) {
      continue;
    }
    uint16_t st = songClips[s][c].start32;
    if (pos32 >= st && (uint32_t)pos32 < (uint32_t)st + len) {
      return (int8_t)c;
    }
  }
  return -1;
}

int8_t songFindClipAtTick(uint8_t s, uint32_t tick) {
  for (uint8_t c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
    uint16_t len = songClips[s][c].len32;
    if (len == 0) {
      continue;
    }
    uint32_t stT = (uint32_t)songClips[s][c].start32 * 12UL;
    uint32_t endT = stT + (uint32_t)len * 12UL;
    if (tick >= stT && tick < endT) {
      return (int8_t)c;
    }
  }
  return -1;
}

bool songInsertClip(uint8_t s, uint16_t start32, uint16_t len32, uint8_t pat, uint8_t lenMode, bool mute) {
  if (s >= SEQ_COUNT || start32 >= SONG_MAX_32 || len32 == 0) {
    return false;
  }
  uint32_t newStart = start32;
  uint32_t newEnd = newStart + len32;
  if (newEnd > SONG_MAX_32) {
    newEnd = SONG_MAX_32;
  }
  if (newEnd <= newStart) {
    return false;
  }

  for (uint8_t c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
    SongClip& cl = songClips[s][c];
    if (cl.len32 == 0) {
      continue;
    }
    uint32_t cStart = cl.start32;
    uint32_t cEnd = cStart + cl.len32;
    if (cEnd <= newStart || cStart >= newEnd) {
      continue;
    }
    if (cStart < newStart) {
      cl.len32 = (uint16_t)(newStart - cStart);
    } else if (cEnd <= newEnd) {
      cl.len32 = 0;
    } else {
      cl.start32 = (uint16_t)newEnd;
      cl.len32 = (uint16_t)(cEnd - newEnd);
    }
  }

  for (uint8_t c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
    if (songClips[s][c].len32 == 0) {
      songClips[s][c].start32 = (uint16_t)newStart;
      songClips[s][c].len32 = (uint16_t)(newEnd - newStart);
      songClips[s][c].pat = pat % SEQ_PATTERNS;
      songClips[s][c].flags = (uint8_t)((mute ? 1 : 0) | ((lenMode & 0x07) << 1));
      return true;
    }
  }
  return false;
}

bool songDeleteClipAt(uint8_t s, uint16_t pos32) {
  int8_t idx = songFindClipAt32(s, pos32);
  if (idx < 0) {
    return false;
  }
  songClips[s][idx].len32 = 0;
  return true;
}

bool songToggleMuteAt(uint8_t s, uint16_t pos32) {
  int8_t idx = songFindClipAt32(s, pos32);
  if (idx < 0) {
    return false;
  }
  songClips[s][idx].flags ^= 1;
  return true;
}

uint16_t songQuantizeTickTo32(uint32_t tick) {
  uint16_t g32 = SONG_GRID_32[songGridIdx];
  uint32_t gTicks = (uint32_t)g32 * 12UL;
  uint32_t q32 = ((tick + gTicks / 2) / gTicks) * g32;
  if (q32 >= SONG_MAX_32) {
    q32 = SONG_MAX_32 - g32;
  }
  return (uint16_t)q32;
}

void songFinalizeActiveRec() {
  uint16_t g32 = SONG_GRID_32[songGridIdx];
  uint32_t curTick = (playbackActive() && seqRunning) ? songPlayTick : ((uint32_t)songCursor32 * 12UL);
  uint16_t end32 = songQuantizeTickTo32(curTick);

  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    if (songRecActive[s]) {
      uint32_t e = end32;
      if (e <= songRecStart32[s]) {
        e = (uint32_t)songRecStart32[s] + g32;
      }
      songInsertClip(s, songRecStart32[s], (uint16_t)(e - songRecStart32[s]), songRecPat[s], 0, false);
      songRecActive[s] = false;
    }
  }
}

void songStopRecording() {
  songFinalizeActiveRec();
  songRecMode = false;
}

uint16_t seqStepTicks(uint8_t s) {
  const SeqPattern& pat = seqPat[s][activePat[s]];
  uint16_t t = modTicks(BASE_TICKS[pat.base], pat.baseMod);
  return (t < 1) ? 1 : t;
}

int8_t seqComputeNext(uint8_t s, uint8_t dir, uint8_t nSteps, bool commit) {
  int8_t cur = seqCur[s];
  int8_t sign = seqDirSign[s];
  int8_t last = (int8_t)(nSteps - 1);
  int8_t nxt;

  if (cur >= (int8_t)nSteps) {
    cur = -1;
  }

  switch (dir) {
    case 1:
      nxt = (cur < 0) ? last : (int8_t)((cur + last) % nSteps);
      break;
    case 2:
      if (cur < 0) {
        sign = 1;
        nxt = 0;
      } else if (sign > 0) {
        if (cur >= last) {
          sign = -1;
          nxt = (last > 0) ? (last - 1) : 0;
        } else {
          nxt = cur + 1;
        }
      } else {
        if (cur <= 0) {
          sign = 1;
          nxt = (last > 0) ? 1 : 0;
        } else {
          nxt = cur - 1;
        }
      }
      break;
    case 3:
      nxt = commit ? (int8_t)(fastRandCore0() % nSteps) : ((cur < 0) ? 0 : cur);
      break;
    default:
      nxt = (cur < 0) ? 0 : (int8_t)((cur + 1) % nSteps);
      break;
  }
  if (commit) {
    seqDirSign[s] = sign;
  }
  return nxt;
}

bool seqCycleFinished(uint8_t s, const SeqPattern& pat, uint8_t nSteps) {
  int8_t cur = seqCur[s];
  if (cur < 0) {
    return false;
  }
  switch (pat.dir) {
    case 1:  return (cur == 0);
    case 2:  return (cur == 0 && seqDirSign[s] < 0);
    case 3:  return (seqPatStepsDone[s] >= nSteps);
    default: return (cur >= (int8_t)(nSteps - 1));
  }
}

void seqSendNote(uint8_t tgt, uint8_t ch, uint8_t note, uint8_t vel, bool on) {
  if (tgt != TGT_USB && tgt != TGT_HW) {
    return;
  }
  sendMidiRaw(tgt, (on ? 0x90 : 0x80) | ((ch - 1) & 0x0F), note, on ? vel : 0);
}

void seqEvAdd(uint8_t s, uint32_t at, uint8_t type, uint8_t note, uint8_t vel, uint16_t len, uint8_t tgt, uint8_t ch) {
  for (int i = 0; i < SEQ_EV_MAX; i++) {
    if (seqEv[s][i].type == 0) {
      seqEv[s][i] = { at, len, type, note, vel, tgt, ch };
      return;
    }
  }
  if (type == 2) {
    int victim = -1;
    for (int i = 0; i < SEQ_EV_MAX; i++) {
      if (seqEv[s][i].type == 2 &&
          (victim < 0 || (int32_t)(seqEv[s][i].at - seqEv[s][victim].at) < 0)) {
        victim = i;
      }
    }
    if (victim >= 0) {
      SeqEvent& v = seqEv[s][victim];
      seqSendNote(v.tgt, v.ch, v.note, 0, false);
      if (seqActiveNotes[s] > 0) {
        seqActiveNotes[s]--;
      }
      v = { at, len, type, note, vel, tgt, ch };
      return;
    }
    seqSendNote(tgt, ch, note, 0, false);
    if (seqActiveNotes[s] > 0) {
      seqActiveNotes[s]--;
    }
    if (seqActiveNotes[s] == 0) {
      seqGateActive[s] = false;
    }
  }
}

void seqFlush(uint8_t s) {
  for (int i = 0; i < SEQ_EV_MAX; i++) {
    SeqEvent& e = seqEv[s][i];
    if (e.type == 2) {
      seqSendNote(e.tgt, e.ch, e.note, 0, false);
    }
    e.type = 0;
  }
  seqActiveNotes[s] = 0;
  seqGateActive[s] = false;
}

void seqReset() {
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    seqFlush(s);
    seqCur[s] = -1;
    seqDirSign[s] = 1;
    seqStepLeft[s] = 0;
    seqPatStepsDone[s] = 0;
    pendingPat[s] = -1;
    seqOSPlaying[s] = false;
  }
  subTicksPending = 0;
  songTicks = 0;
  for (int i = 0; i < LFO_COUNT; i++) {
    lfoPhaseErr[i] = 0;
  }
}

void seqLocate(uint32_t ticks) {
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    seqFlush(s);
    seqDirSign[s] = 1;
    seqStepLeft[s] = 0;
    seqPatStepsDone[s] = 0;
    const SeqPattern& pat = seqPat[s][activePat[s]];
    if (pat.dir == 0) {
      uint8_t nSteps = seqStepsOf(pat);
      uint32_t idx = (ticks / seqStepTicks(s)) % nSteps;
      seqCur[s] = (idx == 0) ? -1 : (int8_t)(idx - 1);
      seqPatStepsDone[s] = (uint8_t)idx;
    } else {
      seqCur[s] = -1;
    }
  }
  subTicksPending = 0;
  songTicks = ticks;
  songPlayTick = ticks % ((uint32_t)SONG_MAX_32 * 12UL);
  songCursor32 = (uint16_t)(songPlayTick / 12UL);
  for (int i = 0; i < LFO_COUNT; i++) {
    lfoPhaseErr[i] = 0;
  }
}

void seqResync(uint8_t s) {
  if (s >= SEQ_COUNT) return;
  const SeqPattern& p = seqPat[s][activePat[s]];
  if (p.dir != 0) return;
  uint32_t st = seqStepTicks(s);
  uint32_t n = seqStepsOf(p);
  if (st < 1) st = 1;
  if (n < 1) n = 1;
  uint32_t i = (songTicks / st) % n;
  uint32_t rest = songTicks % st;
  if (rest == 0) {
    seqCur[s] = songTicks ? (int8_t)((i + n - 1) % n) : -1;
    seqStepLeft[s] = 0;
  } else {
    seqCur[s] = (int8_t)i;
    seqStepLeft[s] = (int32_t)(st - rest);
  }
}

void seqProcessEvents(uint8_t s) {
  uint32_t now = seqTickCount;

  for (int i = 0; i < SEQ_EV_MAX; i++) {
    SeqEvent& e = seqEv[s][i];
    if (e.type == 2 && (int32_t)(now - e.at) >= 0) {
      seqSendNote(e.tgt, e.ch, e.note, 0, false);
      e.type = 0;
      if (seqActiveNotes[s] > 0) {
        seqActiveNotes[s]--;
      }
      if (seqActiveNotes[s] == 0) {
        seqGateActive[s] = false;
      }
    }
  }

  for (int i = 0; i < SEQ_EV_MAX; i++) {
    if (seqEv[s][i].type == 1 && (int32_t)(now - seqEv[s][i].at) >= 0) {
      uint8_t note = seqEv[s][i].note;
      uint8_t vel = seqEv[s][i].vel;
      uint8_t tgt = seqEv[s][i].tgt;
      uint8_t ch = seqEv[s][i].ch;
      uint16_t len = seqEv[s][i].len;
      seqEv[s][i].type = 0;

      for (int j = 0; j < SEQ_EV_MAX; j++) {
        SeqEvent& o = seqEv[s][j];
        if (o.type == 2 && o.note == note && o.tgt == tgt && o.ch == ch) {
          seqSendNote(tgt, ch, note, 0, false);
          o.type = 0;
          if (seqActiveNotes[s] > 0) {
            seqActiveNotes[s]--;
          }
        }
      }

      seqSendNote(tgt, ch, note, vel, true);
      if (tgt != TGT_OFF) {
        seqTgt12[s] = (uint16_t)((uint32_t)note * 4095UL / 127UL);
      }
      seqActiveNotes[s]++;
      seqGateActive[s] = true;
      seqNoteOnSeq[s]++;
      seqEvAdd(s, now + len, 2, note, 0, 0, tgt, ch);
    }
  }
}
volatile bool seqLateTick = false;


void seqTriggerStep(uint8_t s, const SeqPattern& pat, int8_t idx) {
  seqCur[s] = idx;
  const OutRoute& r = seqRoute[s];
  uint32_t now = seqTickCount;

  if (r.mode == SEQ_MODE_CC) {
    if (pat.mute[idx]) {
      return;
    }
    if (r.target != TGT_OFF) {
      seqTgt12[s] = (uint16_t)((uint32_t)pat.val[idx] * 4095UL / 127UL);
    }
    return;
  }

  // Bei Nachhol-Ticks keine verspaeteten Note-Ons als Pulk abfeuern (Step-Zaehler & Note-Offs laufen normal)
  if (seqLateTick) {
    return;
  }

  if (r.target == TGT_OFF && !seqFeedsInternal(s)) {
    return;
  }

  if (r.mode == SEQ_MODE_POLY || r.mode == SEQ_MODE_DRUM) {
    bool isDrum = (r.mode == SEQ_MODE_DRUM);
    for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
      uint8_t vel = pat.polyVel[idx][v];
      if (vel == 0) {
        continue;
      }
      uint8_t note;
      if (isDrum) {
        note = pat.polyNote[idx][v];
        if (note > 127) {
          note = 127;
        }
      } else {
        int rawNote = (int)pat.polyNote[idx][v] + (int)seqTranspose[s];
        note = quantizeScaleDown(rawNote);
      }
      uint8_t attr = pat.polyAttr[idx][v];
      uint8_t reps = polyGetRatN(attr);
      if (reps <= 1) {
        const uint8_t G1 = 1;
        uint16_t len = isDrum
          ? GATE_TICKS[G1]
          : modTicks(GATE_TICKS[polyGetGate(attr)], polyGetGateMod(attr));
        if (len < 1) {
          len = 1;
        }
        seqEvAdd(s, now, 1, note, vel, len, r.target, r.ch);
      } else {
        uint16_t rl = RATCHET_TICKS[pat.ratLenIdx];
        uint16_t len = (rl > 1) ? (rl - 1) : 1;
        for (uint8_t k = 0; k < reps; k++) {
          seqEvAdd(s, now + (uint32_t)k * rl, 1, note, vel, len, r.target, r.ch);
        }
      }
    }
    return;
  }

  if (pat.mute[idx]) {
    return;
  }
  int rawNote = (int)pat.val[idx] + (int)seqTranspose[s];
  uint8_t note = quantizeScaleDown(rawNote);
  uint8_t vel = pat.vel[idx];
  if (vel < 1) {
    vel = 1;
  }
  uint8_t reps = pat.ratN[idx];
  if (reps < 1) {
    reps = 1;
  }

  if (reps <= 1) {
    uint16_t len = modTicks(GATE_TICKS[pat.gate[idx]], pat.gateMod[idx]);
    if (len < 1) {
      len = 1;
    }
    seqEvAdd(s, now, 1, note, vel, len, r.target, r.ch);
  } else {
    uint16_t rl = RATCHET_TICKS[pat.ratLenIdx];
    uint16_t len = (rl > 1) ? (rl - 1) : 1;
    for (uint8_t k = 0; k < reps; k++) {
      seqEvAdd(s, now + (uint32_t)k * rl, 1, note, vel, len, r.target, r.ch);
    }
  }
}


static void lfoPhaseLockTick() {
  if (!playbackActive()) {
    return;
  }
  for (int i = 0; i < LFO_COUNT; i++) {
    if (LFO_Sync[i] != 0 || LFO_Retrigger[i] != 1) {
      lfoPhaseErr[i] = 0;
      continue;
    }
    uint32_t cyc = (uint32_t)(384.0f * applyExtension(getDividerFactor(LFO_Div[i]), LFO_DivExt[i]) + 0.5f);
    if (cyc < 1) {
      cyc = 1;
    }
    uint32_t pos = songTicks % cyc;
    uint32_t target = (uint32_t)(((uint64_t)pos << 32) / cyc) + ((uint32_t)LFO_PhaseStart[i] << 20);
    int32_t err = (int32_t)(target - phase[i]);
    if (err > 0x20000000 || err < -0x20000000) {
      phase[i] = target;
      lfoPhaseErr[i] = 0;
    } else {
      lfoPhaseErr[i] = err;
    }
  }
}

static inline void seqQueueLoad() {
  pendingLoadActive = false;
  fsArgBank = pendingLoadBank;
  fsArgPatch = pendingLoadPatch;
  fsDone = false;
  __dmb();
  fsCmd = FS_LOAD;
}

void songTickStep(uint8_t s, uint8_t patIdx, uint32_t relTick) {
  activePat[s] = patIdx;
  const SeqPattern& pat = seqPat[s][patIdx];
  uint16_t stTicks = modTicks(BASE_TICKS[pat.base], pat.baseMod);
  if (stTicks < 1) {
    stTicks = 1;
  }
  if (relTick % stTicks == 0) {
    uint8_t nSteps = seqStepsOf(pat);
    uint32_t stepNum = relTick / stTicks;
    int8_t nxt = 0;
    switch (pat.dir) {
      case 1:
        nxt = (int8_t)((nSteps - 1) - (stepNum % nSteps));
        break;
      case 2:
        if (nSteps <= 1) {
          nxt = 0;
        } else {
          uint32_t period = (uint32_t)(nSteps - 1) * 2UL;
          uint32_t m = stepNum % period;
          nxt = (m < nSteps) ? (int8_t)m : (int8_t)(period - m);
        }
        break;
      case 3:
        nxt = (int8_t)(fastRandCore0() % nSteps);
        break;
      default:
        nxt = (int8_t)(stepNum % nSteps);
        break;
    }
    seqTriggerStep(s, pat, nxt);
  }
}

void seqTick() {
  seqTickCount++;

  if (songModeActive) {
    if ((songPlayTick % 384UL == 0) && pendingLoadActive && fsCmd == FS_NONE) {
      seqQueueLoad();
    }
    for (uint8_t s = 0; s < SEQ_COUNT; s++) {
      if (songRecMode && songRecActive[s]) {
        uint32_t recStartT = (uint32_t)songRecStart32[s] * 12UL;
        if (songPlayTick >= recStartT) {
          songTickStep(s, songRecPat[s], songPlayTick - recStartT);
        } else {
          seqCur[s] = -1;
        }
      } else {
        int8_t cIdx = songFindClipAtTick(s, songPlayTick);
        if (cIdx >= 0 && !(songClips[s][cIdx].flags & 1)) {
          uint32_t startT = (uint32_t)songClips[s][cIdx].start32 * 12UL;
          songTickStep(s, songClips[s][cIdx].pat, songPlayTick - startT);
        } else {
          seqCur[s] = -1;
        }
      }
      seqProcessEvents(s);
    }
    lfoPhaseLockTick();
    songTicks++;
    songPlayTick++;
    if (songLoopMode == 1) {
      uint32_t endT = songGetEndTick();
      if (endT > 0 && songPlayTick >= endT) {
        songPlayTick = 0;
      }
    }
    if (songPlayTick >= (uint32_t)SONG_MAX_32 * 12UL) {
      songPlayTick = 0;
    }
    return;
  }

  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    bool osMode = (seqRoute[s].mode != SEQ_MODE_DRUM && seqRecMode[s] == 2 && seqRestartTrig[s] == 1 && seqOneShot[s]);
    if (osMode && !seqOSPlaying[s]) {
      seqStepLeft[s] = 0;
      if (s == 0 && pendingLoadActive && fsCmd == FS_NONE) {
        seqQueueLoad();
      }
      seqProcessEvents(s);
      continue;
    }
    if (seqStepLeft[s] <= 0) {
      uint8_t p = activePat[s];
      uint8_t nSteps = seqStepsOf(seqPat[s][p]);
      bool endOfPat = seqCycleFinished(s, seqPat[s][p], nSteps);

      if (s == 0 && endOfPat && pendingLoadActive && fsCmd == FS_NONE) {
        seqQueueLoad();
        continue;
      }

      if (osMode && endOfPat) {
        seqOSPlaying[s] = false;
        seqCur[s] = -1;
        seqStepLeft[s] = 0;
        seqDirSign[s] = 1;
        seqPatStepsDone[s] = 0;
        if (pendingPat[s] >= 0) {
          activePat[s] = (uint8_t)pendingPat[s];
          pendingPat[s] = -1;
        }
        seqProcessEvents(s);
        continue;
      }

      if (endOfPat && pendingPat[s] >= 0) {
        activePat[s] = (uint8_t)pendingPat[s];
        pendingPat[s] = -1;
        seqCur[s] = -1;
        seqDirSign[s] = 1;
        seqPatStepsDone[s] = 0;
        p = activePat[s];
        nSteps = seqStepsOf(seqPat[s][p]);
      }

      const SeqPattern& pat = seqPat[s][p];
      int8_t nxt = seqComputeNext(s, pat.dir, nSteps, true);
      if (endOfPat || seqCur[s] < 0) {
        seqPatStepsDone[s] = 1;
      } else if (seqPatStepsDone[s] < 255) {
        seqPatStepsDone[s]++;
      }

      seqTriggerStep(s, pat, nxt);
      uint16_t st = modTicks(BASE_TICKS[pat.base], pat.baseMod);
      seqStepLeft[s] = (st < 1) ? 1 : st;
    }
    seqStepLeft[s]--;
    seqProcessEvents(s);
  }
  lfoPhaseLockTick();
  songTicks++;
}

void seqExternalTick() {
  if (!seqRunning) {
    return;
  }
  while (subTicksPending > 0) {
    seqTick();
    subTicksPending--;
  }
  uint8_t m = SEQ_PPQN / CLOCK_PPQN[clockResIdx];
  subTicksPending = m;
  subPeriodUs = (uint32_t)(quarterNoteTime * 1000000.0f / SEQ_PPQN);
  uint32_t now = micros();
  seqTick();
  subTicksPending--;
  nextSubTickUs = now + subPeriodUs;
}

 void seqClockUpdate() {
  if (syncSource == SYNC_INTERN) {
    seqRunning = internalRunning;
    if (!internalRunning) {
      prevIntern = false;
      seqLateTick = false;
      return;
    }
    uint64_t nowFx = time_us_64() << 8;
    static uint16_t cachedBpm = 0;
    static uint64_t periodFx = 0;
    if (internalBPM != cachedBpm) {
      cachedBpm = internalBPM;
      periodFx = (60000000ULL << 8) / ((uint64_t)internalBPM * SEQ_PPQN);
    }
    if (!prevIntern) {
      prevIntern = true;
      nextIntFx = nowFx;
    }

    // Alle faelligen Ticks lueckenlos zaehlen; alle bis auf den letzten aktuellen Tick
    // werden als Nachhol-Tick (seqLateTick = true) ohne verspaetete Note-Ons abgearbeitet.
    uint16_t safety = 0;
    while (nowFx >= nextIntFx) {
      uint64_t followingFx = nextIntFx + periodFx;
      seqLateTick = (nowFx >= followingFx);
      seqTick();
      nextIntFx = followingFx;
      if (++safety >= 512) {
        // Extremfall (> 5 Takte Stau): Raster phasenrichtig vorspringen, ohne Phasen-Offset zu verlieren
        uint64_t missed = (nowFx - nextIntFx) / periodFx;
        nextIntFx += missed * periodFx;
        break;
      }
    }
    seqLateTick = false;
  } else {
    prevIntern = false;
    if (!seqRunning) {
      seqLateTick = false;
      return;
    }
    uint32_t now = micros();
    while (subTicksPending > 0 && (int32_t)(now - nextSubTickUs) >= 0) {
      uint32_t followingUs = nextSubTickUs + subPeriodUs;
      seqLateTick = (subTicksPending > 1 && (int32_t)(now - followingUs) >= 0);
      seqTick();
      subTicksPending--;
      nextSubTickUs = followingUs;
    }
    seqLateTick = false;
  }
}


uint8_t seqFindClosestGate(uint32_t ticks) {
  uint8_t best = 0;
  uint32_t bestDiff = 0xFFFFFFFFUL;
  for (uint8_t g = 0; g < 6; g++) {
    uint32_t diff = (ticks > GATE_TICKS[g]) ? (ticks - GATE_TICKS[g]) : (GATE_TICKS[g] - ticks);
    if (diff < bestDiff) {
      bestDiff = diff;
      best = g;
    }
  }
  return best;
}

void songHandleNote(uint8_t src, uint8_t ch, uint8_t note, bool on) {
  if (!songModeActive || !songRecMode) {
    return;
  }
  if (!((songInSrc >> src) & 1)) {
    return;
  }
  if (songInCh != 0 && songInCh != ch) {
    return;
  }

  // Standard DAW (C3=60): C2=48, D2=50, E2=52, F2=53, G2=55, A2=57
  int8_t s = -1;
  if (note == 48) s = 0;
  else if (note == 50) s = 1;
  else if (note == 52) s = 2;
  else if (note == 53) s = 3;
  else if (note == 55) s = 4;
  else if (note == 57) s = 5;
  if (s < 0 || s >= SEQ_COUNT) {
    return;
  }

  uint32_t curTick = (playbackActive() && seqRunning) ? songPlayTick : ((uint32_t)songCursor32 * 12UL);
  uint16_t q32 = songQuantizeTickTo32(curTick);
  uint16_t g32 = SONG_GRID_32[songGridIdx];

  if (on) {
    if (!songRecActive[s]) {
      songRecActive[s] = true;
      songRecStart32[s] = q32;
      songRecPat[s] = songPrePat;
    }
  } else if (songRecActive[s]) {
    uint32_t end32 = q32;
    if (end32 <= songRecStart32[s]) {
      end32 = (uint32_t)songRecStart32[s] + g32;
    }
    songInsertClip((uint8_t)s, songRecStart32[s], (uint16_t)(end32 - songRecStart32[s]), songRecPat[s], 0, false);
    songRecActive[s] = false;
  }
}

void seqHandleNote(uint8_t src, uint8_t ch, uint8_t note, uint8_t vel, bool on) {
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    uint8_t mode = seqRoute[s].mode;
    if (mode == SEQ_MODE_CC) {
      continue;
    }
    if (!((seqInSrc[s] >> src) & 1)) {
      continue;
    }
    if (seqInCh[s] != 0 && seqInCh[s] != ch) {
      continue;
    }

    uint8_t p = activePat[s];
    SeqPattern& pat = seqPat[s][p];
    uint8_t nSteps = seqStepsOf(pat);

    if (seqRecMode[s] == 2) {
      if (mode == SEQ_MODE_DRUM) {
        continue;
      }
      if (on) {
        seqTranspose[s] = (int8_t)((int)note - TRANSPOSE_REF_NOTE);
        if (seqRestartTrig[s] == 1) {
          seqFlush(s);
          seqCur[s] = -1;
          seqDirSign[s] = 1;
          seqStepLeft[s] = 0;
          seqPatStepsDone[s] = 0;
          if (seqOneShot[s]) {
            seqOSPlaying[s] = true;
          }
        }
      }
    } else if (seqRecMode[s] == 1) {
      // Automatisches MIDI-Through nur während der Aufnahme auf Ziel-Port & -Kanal des Sequencers
      const OutRoute& r = seqRoute[s];
      if (r.target == TGT_USB || r.target == TGT_HW) {
        uint8_t outNote = (mode == SEQ_MODE_DRUM) ? note : quantizeScaleDown(note);
        if (outNote > 127) {
          outNote = 127;
        }
        seqSendNote(r.target, r.ch, outNote, on ? vel : 0, on);
      }

      if (mode == SEQ_MODE_POLY || mode == SEQ_MODE_DRUM) {
        bool isDrum = (mode == SEQ_MODE_DRUM);
        if (on) {
          int32_t len = seqStepTicks(s);
          int32_t elapsed = len - seqStepLeft[s];
          if (elapsed < 0) {
            elapsed = 0;
          }
          int8_t idx = seqCur[s];
          if (idx < 0 || idx >= (int8_t)nSteps) {
            idx = (seqSel[s] < nSteps) ? (int8_t)seqSel[s] : 0;
          }
          if (seqRunning && playbackActive() && elapsed * 2 >= len) {
            idx = seqComputeNext(s, pat.dir, nSteps, false);
          }

          uint8_t qNote = isDrum ? note : quantizeScaleDown(note);
          if (qNote > PIANO_MAX_NOTE) {
            qNote = PIANO_MAX_NOTE;
          }
          uint8_t vVal = (vel < 1) ? 1 : vel;

          int8_t slot = -1;
          for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
            if (pat.polyVel[idx][v] > 0 && pat.polyNote[idx][v] == qNote) {
              slot = (int8_t)v;
              break;
            }
          }
          if (slot < 0) {
            for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
              if (pat.polyVel[idx][v] == 0) {
                slot = (int8_t)v;
                break;
              }
            }
          }
          if (slot >= 0) {
            pat.polyNote[idx][slot] = qNote;
            pat.polyVel[idx][slot] = vVal;
            pat.polyAttr[idx][slot] = polyPackAttr(isDrum ? 1 : pianoDefGate[s], 0, 1);

            if (!isDrum) {
              int8_t rSlot = -1;
              for (uint8_t r = 0; r < SEQ_POLY_VOICES; r++) {
                if (polyRec[s][r].active && polyRec[s][r].note == note && polyRec[s][r].pat == p) {
                  rSlot = (int8_t)r;
                  break;
                }
                if (!polyRec[s][r].active && rSlot < 0) {
                  rSlot = (int8_t)r;
                }
              }
              if (rSlot >= 0) {
                polyRec[s][rSlot] = { true, idx, (uint8_t)slot, p, note, seqTickCount };
              }
            }
          }
        } else if (!isDrum) {
          for (uint8_t r = 0; r < SEQ_POLY_VOICES; r++) {
            PolyRecVoice& rv = polyRec[s][r];
            if (rv.active && rv.note == note && rv.pat == p) {
              uint32_t d = seqTickCount - rv.startTick;
              uint8_t best = seqFindClosestGate(d);
              polySetGate(pat.polyAttr[rv.idx][rv.slot], best);
              polySetGateMod(pat.polyAttr[rv.idx][rv.slot], 0);
              rv.active = false;
              break;
            }
          }
        }
      } else {
        if (on) {
          int32_t len = seqStepTicks(s);
          int32_t elapsed = len - seqStepLeft[s];
          if (elapsed < 0) {
            elapsed = 0;
          }
          int8_t idx = seqCur[s];
          if (idx < 0 || idx >= (int8_t)nSteps) {
            idx = (seqSel[s] < nSteps) ? (int8_t)seqSel[s] : 0;
          }
          if (seqRunning && playbackActive() && elapsed * 2 >= len) {
            idx = seqComputeNext(s, pat.dir, nSteps, false);
          }
          pat.val[idx] = quantizeScaleDown(note);
          pat.vel[idx] = (vel < 1) ? 1 : vel;
          pat.mute[idx] = 0;
          recActive[s] = true;
          recIdx[s] = idx;
          recPat[s] = p;
          recNote[s] = note;
          recStart[s] = seqTickCount;
        } else if (recActive[s] && recNote[s] == note && recPat[s] == p) {
          uint32_t d = seqTickCount - recStart[s];
          uint8_t best = seqFindClosestGate(d);
          pat.gate[recIdx[s]] = best;
          pat.gateMod[recIdx[s]] = 0;

          uint32_t stepLen = seqStepTicks(s);
          uint32_t gateLen = GATE_TICKS[best];
          if (gateLen > stepLen && stepLen > 0) {
            uint8_t totalSteps = (uint8_t)((gateLen + stepLen / 2) / stepLen);
            if (totalSteps > nSteps) {
              totalSteps = nSteps;
            }
            int8_t dirStep = (pat.dir == 1) ? -1 : 1;
            for (uint8_t k = 1; k < totalSteps; k++) {
              int8_t mIdx = (int8_t)((recIdx[s] + dirStep * (int8_t)k + (int8_t)nSteps * 4) % (int8_t)nSteps);
              pat.mute[mIdx] = 1;
            }
          }
          recActive[s] = false;
        }
      }
    }
  }
}
 

// ==================== DEFAULTS & TRANSPORT ====================

void setGlobalDefaults() {
  syncSource = SYNC_USB;
  clockResIdx = 0;
  thruSource = 0;
  thruTarget = 0;
  midiInSel = 3;
  rgbBrightness = 64;
  uiTheme = 0;
  for (int i = 0; i < DAC_COUNT; i++) {
    directCV[i] = { 0, 1, 1 };
    dcvTarget[i] = 0;
    dcvCur[i] = 0;
  }
  for (int p = 0; p < 2; p++) {
    for (int c = 0; c < 16; c++) {
      lastChNoteMs[p][c] = 0;
    }
  }
}

void setLFOdefaults() {
  for (int i = 0; i < LFO_COUNT; i++) {
    LFO_Sync[i] = 0;
    LFO_Freq[i] = 1.30f;
    LFO_Div[i] = 8;
    LFO_DivExt[i] = 0;
    LFO_PhaseStart[i] = 0;
    LFO_Wave[i] = 2;
    LFO_Amp[i] = 4095;
    LFO_Offset[i] = 0;
    LFO_Retrigger[i] = 3;
    phase[i] = 0;
    phaseInc[i] = 0;
    randomSH[i] = 0;
    lfoLastSeqCnt[i] = 0;
  }
}

void setRoutingDefaults() {
  for (int i = 0; i < LFO_COUNT; i++) {
    lfoRoute[i] = { TGT_OFF, 1, 1, 0 };
  }
  lfoRoute[0].target = TGT_CV0;
  lfoRoute[1].target = TGT_CV1;

  for (int i = 0; i < ENV_COUNT; i++) {
    adsrIn[i] = { 0, 0, 1 };
    adsrRoute[i] = { TGT_OFF, 1, 1, 0 };
  }
  for (int i = 0; i < SEQ_COUNT; i++) {
    seqRoute[i] = { TGT_OFF, 128, 1, SEQ_MODE_MONO };
  }
}

void adsrRecalc(uint8_t i) {
  float tMin = (adsrSpeed[i] == 0) ? 0.001f : 0.01f;
  float tMax = (adsrSpeed[i] == 0) ? 2.0f : 20.0f;
  float ratio = tMax / tMin;
  float tA = tMin * powf(ratio, adsrP[i][0] / 127.0f);
  float tD = tMin * powf(ratio, adsrP[i][1] / 127.0f);
  float tR = tMin * powf(ratio, adsrP[i][3] / 127.0f);

  float sus = adsrP[i][2] / 127.0f;
  if (adsrCurve[i] == 0) {
    sus = sqrtf(sus);
  }
  uint32_t susL = (uint32_t)(sus * (float)ADSR_MAX);

  uint32_t atk = (uint32_t)((float)ADSR_MAX / (tA * SAMPLE_RATE));
  uint32_t dec = (uint32_t)((float)(ADSR_MAX - susL) / (tD * SAMPLE_RATE));
  uint32_t rel = (uint32_t)((float)ADSR_MAX / (tR * SAMPLE_RATE));
  if (atk < 1) {
    atk = 1;
  }
  if (dec < 1) {
    dec = 1;
  }
  if (rel < 1) {
    rel = 1;
  }

  adsrSus[i] = susL;
  adsrAtk[i] = atk;
  adsrDec[i] = dec;
  adsrRel[i] = rel;
}

void setADSRdefaults() {
  for (int i = 0; i < ENV_COUNT; i++) {
    adsrP[i][0] = 10;
    adsrP[i][1] = 40;
    adsrP[i][2] = 80;
    adsrP[i][3] = 40;
    adsrCurve[i] = 0;
    adsrSpeed[i] = 0;
    adsrLevel[i] = 0;
    adsrStage[i] = ENV_IDLE;
    adsrPrevGate[i] = false;
    adsrGate[i] = false;
    adsrOut[i] = 0;
    adsrLastSeqCnt[i] = 0;
    for (int k = 0; k < 4; k++) {
      adsrHeld[i][k] = 0;
    }
    adsrRecalc(i);
  }
}

void updatePatchBanner() {
  snprintf(patchBanner, sizeof(patchBanner), "%c-%03u %s",
           'A' + curBank, (unsigned)curPatch, curPatchName);
}

void resetAllToPatchDefaults() {
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    seqFlush(s);
  }
  internalBPM = 120;
  scaleBase = 0;
  scaleType = 0;
  setLFOdefaults();
  setRoutingDefaults();
  setADSRdefaults();
  setSeqDefaults();
  setSongDefaults();
  for (int i = 0; i < LFO_COUNT + ENV_COUNT + SEQ_COUNT; i++) {
    modLast[i] = -1;
  }
  strcpy(curPatchName, "init");
  updatePatchBanner();
  seqReset();
}

void globalTransportStop() {
  internalRunning = false;
  seqRunning = false;
  seqReset();
  for (int i = 0; i < LFO_COUNT; i++) {
    phase[i] = (uint32_t)LFO_PhaseStart[i] << 20;
    lfoLastSeqCnt[i] = 0;
  }
  for (int i = 0; i < ENV_COUNT; i++) {
    for (int k = 0; k < 4; k++) {
      adsrHeld[i][k] = 0;
    }
    adsrGate[i] = false;
    adsrPrevGate[i] = false;
    adsrStage[i] = ENV_IDLE;
    adsrLevel[i] = 0;
    adsrOut[i] = 0;
    adsrLastSeqCnt[i] = 0;
  }
  for (int s = 0; s < SEQ_COUNT; s++) {
    seqNoteOnSeq[s] = 0;
  }
  for (int i = 0; i < LFO_COUNT + ENV_COUNT + SEQ_COUNT; i++) {
    modLast[i] = -1;
  }
}

void globalTransportStart() {
  for (int i = 0; i < LFO_COUNT; i++) {
    phase[i] = (uint32_t)LFO_PhaseStart[i] << 20;
    lfoLastSeqCnt[i] = 0;
  }
  for (int i = 0; i < ENV_COUNT; i++) {
    adsrLevel[i] = 0;
    adsrStage[i] = ENV_IDLE;
    adsrOut[i] = 0;
    adsrLastSeqCnt[i] = 0;
  }
  for (int s = 0; s < SEQ_COUNT; s++) {
    seqNoteOnSeq[s] = 0;
  }
  for (int i = 0; i < LFO_COUNT + ENV_COUNT + SEQ_COUNT; i++) {
    modLast[i] = -1;
  }
  seqReset();
  prevIntern = false;
  internalRunning = true;
  seqRunning = true;
}

void songTransportStop(bool resetCursor) {
  songFinalizeActiveRec();
  internalRunning = false;
  seqRunning = false;
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    seqFlush(s);
    seqCur[s] = -1;
  }
  if (resetCursor) {
    songCursor32 = 0;
    songPlayTick = 0;
    songTicks = 0;
  } else {
    songCursor32 = (uint16_t)((songPlayTick / 12UL) % SONG_MAX_32);
  }
  for (int i = 0; i < LFO_COUNT + ENV_COUNT + SEQ_COUNT; i++) {
    modLast[i] = -1;
  }
}

void songTransportStart() {
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    seqFlush(s);
    seqCur[s] = -1;
    seqNoteOnSeq[s] = 0;
  }
  songPlayTick = (uint32_t)songCursor32 * 12UL;
  songTicks = songPlayTick;
  for (int i = 0; i < LFO_COUNT; i++) {
    phase[i] = (uint32_t)LFO_PhaseStart[i] << 20;
    lfoLastSeqCnt[i] = 0;
  }
  for (int i = 0; i < ENV_COUNT; i++) {
    adsrLevel[i] = 0;
    adsrStage[i] = ENV_IDLE;
    adsrOut[i] = 0;
    adsrLastSeqCnt[i] = 0;
  }
  for (int i = 0; i < LFO_COUNT + ENV_COUNT + SEQ_COUNT; i++) {
    modLast[i] = -1;
  }
  prevIntern = false;
  internalRunning = true;
  seqRunning = true;
}

// ==================== MIDI EMPFANGEN ====================

bool isSyncSrc(uint8_t src) {
  return (syncSource == SYNC_USB && src == PORT_USB) || (syncSource == SYNC_MIDI && src == PORT_HW);
}

void handleClockTick(uint8_t src) {
  if (!isSyncSrc(src)) {
    return;
  }

  uint32_t now = micros();
  uint32_t delta = now - lastClockMicros;
  lastClockMicros = now;

  uint8_t n = CLOCK_PPQN[clockResIdx];
  if (delta == 0 || delta > 1000000UL) {
    clockHistHead = 0;
    clockHistCount = 0;
  } else if (clockHistCount > 0) {
    uint32_t totalUs;
    float q;
    if (clockHistCount >= n) {
      totalUs = now - clockHist[clockHistHead];
      q = totalUs / 1000000.0f;
    } else {
      totalUs = now - clockHist[0];
      q = (totalUs / 1000000.0f) * ((float)n / (float)clockHistCount);
    }
    if (q >= 0.1f && q <= 4.0f) {
      if (clockHistCount < 4) {
        quarterNoteTime = q;
      } else {
        float alpha = (fabsf(q - quarterNoteTime) > quarterNoteTime * 0.15f) ? 0.5f : 0.2f;
        quarterNoteTime += (q - quarterNoteTime) * alpha;
      }
    }
  }

  clockHist[clockHistHead] = now;
  clockHistHead = (clockHistHead + 1) % n;
  if (clockHistCount < n) {
    clockHistCount++;
  }

  seqExternalTick();
}

void lfoRestartPhases() {
  for (int i = 0; i < LFO_COUNT; i++) {
    if (LFO_Retrigger[i] == 1 || LFO_Retrigger[i] == 3) {
      phase[i] = (uint32_t)LFO_PhaseStart[i] << 20;
    }
  }
}

void handleTransportStart(uint8_t src) {
  if (!isSyncSrc(src)) {
    return;
  }
  lfoRestartPhases();
  seqReset();
  songPlayTick = 0;
  songCursor32 = 0;
  seqRunning = true;
}

void handleTransportContinue(uint8_t src) {
  if (!isSyncSrc(src)) {
    return;
  }
  subTicksPending = 0;
  seqRunning = true;
}

void onSyncConfigChanged() {
  clockHistHead = 0;
  clockHistCount = 0;
  lastClockMicros = 0;
  subTicksPending = 0;
  prevIntern = false;
  if (syncSource != SYNC_INTERN) {
    seqRunning = true;
  } else {
    quarterNoteTime = 60.0f / (float)internalBPM;
  }
}

void handleTransportStop(uint8_t src) {
  if (!isSyncSrc(src)) {
    return;
  }
  songFinalizeActiveRec();
  seqRunning = false;
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    seqFlush(s);
  }
}

void handleSongPosition(uint8_t src, uint8_t lsb, uint8_t msb) {
  if (!isSyncSrc(src)) {
    return;
  }
  uint32_t sixteenths = ((uint32_t)(msb & 0x7F) << 7) | (lsb & 0x7F);
  seqLocate(sixteenths * 24UL);
}

void adsrUpdateGate(uint8_t i) {
  bool any = false;
  for (int k = 0; k < 4; k++) {
    if (adsrHeld[i][k]) {
      any = true;
    }
  }
  adsrGate[i] = any;
}

void handleNote(uint8_t src, uint8_t ch, uint8_t note, bool on) {
  for (uint8_t i = 0; i < ENV_COUNT; i++) {
    if (adsrIn[i].source == src + 1 && adsrIn[i].ch == ch) {
      uint8_t idx = note >> 5;
      uint32_t bit = 1UL << (note & 31);
      if (on) {
        adsrHeld[i][idx] |= bit;
      } else {
        adsrHeld[i][idx] &= ~bit;
      }
      adsrUpdateGate(i);
    }
  }
}

void handleCC(uint8_t src, uint8_t ch, uint8_t cc, uint8_t val) {
  for (uint8_t k = 0; k < DAC_COUNT; k++) {
    if (directCV[k].source == src + 1 && directCV[k].ch == ch && directCV[k].cc == cc) {
      dcvTarget[k] = (uint16_t)((val * 4095UL) / 127UL);
    }
  }
  if (cc == 123) {
    for (uint8_t i = 0; i < ENV_COUNT; i++) {
      if (adsrIn[i].source == src + 1 && adsrIn[i].ch == ch) {
        for (int k = 0; k < 4; k++) {
          adsrHeld[i][k] = 0;
        }
        adsrUpdateGate(i);
      }
    }
  }
}

void midiThrough(uint8_t src, uint8_t status, uint8_t d1, uint8_t d2) {
  if (thruSource != src + 1) {
    return;
  }
  if (thruTarget == 0 || thruTarget == thruSource) {
    return;
  }
  if (status >= 0xF0 && status < 0xF8) {
    return;
  }
  sendMidiRaw(thruTarget, status, d1, d2);
}

void processMidiMessage(uint8_t src, uint8_t status, uint8_t d1, uint8_t d2) {
  if (status != 0xF8 && status != 0xFE) {
    lastEventMs[src] = millis();
  }

  if (status < 0xF8) {
    d1 &= 0x7F;
    d2 &= 0x7F;
  }

  midiThrough(src, status, d1, d2);

  if (status >= 0xF8) {
    if (status == 0xF8) {
      handleClockTick(src);
    } else if (status == 0xFA) {
      handleTransportStart(src);
    } else if (status == 0xFB) {
      handleTransportContinue(src);
    } else if (status == 0xFC) {
      handleTransportStop(src);
    }
    return;
  }
  if (status == 0xF2) {
    handleSongPosition(src, d1, d2);
    return;
  }
  if (status >= 0xF0) {
    return;
  }

  uint8_t type = status & 0xF0;
  uint8_t ch = (status & 0x0F) + 1;
  if (type == 0x90 && d2 > 0) {
    lastChNoteMs[src][ch - 1] = millis();
  }

  if (!((midiInSel >> src) & 1)) {
    return;
  }

  if (type == 0x90 && d2 > 0) {
    if (playbackActive()) {
      handleNote(src, ch, d1, true);
    }
    if (songModeActive && songRecMode) {
      songHandleNote(src, ch, d1, true);
    } else {
      seqHandleNote(src, ch, d1, d2, true);
    }
    for (int i = 0; i < LFO_COUNT; i++) {
      if (LFO_Retrigger[i] == 2 || LFO_Retrigger[i] == 3) {
        phase[i] = (uint32_t)LFO_PhaseStart[i] << 20;
      }
    }
  } else if (type == 0x80 || type == 0x90) {
    handleNote(src, ch, d1, false);
    if (songModeActive && songRecMode) {
      songHandleNote(src, ch, d1, false);
    } else {
      seqHandleNote(src, ch, d1, 0, false);
    }
  } else if (type == 0xB0) {
    handleCC(src, ch, d1, d2);
  }
}

void pollUsbMidi() {
  for (uint8_t n = 0; n < 32; n++) {
    midiEventPacket_t rx;
    if (!usbMidiRead(rx)) {  // Sperre ist hier wieder frei, processMidiMessage darf senden
      break;
    }
    uint8_t cin = rx.header & 0x0F;
    if (cin >= 0x4 && cin <= 0x7) {
      continue;
    }
    processMidiMessage(PORT_USB, rx.byte1, rx.byte2, rx.byte3);
  }
}

uint8_t hwStatus = 0;
uint8_t hwData[2];
uint8_t hwCount = 0;
uint8_t hwExpected = 0;
bool hwSysex = false;

void pollHwMidi() {
  uint8_t budget = 32;
  while (Serial1.available() && budget--) {
    uint8_t b = Serial1.read();

    if (b >= 0xF8) {
      processMidiMessage(PORT_HW, b, 0, 0);
      continue;
    }

    if (b & 0x80) {
      if (b == 0xF0) {
        hwSysex = true;
        hwStatus = 0;
        continue;
      }
      if (b == 0xF7) {
        hwSysex = false;
        hwStatus = 0;
        continue;
      }
      hwSysex = false;
      if (b == 0xF2) {
        hwStatus = 0xF2;
        hwCount = 0;
        hwExpected = 2;
        continue;
      }
      if (b >= 0xF0) {
        hwStatus = 0;
        continue;
      }
      hwStatus = b;
      hwCount = 0;
      uint8_t t = b & 0xF0;
      hwExpected = (t == 0xC0 || t == 0xD0) ? 1 : 2;
    } else if (hwStatus && !hwSysex) {
      hwData[hwCount++] = b;
      if (hwCount >= hwExpected) {
        processMidiMessage(PORT_HW, hwStatus, hwData[0], (hwExpected == 2) ? hwData[1] : 0);
        hwCount = 0;
        if (hwStatus == 0xF2) {
          hwStatus = 0;
        }
      }
    }
  }
}

// ==================== MCP23017 HANDLING (40ms Entprellung) ====================

void initMCP23017() {
  mcp.init();
  mcp.portMode(MCP23017Port::A, 0b11111111, 0xFF, 0xFF);
  mcp.portMode(MCP23017Port::B, 0b11111111, 0xFF, 0xFF);
  mcp.interruptMode(MCP23017InterruptMode::Or);
  mcp.interrupt(MCP23017Port::B, CHANGE);
  mcp.interrupt(MCP23017Port::A, CHANGE);
  Wire.clearTimeoutFlag();
  uint8_t initA = mcp.readPort(MCP23017Port::A);
  uint8_t initB = mcp.readPort(MCP23017Port::B);
  if (!Wire.getTimeoutFlag()) {
    mcp_lastState = (initB << 8) | initA;
  }
  for (int i = 0; i < 16; i++) {
    lastBtnEdgeMs[i] = 0;
  }
  mcp.clearInterrupts();
  Wire.clearTimeoutFlag();
}

void MCP23017_IRQ() {
  MCP23107_IRQ_Flag = true;
}

void handleMCP() {
  static uint32_t retryAt = 0;
  static bool needReinit = false;
  uint32_t now = millis();

  if ((int32_t)(now - retryAt) < 0) {
    return;
  }

  bool needPoll = MCP23107_IRQ_Flag
               || (digitalRead(MCP23017_INT_PIN) == LOW)
               || ((uint32_t)(now - lastMcpPollMs) >= 15);
  if (!needPoll) {
    return;
  }

  MCP23107_IRQ_Flag = false;
  lastMcpPollMs = now;

  if (needReinit) {
    needReinit = false;
    initMCP23017();
  }

  uint8_t portA = 0xFF;
  uint8_t portB = 0xFF;
  Wire.clearTimeoutFlag();
  mcp.readRegister(MCP23017Register::GPIO_A, portA, portB);

  if (Wire.getTimeoutFlag()) {
    Wire.clearTimeoutFlag();
    needReinit = true;
    retryAt = millis() + 500;
    return;
  }

  uint16_t currentState = (portB << 8) | portA;
  for (int i = 0; i < 16; i++) {
    uint16_t mask = (uint16_t)(1u << i);
    if ((currentState ^ mcp_lastState) & mask) {
      if ((uint32_t)(now - lastBtnEdgeMs[i]) < 40) {
        continue;
      }
      lastBtnEdgeMs[i] = now;

      bool nowPressed = !(currentState & mask);
      bool wasPressed = !(mcp_lastState & mask);

      if (nowPressed && !wasPressed) {
        button_press_time[i] = now;
        buttonDown[i] = true;
        trigger_flag[i] = 1;
      } else if (!nowPressed && wasPressed) {
        buttonDown[i] = false;
        release_flag[i] = 1;
      }
      mcp_lastState = (mcp_lastState & ~mask) | (currentState & mask);
    }
  }
}

// ==================== WS2812 RGB LED (GP23 via PIO) ====================

#define ws2812_wrap_target 0
#define ws2812_wrap 3
#define ws2812_T1 2
#define ws2812_T2 5
#define ws2812_T3 3

static const uint16_t ws2812_program_instructions[] = {
  0x6221,
  0x1123,
  0x1400,
  0xa442,
};

static const struct pio_program ws2812_program = {
  .instructions = ws2812_program_instructions,
  .length = 4,
  .origin = -1,
};

PIO wsPio = pio1;
uint wsSm = 0;
uint wsOffset = 0;
bool wsReady = false;
uint32_t lastRgbMs = 0;
uint32_t lastGrbSent = 0xFFFFFFFFUL;

static inline void ws2812_program_init(PIO pio, uint sm, uint offset, uint pin, float freq) {
  pio_gpio_init(pio, pin);
  pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, true);
  pio_sm_config c = pio_get_default_sm_config();
  sm_config_set_wrap(&c, offset + ws2812_wrap_target, offset + ws2812_wrap);
  sm_config_set_sideset(&c, 1, false, false);
  sm_config_set_sideset_pins(&c, pin);
  sm_config_set_out_shift(&c, false, true, 24);
  sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
  int cycles_per_bit = ws2812_T1 + ws2812_T2 + ws2812_T3;
  float div = (float)clock_get_hz(clk_sys) / (freq * cycles_per_bit);
  sm_config_set_clkdiv(&c, div);
  pio_sm_init(pio, sm, offset, &c);
  pio_sm_set_enabled(pio, sm, true);
}

void initRgbLed() {
  wsPio = pio1;
  int sm = pio_claim_unused_sm(wsPio, false);
  if (sm < 0 || !pio_can_add_program(wsPio, &ws2812_program)) {
    wsPio = pio0;
    sm = pio_claim_unused_sm(wsPio, false);
  }
  if (sm >= 0 && pio_can_add_program(wsPio, &ws2812_program)) {
    wsSm = (uint)sm;
    wsOffset = pio_add_program(wsPio, &ws2812_program);
    ws2812_program_init(wsPio, wsSm, wsOffset, WS2812_PIN, 800000.0f);
    wsReady = true;
    pio_sm_put_blocking(wsPio, wsSm, 0);
  }
}

void updateRgbLed() {
  if (!wsReady) {
    return;
  }
  uint32_t nowMs = millis();
  if ((uint32_t)(nowMs - lastRgbMs) < 10) {
    return;
  }
  lastRgbMs = nowMs;

  uint8_t br = rgbBrightness;
  bool clkActive = seqIsClockActive();

  uint32_t grb = 0;
  if (br > 0) {
    uint32_t pulse = 0;
    if (clkActive) {
      uint32_t beatPhase = seqTickCount % SEQ_PPQN;
      if (beatPhase < 64) {
        pulse = 255u - (beatPhase * 255u) / 64u;
      }
    } else {
      pulse = 110;
    }

    if (pulse > 0) {
      uint8_t baseR = 0;
      uint8_t baseG = 0;
      uint8_t baseB = 0;

      if (songModeActive) {
        if (songRecMode) {
          baseR = 255;
          baseG = 0;
          baseB = 0;
        } else {
          baseR = 180;
          baseG = 0;
          baseB = 255;
        }
      } else {
        uint8_t mode = 0;
        if (currentScreen == SCREEN_STEPSEQ) {
          mode = seqRecMode[activeSeq];
        } else {
          for (uint8_t s = 0; s < SEQ_COUNT; s++) {
            if (seqRecMode[s] == 1) {
              mode = 1;
              break;
            }
            if (seqRecMode[s] == 2) {
              mode = 2;
            }
          }
        }
        if (mode == 1) {
          baseR = 255;
          baseG = 0;
        } else if (mode == 2) {
          baseR = 255;
          baseG = 150;
        } else {
          baseR = 0;
          baseG = 255;
        }
      }

      uint32_t scale = pulse * (uint32_t)br;
      uint8_t r = (uint8_t)((baseR * scale) / (255u * 127u));
      uint8_t g = (uint8_t)((baseG * scale) / (255u * 127u));
      uint8_t b = (uint8_t)((baseB * scale) / (255u * 127u));
      grb = ((uint32_t)g << 16) | ((uint32_t)r << 8) | (uint32_t)b;
    }
  }

  if (grb != lastGrbSent) {
    lastGrbSent = grb;
    pio_sm_put(wsPio, wsSm, grb << 8u);
  }
}