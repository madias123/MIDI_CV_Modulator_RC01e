#pragma once

// ==================== STEP SEQUENCER: SETTINGS & RENDERING ====================

#define SEQSET_TRANSP 6
#define SEQSET_SHIFT  7
#define SEQSET_INIT   8
#define SEQSET_COPY   9

#define PIANO_FRAME_X 4
#define PIANO_FRAME_Y 72
#define PIANO_FRAME_W 312
#define PIANO_FRAME_H 111
#define PIANO_KEY_X   5
#define PIANO_KEY_W   42
#define PIANO_GRID_X  48
#define PIANO_COL_W   33
#define DRUM_KEY_W    50
#define DRUM_GRID_X   56
#define DRUM_COL_W    16
#define PIANO_ROWS_Y  73
#define PIANO_ROW_H   9

static int seqShiftTotal = 0;
static char seqSetModeLbl[18];
static const char DRUM_NAME_SPEC[3] = { ' ', '-', '_' };
static SeqPattern fixedDrumTmp;

inline void drawTextBold1(int x, int y, uint16_t fg, const char* txt) {
  tft.setTextFont(1);
  tft.setTextColor(fg);
  tft.setCursor(x, y);
  tft.print(txt);
  tft.setCursor(x + 1, y);
  tft.print(txt);
}

inline void saveDrumMapsAsync() {
  if (fsCmd == FS_NONE) {
    fsArgBank = 0;
    fsArgPatch = 0;
    fsDone = false;
    __dmb();
    fsCmd = FS_SAVE_DRUMMAPS;
  }
}

void loadFixedDrumPreset(uint8_t s, uint8_t presetIdx) {
  if (s >= SEQ_COUNT || presetIdx >= FIXED_DRUM_PRESET_COUNT) {
    return;
  }
  const FixedDrumPreset& fp = FIXED_DRUM_PRESETS[presetIdx];
  uint8_t p = activePat[s];
  seqClearRecState(s);

  fixedDrumTmp = seqPat[s][p];
  uint8_t defAttr = polyPackAttr(1, 0, 1);
  for (int i = 0; i < SEQ_MAX_STEPS; i++) {
    for (int v = 0; v < SEQ_POLY_VOICES; v++) {
      fixedDrumTmp.polyNote[i][v] = 60;
      fixedDrumTmp.polyVel[i][v] = 0;
      fixedDrumTmp.polyAttr[i][v] = defAttr;
    }
  }

  fixedDrumTmp.stepsIdx = (fp.stepsIdx <= 3) ? fp.stepsIdx : 2;
  fixedDrumTmp.base = (fp.base <= 5) ? fp.base : 4;
  fixedDrumTmp.baseMod = (fp.baseMod <= 2) ? fp.baseMod : 0;
  fixedDrumTmp.dir = 0;
  fixedDrumTmp.ratLenIdx = 3;

  uint8_t nSteps = seqStepsOf(fixedDrumTmp);
  if (nSteps > 32) {
    nSteps = 32;
  }
  uint8_t tc = (fp.trackCount <= 6) ? fp.trackCount : 6;

  for (uint8_t st = 0; st < nSteps; st++) {
    uint8_t v = 0;
    for (uint8_t t = 0; t < tc && v < SEQ_POLY_VOICES; t++) {
      if ((fp.trk[t].steps >> st) & 1UL) {
        uint16_t vel = fp.trk[t].vel;
        if ((fp.trk[t].accent >> st) & 1UL) {
          vel += 25;
        }
        if (vel > 127) {
          vel = 127;
        }
        if (vel < 1) {
          vel = 1;
        }
        uint8_t rn = ((fp.trk[t].rat2 >> st) & 1UL) ? 2 : 1;
        fixedDrumTmp.polyNote[st][v] = fp.trk[t].note;
        fixedDrumTmp.polyVel[st][v] = (uint8_t)vel;
        fixedDrumTmp.polyAttr[st][v] = polyPackAttr(1, 0, rn);
        v++;
      }
    }
  }

  seqPat[s][p] = fixedDrumTmp;
  __dmb();
  seqResync(s);

  uint8_t totalSteps = seqStepsOf(seqPat[s][p]);
  if (seqSel[s] >= totalSteps) {
    seqSel[s] = totalSteps - 1;
  }
}

// ==================== SETTINGS & ROUTING MENUES ====================

inline bool seqHasTransPat(uint8_t s) {
  uint8_t m = seqRoute[s].mode;
  return (m == SEQ_MODE_MONO || m == SEQ_MODE_POLY);
}

inline uint8_t seqSetCountFor(uint8_t s) {
  return seqHasTransPat(s) ? SEQ_SET_MENU_COUNT : (SEQ_SET_MENU_COUNT - 1);
}

void seqBindSetMenu(uint8_t s) {
  uint8_t p = activePat[s];
  snprintf(seqSetModeLbl, sizeof(seqSetModeLbl), "SEQ %02u Mode", (unsigned)(s + 1));

  setMenuItem(seqSetMenu[0], seqSetModeLbl, &seqRoute[s].mode, 0, 3, NAMES_SEQMODE);
  setMenuItem(seqSetMenu[1], "Base Timing", &seqPat[s][p].base, 0, 5, SEQ_BASE_TXT);
  setMenuItem(seqSetMenu[2], "Base Mod", &seqPat[s][p].baseMod, 0, 2, NAMES_BASE_MOD);
  setMenuItem(seqSetMenu[3], "Ratchet Div", &seqPat[s][p].ratLenIdx, 0, 4, NAMES_RATCHET);
  setMenuItem(seqSetMenu[4], "Restart Trigger", &seqRestartTrig[s], 0, 1, NAMES_RESTART_TRIG);
  setMenuItem(seqSetMenu[5], "Trans Playback", &seqOneShot[s], 0, 1, NAMES_TRANS_PLAY);
  if (seqHasTransPat(s)) {
    setMenuItem(seqSetMenu[SEQSET_TRANSP], "Transpose Pattern", nullptr, 0, 0, nullptr);
    setMenuItem(seqSetMenu[SEQSET_SHIFT], "Shift Pattern", nullptr, 0, 0, nullptr);
    setMenuItem(seqSetMenu[SEQSET_INIT], "Init Pattern", nullptr, 0, 0, nullptr);
    setMenuItem(seqSetMenu[SEQSET_COPY], "Copy Current Pattern", nullptr, 0, 0, nullptr);
  } else {
    setMenuItem(seqSetMenu[SEQSET_TRANSP], "Shift Pattern", nullptr, 0, 0, nullptr);
    setMenuItem(seqSetMenu[SEQSET_SHIFT], "Init Pattern", nullptr, 0, 0, nullptr);
    setMenuItem(seqSetMenu[SEQSET_INIT], "Copy Current Pattern", nullptr, 0, 0, nullptr);
  }
}

void initSeqSetScreen() {
  uint8_t s = activeSeq;
  seqCopyMode = false;
  seqShiftMode = false;
  seqInitConfirm = false;
  seqTranspMode = false;
  seqBindSetMenu(s);

  char title[32];
  snprintf(title, sizeof(title), "SEQ %02u - Settings", (unsigned)(s + 1));
  menuInitKind(seqSetMenu, seqSetCountFor(s), seqSetMS, title, DK_SEQ_SET);
}

void seqSetRedrawKeepSel() {
  uint8_t s = activeSeq;
  uint8_t sel = seqSetMS.sel;
  uint8_t top = seqSetMS.top;
  drawnKind = DK_NONE;
  initSeqSetScreen();
  uint8_t cnt = seqSetCountFor(s);
  seqSetMS.sel = (sel < cnt) ? sel : (cnt - 1);
  seqSetMS.top = top;
  menuSetNavEncoder(cnt, seqSetMS);
  menuDrawAll(seqSetMenu, cnt, seqSetMS);
}

void initSeqRouteScreen() {
  uint8_t s = activeSeq;
  bindSeqRouteMenu(s);

  char title[32];
  snprintf(title, sizeof(title), "SEQ %02u - Routing", (unsigned)(s + 1));
  menuInitKind(seqRouteMenu, SEQ_ROUTE_COUNT, seqRouteMS, title, DK_SEQ_ROUTE);
}
// ---- Copy Pattern (auch auf einen anderen Sequencer) ----

void drawSeqCopyWindow() {
  uint8_t s = activeSeq;
  const int wx = 20;
  const int wy = 44;
  const int ww = 280;
  const int wh = 148;
  const int BLEN = 48;
  char b[BLEN];
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 10);
  tft.print("Copy Current Pattern");

  snprintf(b, sizeof(b), "SEQ %02u Pat %02u -> SEQ %02u Pat %02u",
           (unsigned)(s + 1), (unsigned)(activePat[s] + 1),
           (unsigned)(seqCopyTargetSeq + 1), (unsigned)(seqCopyTarget + 1));
  tft.setTextColor(thMap(TFT_GREEN), bg);
  tft.setCursor(wx + 12, wy + 38);
  tft.print(b);

  tft.setTextColor(thMap(TFT_CYAN), bg);
  tft.setCursor(wx + 12, wy + 64);
  snprintf(b, sizeof(b), "Enc 03: Target Seq (01-%02u)", (unsigned)SEQ_COUNT);
  tft.print(b);
  tft.setCursor(wx + 12, wy + 84);
  tft.print("Enc 04: Target Pattern (01-08)");

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 116);
  tft.print("Btn 12: COPY    Other: Exit");
}

void startSeqCopyMode() {
  const int NBTN = 16;
  const int E3 = 3;
  const int E4 = 4;
  for (int i = 0; i < NBTN; i++) {
    trigger_flag[i] = 0;
  }
  seqCopyMode = true;
  confirmWaitUntil = millis() + 500;
  seqCopyTargetSeq = activeSeq;
  seqCopyTarget = (activePat[activeSeq] + 1) % SEQ_PATTERNS;

  encLock();
  enc_minValue[E3] = 0;
  enc_maxValue[E3] = SEQ_COUNT - 1;
  enc_currentValue[E3] = seqCopyTargetSeq;
  enc_lastValue[E3] = seqCopyTargetSeq;
  enc_stepOnly[E3] = true;
  encValueChangeFlag[E3] = false;

  enc_minValue[E4] = 0;
  enc_maxValue[E4] = SEQ_PATTERNS - 1;
  enc_currentValue[E4] = seqCopyTarget;
  enc_lastValue[E4] = seqCopyTarget;
  enc_stepOnly[E4] = true;
  encValueChangeFlag[E4] = false;
  encUnlock();

  drawSeqCopyWindow();
}

// ---- Shift Pattern ----

void drawSeqShiftWindow() {
  uint8_t s = activeSeq;
  const int wx = 20;
  const int wy = 50;
  const int ww = 280;
  const int wh = 136;
  const int BLEN = 48;
  char b[BLEN];
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 10);
  tft.print("Shift Pattern");

  snprintf(b, sizeof(b), "SEQ %02u Pat %02u  Steps: %02u",
           (unsigned)(s + 1),
           (unsigned)(activePat[s] + 1),
           (unsigned)seqStepsOf(seqPat[s][activePat[s]]));
  tft.setTextColor(thMap(TFT_GREEN), bg);
  tft.setCursor(wx + 12, wy + 38);
  tft.print(b);

  snprintf(b, sizeof(b), "Shift: %+d Step(s)", seqShiftTotal);
  tft.setTextColor(thMap(TFT_WHITE), bg);
  tft.setCursor(wx + 12, wy + 62);
  tft.print(b);

  tft.setTextColor(thMap(TFT_CYAN), bg);
  tft.setCursor(wx + 12, wy + 84);
  tft.print("Enc 04: links / rechts");

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 110);
  tft.print("Btn 12: DONE    Other: Exit");
}

void startSeqShiftMode() {
  const int NBTN = 16;
  const int E4 = 4;
  for (int i = 0; i < NBTN; i++) {
    trigger_flag[i] = 0;
  }
  seqShiftMode = true;
  seqShiftTotal = 0;
  seqShiftLast = 128;

  encLock();
  enc_minValue[E4] = 0;
  enc_maxValue[E4] = 255;
  enc_currentValue[E4] = seqShiftLast;
  enc_lastValue[E4] = seqShiftLast;
  enc_stepOnly[E4] = true;
  encValueChangeFlag[E4] = false;
  encUnlock();

  drawSeqShiftWindow();
}

// ---- Init Pattern ----

void drawSeqInitWindow() {
  uint8_t s = activeSeq;
  const int wx = 26;
  const int wy = 56;
  const int ww = 268;
  const int wh = 116;
  const int BLEN = 40;
  char b[BLEN];
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_RED));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_RED), bg);
  tft.setCursor(wx + 14, wy + 12);
  snprintf(b, sizeof(b), "INIT SEQ %02u Pat %02u?", (unsigned)(s + 1), (unsigned)(activePat[s] + 1));
  tft.print(b);

  tft.setTextColor(thMap(TFT_DARKGREY), bg);
  tft.setCursor(wx + 14, wy + 42);
  tft.print("Steps, Timing, Dir und Noten");
  tft.setCursor(wx + 14, wy + 60);
  tft.print("werden zurueckgesetzt");

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 14, wy + 88);
  tft.print("Btn 12: CONFIRM   Other: Exit");
}

void startSeqInitConfirm() {
  const int NBTN = 16;
  for (int i = 0; i < NBTN; i++) {
    trigger_flag[i] = 0;
  }
  seqInitConfirm = true;
  confirmWaitUntil = millis() + 500;
  drawSeqInitWindow();
}

// ---- Transpose Pattern (Mono Steps & Piano Roll) ----

void applySeqTransPat(uint8_t s, uint8_t p, int8_t delta) {
  if (delta == 0) {
    return;
  }
  SeqPattern& pat = seqPat[s][p];
  if (seqRoute[s].mode == SEQ_MODE_POLY) {
    for (uint8_t st = 0; st < SEQ_MAX_STEPS; st++) {
      for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
        if (pat.polyVel[st][v] == 0) {
          continue;
        }
        int nn = (int)pat.polyNote[st][v] + (int)delta;
        if (nn < 0) nn = 0;
        if (nn > PIANO_MAX_NOTE) nn = PIANO_MAX_NOTE;
        pat.polyNote[st][v] = (uint8_t)nn;
      }
    }
    int curN = (int)seqKeyIdxToNote(s, pianoKeyIdx[s]) + (int)delta;
    if (curN < 0) curN = 0;
    if (curN > PIANO_MAX_NOTE) curN = PIANO_MAX_NOTE;
    pianoKeyIdx[s] = seqNoteToKeyIdx(s, (uint8_t)curN);
    seqClampView(s);
  } else if (seqRoute[s].mode == SEQ_MODE_MONO) {
    uint8_t nSteps = seqStepsOf(pat);
    for (uint8_t st = 0; st < nSteps; st++) {
      int nn = (int)pat.val[st] + (int)delta;
      if (nn < 0) nn = 0;
      if (nn > 127) nn = 127;
      pat.val[st] = (uint8_t)nn;
    }
  }
}

void drawSeqTransPatWindow() {
  uint8_t s = activeSeq;
  const int wx = 18;
  const int wy = 46;
  const int ww = 284;
  const int wh = 138;
  const int BLEN = 48;
  const int NLEN = 8;
  char b[BLEN];
  char nA[NLEN];
  char nB[NLEN];
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 10);
  snprintf(b, sizeof(b), "Transpose SEQ %02u Pat %02u",
           (unsigned)(s + 1), (unsigned)(activePat[s] + 1));
  tft.print(b);

  if (seqTranspMaxNote < seqTranspMinNote) {
    tft.setTextColor(thMap(TFT_DARKGREY), bg);
    tft.setCursor(wx + 12, wy + 56);
    tft.print("Pattern has no active notes");
  } else {
    seqNoteName(nA, sizeof(nA), seqTranspMinNote);
    seqNoteName(nB, sizeof(nB), seqTranspMaxNote);
    snprintf(b, sizeof(b), "Old: %03u(%s) .. %03u(%s)",
             (unsigned)seqTranspMinNote, nA,
             (unsigned)seqTranspMaxNote, nB);
    tft.setTextColor(thMap(TFT_LIGHTGREY), bg);
    tft.setCursor(wx + 12, wy + 36);
    tft.print(b);

    snprintf(b, sizeof(b), "Shift: %+d Semitones", (int)seqTranspDelta);
    tft.setTextColor(thMap(TFT_GREEN), bg);
    tft.setCursor(wx + 12, wy + 60);
    tft.print(b);

    uint8_t newMin = (uint8_t)((int)seqTranspMinNote + (int)seqTranspDelta);
    uint8_t newMax = (uint8_t)((int)seqTranspMaxNote + (int)seqTranspDelta);
    seqNoteName(nA, sizeof(nA), newMin);
    seqNoteName(nB, sizeof(nB), newMax);
    snprintf(b, sizeof(b), "New: %03u(%s) .. %03u(%s)",
             (unsigned)newMin, nA, (unsigned)newMax, nB);
    tft.setTextColor(thMap(TFT_CYAN), bg);
    tft.setCursor(wx + 12, wy + 84);
    tft.print(b);
  }

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 110);
  tft.print("Enc 0/4: Shift  Btn 12: OK  Other: Exit");
}

void startSeqTransPatMode() {
  uint8_t s = activeSeq;
  const int NBTN = 16;
  const int E0 = 0;
  const int E4 = 4;
  for (int i = 0; i < NBTN; i++) {
    trigger_flag[i] = 0;
  }
  seqTranspMode = true;
  seqTranspDelta = 0;

  const SeqPattern& pat = seqPat[s][activePat[s]];
  bool isPoly = (seqRoute[s].mode == SEQ_MODE_POLY);
  uint8_t maxLim = isPoly ? PIANO_MAX_NOTE : 127;
  uint8_t minN = 255;
  uint8_t maxN = 0;

  if (isPoly) {
    for (uint8_t st = 0; st < SEQ_MAX_STEPS; st++) {
      for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
        if (pat.polyVel[st][v] > 0) {
          uint8_t nt = pat.polyNote[st][v];
          if (nt < minN) minN = nt;
          if (nt > maxN) maxN = nt;
        }
      }
    }
  } else {
    uint8_t nSteps = seqStepsOf(pat);
    for (uint8_t st = 0; st < nSteps; st++) {
      if (pat.mute[st] == 0) {
        uint8_t nt = pat.val[st];
        if (nt < minN) minN = nt;
        if (nt > maxN) maxN = nt;
      }
    }
  }

  seqTranspMinNote = minN;
  seqTranspMaxNote = maxN;
  if (minN <= maxN) {
    seqTranspMin = (int8_t)(-(int)minN);
    seqTranspMax = (int8_t)((int)maxLim - (int)maxN);
  } else {
    seqTranspMin = 0;
    seqTranspMax = 0;
  }
  confirmWaitUntil = millis() + 350;

  encLock();
  enc_minValue[E0] = seqTranspMin;
  enc_maxValue[E0] = seqTranspMax;
  enc_currentValue[E0] = 0;
  enc_lastValue[E0] = 0;
  enc_stepOnly[E0] = false;
  encValueChangeFlag[E0] = false;

  enc_minValue[E4] = seqTranspMin;
  enc_maxValue[E4] = seqTranspMax;
  enc_currentValue[E4] = 0;
  enc_lastValue[E4] = 0;
  enc_stepOnly[E4] = false;
  encValueChangeFlag[E4] = false;
  encUnlock();

  drawSeqTransPatWindow();
}

void handleSeqSetScreen() {
  uint8_t s = activeSeq;
  const int NBTN = 16;
  const int E0 = 0;
  const int E3 = 3;
  const int E4 = 4;

  if (seqTranspMode) {
    bool redraw = false;
    if (encValueChangeFlag[E0]) {
      encValueChangeFlag[E0] = false;
      seqTranspDelta = (int8_t)enc_currentValue[E0];
      encLock();
      enc_currentValue[E4] = seqTranspDelta;
      enc_lastValue[E4] = seqTranspDelta;
      encUnlock();
      redraw = true;
    }
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      seqTranspDelta = (int8_t)enc_currentValue[E4];
      encLock();
      enc_currentValue[E0] = seqTranspDelta;
      enc_lastValue[E0] = seqTranspDelta;
      encUnlock();
      redraw = true;
    }
    if (redraw) {
      drawSeqTransPatWindow();
    }
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        applySeqTransPat(s, activePat[s], seqTranspDelta);
        seqTranspMode = false;
        showFeedback("Transpose Pattern", "Pattern Transposed!", TFT_GREEN);
      }
      return;
    }
    for (int b = 0; b < NBTN; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < NBTN; k++) {
          trigger_flag[k] = 0;
        }
        seqTranspMode = false;
        showFeedback("Transpose Pattern", "Cancelled", TFT_RED);
        return;
      }
    }
    return;
  }

  if (seqCopyMode) {
    bool redraw = false;
    if (encValueChangeFlag[E3]) {
      encValueChangeFlag[E3] = false;
      seqCopyTargetSeq = (uint8_t)enc_currentValue[E3];
      redraw = true;
    }
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      seqCopyTarget = (uint8_t)enc_currentValue[E4];
      redraw = true;
    }
    if (redraw) {
      drawSeqCopyWindow();
    }
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        uint8_t t = seqCopyTargetSeq;
        seqPat[t][seqCopyTarget] = seqPat[s][activePat[s]];
        if (t != s || seqCopyTarget != activePat[s]) {
          uint8_t n = seqStepsOf(seqPat[t][activePat[t]]);
          if (seqSel[t] >= n) {
            seqSel[t] = n - 1;
          }
        }
        seqCopyMode = false;
        showFeedback("Copy Pattern", "Pattern Copied!", TFT_GREEN);
      }
      return;
    }
    for (int b = 0; b < NBTN; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < NBTN; k++) {
          trigger_flag[k] = 0;
        }
        seqCopyMode = false;
        showFeedback("Copy Pattern", "Cancelled", TFT_RED);
        return;
      }
    }
    return;
  }

  if (seqShiftMode) {
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      int v = enc_currentValue[E4];
      int delta = v - seqShiftLast;
      seqShiftLast = v;
      if (delta != 0) {
        seqShiftPattern(s, activePat[s], delta);
        seqShiftTotal += delta;
        drawSeqShiftWindow();
      }
    }
    bool done = false;
    for (int b = 0; b < NBTN; b++) {
      if (trigger_flag[b]) {
        done = true;
      }
    }
    if (done) {
      for (int k = 0; k < NBTN; k++) {
        trigger_flag[k] = 0;
      }
      seqShiftMode = false;
      seqSetRedrawKeepSel();
    }
    return;
  }

  if (seqInitConfirm) {
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        seqInitConfirm = false;
        seqFlush(s);
        seqClearRecState(s);
        seqClearPattern(s, activePat[s]);
        pendingPat[s] = -1;
        uint8_t n = seqStepsOf(seqPat[s][activePat[s]]);
        if (seqSel[s] >= n) {
          seqSel[s] = n - 1;
        }
        showFeedback("Init Pattern", "Pattern Initialized!", TFT_GREEN);
      }
      return;
    }
    for (int b = 0; b < NBTN; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < NBTN; k++) {
          trigger_flag[k] = 0;
        }
        seqInitConfirm = false;
        showFeedback("Init Pattern", "Cancelled", TFT_RED);
        return;
      }
    }
    return;
  }

  if (!seqSetMS.edit && trigger_flag[BTN_CONFIRM]) {
    uint8_t selItem = seqSetMS.sel;
    if (!seqHasTransPat(s) && selItem >= SEQSET_TRANSP) {
      selItem++;
    }
    if (selItem == SEQSET_TRANSP) {
      trigger_flag[BTN_CONFIRM] = 0;
      startSeqTransPatMode();
      return;
    }
    if (selItem == SEQSET_SHIFT) {
      trigger_flag[BTN_CONFIRM] = 0;
      startSeqShiftMode();
      return;
    }
    if (selItem == SEQSET_INIT) {
      trigger_flag[BTN_CONFIRM] = 0;
      startSeqInitConfirm();
      return;
    }
    if (selItem == SEQSET_COPY) {
      trigger_flag[BTN_CONFIRM] = 0;
      startSeqCopyMode();
      return;
    }
  }

  uint8_t oldMode = seqRoute[s].mode;
  uint8_t menuCnt = seqSetCountFor(s);
  if (menuHandle(seqSetMenu, menuCnt, seqSetMS)) {
    if (seqRoute[s].mode != oldMode) {
      seqFlush(s);
      seqClearRecState(s);
      if (seqRoute[s].mode == SEQ_MODE_DRUM) {
        if (seqRecMode[s] == 2) {
          seqRecMode[s] = 0;
          seqTranspose[s] = 0;
        }
        pianoKeyIdx[s] = seqNoteToKeyIdx(s, 36);
        pianoViewBottom[s] = (pianoKeyIdx[s] >= 5) ? (pianoKeyIdx[s] - 5) : 0;
      } else if (seqRoute[s].mode == SEQ_MODE_POLY) {
        pianoKeyIdx[s] = seqNoteToKeyIdx(s, 60);
        pianoViewBottom[s] = (pianoKeyIdx[s] >= 5) ? (pianoKeyIdx[s] - 5) : 0;
      }
      seqClampView(s);
    }
    pendingPat[s] = -1;
    uint8_t nSteps = seqStepsOf(seqPat[s][activePat[s]]);
    if (seqSel[s] >= nSteps) {
      seqSel[s] = nSteps - 1;
    }
    menuDrawAll(seqSetMenu, seqSetCountFor(s), seqSetMS);
  }
}
// ==================== POLY / DRUM HELFER & ENCODER ====================

int8_t polyFindNoteSlot(uint8_t s, const SeqPattern& pat, uint8_t step, uint8_t targetNote) {
  bool sc = seqUseScale(s);
  for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
    if (pat.polyVel[step][v] == 0) {
      continue;
    }
    uint8_t vn = sc ? quantizeScaleDown(pat.polyNote[step][v]) : pat.polyNote[step][v];
    if (vn == targetNote) {
      return (int8_t)v;
    }
  }
  return -1;
}

uint8_t polyStepVoiceCount(const SeqPattern& pat, uint8_t step) {
  uint8_t c = 0;
  for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
    if (pat.polyVel[step][v] > 0) {
      c++;
    }
  }
  return c;
}

uint16_t polyVelColor(uint8_t vel, bool isDrum) {
  if (vel < 1) {
    vel = 1;
  }
  uint8_t r;
  uint8_t g;
  uint8_t b;

  if (uiTheme == 0) {
    if (isDrum) {
      r = (uint8_t)(80 + ((uint16_t)vel * 175) / 127);
      g = (uint8_t)(30 + ((uint16_t)vel * 195) / 127);
      b = (vel > 95) ? (uint8_t)((vel - 95) * 3) : 0;
    } else {
      r = (vel > 85) ? (uint8_t)((vel - 85) * 3) : 0;
      g = (uint8_t)(48 + ((uint16_t)vel * 207) / 127);
      b = (uint8_t)(64 + ((uint16_t)vel * 191) / 127);
    }
  } else {
    if (isDrum) {
      r = (uint8_t)(100 + ((uint16_t)vel * 155) / 127);
      g = (uint8_t)(35 + ((uint16_t)vel * 120) / 127);
      b = 0;
    } else {
      r = 0;
      g = (uint8_t)(45 + ((uint16_t)vel * 165) / 127);
      b = (uint8_t)(90 + ((uint16_t)vel * 155) / 127);
    }
  }
  return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

uint32_t seqStepSnap() {
  uint8_t s = activeSeq;
  uint8_t p = activePat[s];
  uint8_t i = seqSel[s];
  const SeqPattern& pat = seqPat[s][p];
  uint8_t mode = seqRoute[s].mode;

  uint32_t h = mode;
  h = h * 131 + p;
  h = h * 131 + (uint8_t)(pendingPat[s] + 1);
  h = h * 131 + pat.stepsIdx;
  h = h * 131 + pat.base;
  h = h * 131 + pat.baseMod;
  h = h * 131 + pat.dir;
  h = h * 131 + pat.ratLenIdx;

  if (mode == SEQ_MODE_POLY || mode == SEQ_MODE_DRUM) {
    h = h * 131 + i;
    h = h * 131 + pianoKeyIdx[s];
    h = h * 131 + pianoViewBottom[s];
    h = h * 131 + seqDrumMap[s];
    h = h * 131 + pianoDefGate[s];
    h = h * 131 + pianoDefGateMod[s];
    h = h * 131 + pianoDefVel[s];
    h = h * 131 + pianoDefRat[s];
    h = h * 131 + scaleBase;
    h = h * 131 + scaleType;
    for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
      h = h * 131 + pat.polyNote[i][v];
      h = h * 131 + pat.polyVel[i][v];
      h = h * 131 + pat.polyAttr[i][v];
    }
  } else {
    h = h * 131 + pat.val[i];
    h = h * 131 + pat.gate[i];
    h = h * 131 + pat.gateMod[i];
    h = h * 131 + pat.vel[i];
    h = h * 131 + pat.ratN[i];
    h = h * 131 + pat.mute[i];
  }
  return h;
}

void polySyncEditEncoders(bool includeKeyEnc0) {
  uint8_t s = activeSeq;
  const SeqPattern& pat = seqPat[s][activePat[s]];
  seqClampView(s);
  uint8_t note = seqKeyIdxToNote(s, pianoKeyIdx[s]);
  int8_t slot = polyFindNoteSlot(s, pat, seqSel[s], note);
  uint8_t attr = (slot >= 0) ? pat.polyAttr[seqSel[s]][slot] : 0;
  uint8_t g = (slot >= 0) ? polyGetGate(attr) : pianoDefGate[s];
  uint8_t vel = (slot >= 0) ? pat.polyVel[seqSel[s]][slot] : pianoDefVel[s];
  uint8_t rat = (slot >= 0) ? polyGetRatN(attr) : pianoDefRat[s];
  if (rat < 1) {
    rat = 1;
  }
  bool isDrum = (seqRoute[s].mode == SEQ_MODE_DRUM);

  const int E0 = 0;
  const int E1 = 1;
  const int E2 = 2;
  const int E3 = 3;

  encLock();
  if (includeKeyEnc0) {
    uint8_t cnt = seqCountKeys(s);
    enc_minValue[E0] = 0;
    enc_maxValue[E0] = (cnt > 0) ? (cnt - 1) : 0;
    enc_currentValue[E0] = pianoKeyIdx[s];
    enc_lastValue[E0] = pianoKeyIdx[s];
    enc_stepOnly[E0] = false;
    encValueChangeFlag[E0] = false;
  }
  if (isDrum) {
    enc_minValue[E1] = 0;
    enc_maxValue[E1] = 0;
    enc_currentValue[E1] = 0;
    enc_lastValue[E1] = 0;
    enc_stepOnly[E1] = true;
    encValueChangeFlag[E1] = false;
  } else {
    enc_minValue[E1] = 0;
    enc_maxValue[E1] = 5;
    enc_currentValue[E1] = g;
    enc_lastValue[E1] = g;
    enc_stepOnly[E1] = true;
    encValueChangeFlag[E1] = false;
  }
  enc_minValue[E2] = 1;
  enc_maxValue[E2] = 127;
  enc_currentValue[E2] = vel;
  enc_lastValue[E2] = vel;
  enc_stepOnly[E2] = false;
  encValueChangeFlag[E2] = false;

  enc_minValue[E3] = 1;
  enc_maxValue[E3] = 8;
  enc_currentValue[E3] = rat;
  enc_lastValue[E3] = rat;
  enc_stepOnly[E3] = true;
  encValueChangeFlag[E3] = false;
  encUnlock();
}

void seqLoadEncoders() {
  uint8_t s = activeSeq;
  uint8_t p = activePat[s];
  const SeqPattern& pat = seqPat[s][p];
  uint8_t nSteps = seqStepsOf(pat);
  if (seqSel[s] >= nSteps) {
    seqSel[s] = nSteps - 1;
  }
  uint8_t sel = seqSel[s];
  uint8_t mode = seqRoute[s].mode;

  const int E0 = 0;
  const int E1 = 1;
  const int E2 = 2;
  const int E3 = 3;
  const int E4 = 4;

  if (mode == SEQ_MODE_POLY || mode == SEQ_MODE_DRUM) {
    polySyncEditEncoders(true);
    encLock();
    enc_minValue[E4] = 0;
    enc_maxValue[E4] = nSteps - 1;
    enc_currentValue[E4] = sel;
    enc_lastValue[E4] = sel;
    enc_stepOnly[E4] = true;
    encValueChangeFlag[E4] = false;
    encUnlock();
  } else {
    bool key = (mode != SEQ_MODE_CC);
    encLock();
    if (key && scaleType != 0 && scaleType != 5) {
      enc_minValue[E0] = 0;
      enc_maxValue[E0] = countScaleNotes() - 1;
      enc_currentValue[E0] = noteToScaleIdx(pat.val[sel]);
      enc_stepOnly[E0] = false;
    } else {
      enc_minValue[E0] = 0;
      enc_maxValue[E0] = 127;
      enc_currentValue[E0] = pat.val[sel];
      enc_stepOnly[E0] = false;
    }

    enc_minValue[E1] = 0;
    enc_maxValue[E1] = 5;
    enc_currentValue[E1] = pat.gate[sel];
    enc_stepOnly[E1] = true;

    enc_minValue[E2] = 1;
    enc_maxValue[E2] = 127;
    enc_currentValue[E2] = pat.vel[sel];
    enc_stepOnly[E2] = false;

    enc_minValue[E3] = 1;
    enc_maxValue[E3] = 8;
    enc_currentValue[E3] = pat.ratN[sel];
    enc_stepOnly[E3] = true;

    enc_minValue[E4] = 0;
    enc_maxValue[E4] = nSteps - 1;
    enc_currentValue[E4] = sel;
    enc_stepOnly[E4] = true;

    for (int i = 0; i < ENCODER_Count; i++) {
      enc_lastValue[i] = enc_currentValue[i];
      encValueChangeFlag[i] = false;
    }
    encUnlock();
  }

  seqSnap = seqStepSnap();
}
// ==================== MONO STEPS BALKEN ====================

void drawSeqBar(uint8_t slot, uint8_t stepIdx) {
  uint8_t s = activeSeq;
  const SeqPattern& pat = seqPat[s][activePat[s]];
  bool key = (seqRoute[s].mode != SEQ_MODE_CC);
  int x = 10 + slot * 19;
  tft.fillRect(x - 2, SEQ_BAR_Y - 2, 18, SEQ_BAR_H + 4, thBg());
  if (stepIdx >= seqStepsOf(pat)) {
    return;
  }
  uint8_t dispVal = key ? quantizeScaleDown(pat.val[stepIdx]) : pat.val[stepIdx];

  int h = (dispVal * SEQ_BAR_H) / 127;
  if (h < 2) {
    h = 2;
  }
  int yTop = SEQ_BAR_Y + SEQ_BAR_H - h;
  uint16_t col = thMap(pat.mute[stepIdx] ? TFT_DARKGREY : (key ? TFT_CYAN : TFT_ORANGE));
  tft.fillRect(x, yTop, 14, h, col);

  uint8_t rn = pat.ratN[stepIdx];
  if (rn > 1 && h >= 4) {
    int prevY = -1;
    uint16_t rcol = thRatLine();
    for (uint8_t k = 1; k < rn; k++) {
      int yLine = yTop + (k * h) / rn;
      if (yLine > yTop && yLine < SEQ_BAR_Y + SEQ_BAR_H && yLine != prevY) {
        tft.drawFastHLine(x, yLine, 14, rcol);
        prevY = yLine;
      }
    }
  }

  if (stepIdx == seqSel[s]) {
    tft.drawRect(x - 2, SEQ_BAR_Y - 2, 18, SEQ_BAR_H + 4, thMap(TFT_WHITE));
  }
}

void updateSeqBars() {
  uint8_t s = activeSeq;
  const SeqPattern& pat = seqPat[s][activePat[s]];
  bool key = (seqRoute[s].mode != SEQ_MODE_CC);
  uint8_t page = seqSel[s] / SEQ_PAGE_STEPS;
  uint8_t pageStart = page * SEQ_PAGE_STEPS;
  uint8_t totalSteps = seqStepsOf(pat);

  for (uint8_t i = 0; i < SEQ_PAGE_STEPS; i++) {
    uint8_t stepIdx = pageStart + i;
    uint8_t dispVal = key ? quantizeScaleDown(pat.val[stepIdx]) : pat.val[stepIdx];
    uint32_t k = (uint32_t)dispVal
               | ((uint32_t)(stepIdx >= totalSteps) << 22)
               | ((uint32_t)pat.mute[stepIdx] << 8)
               | ((uint32_t)(stepIdx == seqSel[s]) << 9)
               | ((uint32_t)key << 10)
               | ((uint32_t)pat.ratN[stepIdx] << 11)
               | ((uint32_t)stepIdx << 15);
    if (k != seqBarKey[i]) {
      seqBarKey[i] = k;
      drawSeqBar(i, stepIdx);
    }
  }
}

// ==================== PIANO ROLL (8 STEPS) & DRUM PATTERN (16 STEPS) ====================

uint32_t polyCalcRowKey(uint8_t s, uint8_t row) {
  uint8_t p = activePat[s];
  const SeqPattern& pat = seqPat[s][p];
  uint8_t nSteps = seqStepsOf(pat);
  bool isDrum = (seqRoute[s].mode == SEQ_MODE_DRUM);
  uint8_t pageSteps = isDrum ? DRUM_PAGE_STEPS : PIANO_PAGE_STEPS;
  uint8_t kIdx = pianoViewBottom[s] + (PIANO_VIS_ROWS - 1 - row);
  uint8_t rowNote = seqKeyIdxToNote(s, kIdx);
  uint8_t page = seqSel[s] / pageSteps;
  bool sc = seqUseScale(s);
  bool isSelRow = (kIdx == pianoKeyIdx[s]);

  uint32_t h = 2166136261UL;
  auto mix = [&](uint32_t v) {
    h ^= v;
    h *= 16777619UL;
  };

  mix(s);
  mix(p);
  mix(isDrum ? 1 : 0);
  mix(page);
  mix(kIdx);
  mix(rowNote);
  mix(isSelRow ? 1 : 0);
  mix(seqSel[s]);
  mix(pat.stepsIdx);
  mix(pat.base);
  mix(pat.baseMod);
  mix(scaleBase);
  mix(scaleType);
  mix(uiTheme);

  if (isDrum) {
    mix(seqDrumMap[s]);
    const int LLEN = 8;
    char lbl[LLEN];
    getDrumNoteLabel(seqDrumMap[s], rowNote, lbl, sizeof(lbl), true);
    for (int c = 0; lbl[c]; c++) {
      mix((uint8_t)lbl[c]);
    }
  }

  for (uint8_t st = 0; st < nSteps; st++) {
    for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
      uint8_t vel = pat.polyVel[st][v];
      if (vel == 0) {
        continue;
      }
      uint8_t vn = sc ? quantizeScaleDown(pat.polyNote[st][v]) : pat.polyNote[st][v];
      if (vn == rowNote) {
        mix(st);
        mix(vel);
        mix(pat.polyAttr[st][v]);
      }
    }
  }
  return h;
}

void drawPolyRow(uint8_t row) {
  uint8_t s = activeSeq;
  const SeqPattern& pat = seqPat[s][activePat[s]];
  uint8_t nSteps = seqStepsOf(pat);
  bool isDrum = (seqRoute[s].mode == SEQ_MODE_DRUM);
  uint8_t pageSteps = isDrum ? DRUM_PAGE_STEPS : PIANO_PAGE_STEPS;
  int keyW = isDrum ? DRUM_KEY_W : PIANO_KEY_W;
  int gridX = isDrum ? DRUM_GRID_X : PIANO_GRID_X;
  int colW = isDrum ? DRUM_COL_W : PIANO_COL_W;

  uint8_t page = seqSel[s] / pageSteps;
  uint8_t pageStart = page * pageSteps;
  uint8_t kIdx = pianoViewBottom[s] + (PIANO_VIS_ROWS - 1 - row);
  uint8_t rowNote = seqKeyIdxToNote(s, kIdx);
  int ry = PIANO_ROWS_Y + row * PIANO_ROW_H;
  bool isSelRow = (kIdx == pianoKeyIdx[s]);
  bool sc = seqUseScale(s);

  uint8_t nm = rowNote % 12;
  bool isBlack = (nm == 1 || nm == 3 || nm == 6 || nm == 8 || nm == 10);
  uint16_t keyBg;
  uint16_t keyFg;

  if (isSelRow) {
    keyBg = thMap(TFT_YELLOW);
    keyFg = (uiTheme == 0) ? TFT_BLACK : TFT_WHITE;
  } else if (isDrum) {
    if (uiTheme == 0) {
      keyBg = (row & 1) ? 0x18E3 : 0x2945;
      keyFg = TFT_WHITE;
    } else {
      keyBg = (row & 1) ? 0xE71C : TFT_WHITE;
      keyFg = TFT_BLACK;
    }
  } else if (uiTheme == 0) {
    keyBg = isBlack ? 0x1082 : 0x39E7;
    keyFg = isBlack ? TFT_LIGHTGREY : TFT_WHITE;
  } else {
    keyBg = isBlack ? 0x528A : TFT_WHITE;
    keyFg = isBlack ? TFT_WHITE : TFT_BLACK;
  }

  tft.fillRect(PIANO_KEY_X, ry, keyW, PIANO_ROW_H, keyBg);
  const int NBLEN = 8;
  char nb[NBLEN];
  if (isDrum) {
    getDrumNoteLabel(seqDrumMap[s], rowNote, nb, sizeof(nb), true);
  } else {
    seqNoteName(nb, sizeof(nb), rowNote);
  }
  drawTextBold1(PIANO_KEY_X + 2, ry + 1, keyFg, nb);
  tft.drawFastHLine(PIANO_KEY_X, ry + PIANO_ROW_H - 1, keyW, thMap(TFT_DARKGREY));

  uint16_t bgNormal = thBg();
  uint16_t bgSelCol = (uiTheme == 0) ? 0x0843 : 0xDEFB;
  uint16_t bgUnavail = thSegUnavail();
  uint16_t gridLine = (uiTheme == 0) ? 0x2104 : 0xCE59;
  uint16_t beatLine = (uiTheme == 0) ? 0x4208 : 0x9CD3;
  uint16_t barLine = (uiTheme == 0) ? 0x632C : 0x6B4D;
  uint8_t beatDiv = (pat.baseMod == 1) ? 3 : 4;
  uint8_t barDiv = (pat.baseMod == 1) ? 12 : 16;

  uint8_t visCols = 0;
  for (uint8_t col = 0; col < pageSteps; col++) {
    uint8_t stepIdx = pageStart + col;
    int cx = gridX + col * colW;
    bool avail = (stepIdx < nSteps);
    if (avail) {
      visCols++;
    }
    uint16_t cellBg = !avail ? bgUnavail : ((stepIdx == seqSel[s]) ? bgSelCol : bgNormal);
    tft.fillRect(cx, ry, colW, PIANO_ROW_H, cellBg);
    tft.drawFastHLine(cx, ry + PIANO_ROW_H - 1, colW, gridLine);
    if (avail) {
      uint16_t vl = gridLine;
      if (stepIdx % barDiv == 0) {
        vl = barLine;
      } else if (stepIdx % beatDiv == 0) {
        vl = beatLine;
      }
      tft.drawFastVLine(cx, ry, PIANO_ROW_H, vl);
    }
  }

  bool curHasNote = false;
  if (visCols > 0) {
    uint32_t stepTicks = modTicks(BASE_TICKS[pat.base], pat.baseMod);
    if (stepTicks < 1) {
      stepTicks = 1;
    }
    int gridRight = gridX + visCols * colW;

    for (uint8_t st = 0; st < nSteps; st++) {
      for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
        uint8_t vel = pat.polyVel[st][v];
        if (vel == 0) {
          continue;
        }
        uint8_t vn = sc ? quantizeScaleDown(pat.polyNote[st][v]) : pat.polyNote[st][v];
        if (vn != rowNote) {
          continue;
        }
        if (st == seqSel[s] && isSelRow) {
          curHasNote = true;
        }

        uint8_t attr = pat.polyAttr[st][v];
        uint16_t noteCol = polyVelColor(vel, isDrum);
        uint8_t rn = polyGetRatN(attr);

        if (isDrum) {
          if (st >= pageStart && st < pageStart + visCols) {
            int cx = gridX + (st - pageStart) * colW + colW / 2;
            int cy = ry + PIANO_ROW_H / 2;
            tft.fillCircle(cx, cy, 3, noteCol);
            if (rn > 1) {
              uint16_t dotCol = thMap(TFT_WHITE);
              tft.fillCircle(cx - 5, cy, 1, dotCol);
              tft.fillCircle(cx + 5, cy, 1, dotCol);
            }
          }
        } else {
          const int G1 = 1;
          uint32_t gTicks = modTicks(GATE_TICKS[polyGetGate(attr)], polyGetGateMod(attr));
          if (gTicks < 1) {
            gTicks = 1;
          }

          int startPx = gridX + ((int)st - (int)pageStart) * colW;
          int widthPx = (int)((gTicks * (uint32_t)colW) / stepTicks);
          if (widthPx < 6) {
            widthPx = 6;
          }
          int endPx = startPx + widthPx;
          if (endPx <= gridX || startPx >= gridRight) {
            continue;
          }

          int drawX = (startPx < gridX) ? gridX : startPx;
          int drawEnd = (endPx > gridRight) ? gridRight : endPx;
          int drawW = drawEnd - drawX;
          if (endPx <= gridRight && drawW > 4) {
            drawW--;
          }

          if (drawW >= 2) {
            tft.fillRect(drawX, ry + 1, drawW, PIANO_ROW_H - 2, noteCol);
            if (startPx >= gridX) {
              tft.drawFastVLine(drawX, ry + 1, PIANO_ROW_H - 2, thMap(TFT_WHITE));
            }
            if (rn > 1 && widthPx >= 6) {
              int prevX = -1;
              uint16_t rcol = thRatLine();
              for (uint8_t k = 1; k < rn; k++) {
                int xLine = startPx + (k * widthPx) / rn;
                if (xLine > drawX && xLine < drawEnd && xLine != prevX) {
                  tft.drawFastVLine(xLine, ry + 1, PIANO_ROW_H - 2, rcol);
                  prevX = xLine;
                }
              }
            }
          }
        }
      }
    }
  }

  if (isSelRow && seqSel[s] >= pageStart && seqSel[s] < pageStart + pageSteps) {
    int curX = gridX + (seqSel[s] - pageStart) * colW;
    uint16_t curCol = thMap(curHasNote ? TFT_RED : TFT_YELLOW);
    tft.drawRect(curX, ry, colW, PIANO_ROW_H, curCol);
  }
}

void updatePolyGrid() {
  uint8_t s = activeSeq;
  seqClampView(s);
  for (uint8_t row = 0; row < PIANO_VIS_ROWS; row++) {
    uint32_t k = polyCalcRowKey(s, row);
    if (k != pianoRowKey[row]) {
      pianoRowKey[row] = k;
      drawPolyRow(row);
    }
  }
}
// ==================== GEMEINSAME SEQUENCER-ANZEIGE ====================

void updateSeqPageBox() {
  uint8_t s = activeSeq;
  uint8_t m = seqRoute[s].mode;
  uint8_t pageSteps = (m == SEQ_MODE_POLY) ? PIANO_PAGE_STEPS : SEQ_PAGE_STEPS;
  const SeqPattern& pgPat = seqPat[s][activePat[s]];
  uint8_t stepsIdx = pgPat.stepsIdx;
  uint8_t totalSteps = seqStepsOf(pgPat);
  uint8_t editPage = seqSel[s] / pageSteps;
  int8_t cur = seqCur[s];
  int8_t playPage = -1;

  if (cur >= 0 && seqRunning && playbackActive()) {
    if (cur < (int8_t)totalSteps) {
      playPage = cur / pageSteps;
    }
  }
  uint8_t blink = (playPage >= 0) ? (((millis() / 250) & 1) ? 1 : 0) : 0;

  uint16_t key = (uint16_t)editPage
               | ((uint16_t)stepsIdx << 4)
               | ((uint16_t)(playPage + 1) << 7)
               | ((uint16_t)blink << 12)
               | ((uint16_t)(pgPat.baseMod == 1 ? 1 : 0) << 13)
               | ((uint16_t)(m == SEQ_MODE_POLY ? 1 : 0) << 14);
  if (key == seqPageBoxShown) {
    return;
  }
  seqPageBoxShown = key;

  const int bx = 250;
  const int by = 24;
  const int segW = 16;
  const int segH = 14;
  uint8_t activePages = (totalSteps + pageSteps - 1) / pageSteps;
  uint16_t bg = thBg();

  for (uint8_t p = 0; p < 8; p++) {
    int col = p % 4;
    int row = p / 4;
    int sx = bx + col * segW;
    int sy = by + row * segH;
    uint16_t fill = (p < activePages) ? bg : thSegUnavail();
    uint16_t border = (p < activePages) ? thMap(TFT_WHITE) : thMap(TFT_DARKGREY);
    tft.fillRect(sx, sy, segW, segH, fill);
    tft.drawRect(sx, sy, segW, segH, border);
    if ((int8_t)p == playPage && blink) {
      tft.drawRect(sx + 2, sy + 2, segW - 4, segH - 4, thMap(TFT_GREEN));
    }
    if (p == editPage) {
      tft.fillCircle(sx + segW / 2, sy + segH / 2, 3, thMap(TFT_RED));
    }
  }
}

void drawSeqLight(uint8_t i, bool on) {
  uint8_t m = seqRoute[activeSeq].mode;
  uint16_t c = on ? thLedOn() : thLedOff();
  if (m == SEQ_MODE_DRUM) {
    int cx = DRUM_GRID_X + i * DRUM_COL_W + DRUM_COL_W / 2;
    tft.fillCircle(cx, 177, 3, c);
  } else if (m == SEQ_MODE_POLY) {
    int cx = PIANO_GRID_X + i * PIANO_COL_W + PIANO_COL_W / 2;
    tft.fillCircle(cx, 177, 4, c);
  } else {
    int cx = 10 + i * 19 + 7;
    tft.fillCircle(cx, 159, 4, c);
  }
}

void updateSeqLights() {
  uint8_t m = seqRoute[activeSeq].mode;
  uint8_t pageSteps = (m == SEQ_MODE_DRUM) ? DRUM_PAGE_STEPS : ((m == SEQ_MODE_POLY) ? PIANO_PAGE_STEPS : SEQ_PAGE_STEPS);
  int8_t cur = seqCur[activeSeq];
  uint8_t page = seqSel[activeSeq] / pageSteps;
  int8_t localCur = -1;

  if (cur >= (int8_t)(page * pageSteps) && cur < (int8_t)((page + 1) * pageSteps)) {
    localCur = cur - (int8_t)(page * pageSteps);
  }
  int16_t state = (int16_t)((uint8_t)localCur) | ((int16_t)page << 8);
  if (localCur < 0) {
    state = -1 | ((int16_t)page << 8);
  }
  if (state == seqLightShown) {
    return;
  }

  if (seqLightShown == -2 || (seqLightShown >> 8) != page) {
    for (uint8_t i = 0; i < pageSteps; i++) {
      drawSeqLight(i, (int8_t)i == localCur);
    }
  } else {
    int8_t oldLocal = (int8_t)(seqLightShown & 0xFF);
    if (oldLocal >= 0 && oldLocal < (int8_t)pageSteps) {
      drawSeqLight((uint8_t)oldLocal, false);
    }
    if (localCur >= 0) {
      drawSeqLight((uint8_t)localCur, true);
    }
  }
  seqLightShown = state;
}

void drawSeqDelWindow() {
  uint8_t s = activeSeq;
  const int wx = 26;
  const int wy = 62;
  const int ww = 268;
  const int wh = 104;
  const int BLEN = 40;
  char b[BLEN];
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_RED));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_RED), bg);
  tft.setCursor(wx + 14, wy + 14);
  snprintf(b, sizeof(b), "DELETE NOTES SEQ %02u Pat %02u?", (unsigned)(s + 1), (unsigned)(activePat[s] + 1));
  tft.print(b);

  tft.setTextColor(thMap(TFT_DARKGREY), bg);
  tft.setCursor(wx + 14, wy + 40);
  uint8_t m = seqRoute[s].mode;
  if (m == SEQ_MODE_POLY) {
    tft.print("All Poly Notes in Pattern");
  } else if (m == SEQ_MODE_DRUM) {
    tft.print("All Drum Hits in Pattern");
  } else {
    tft.print("Pitch, Gate, Len, Vel=100, Ratchet");
  }

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 14, wy + 70);
  tft.print("Btn 12: CONFIRM   Other: Exit");
}

void updateSeqInfo() {
  uint8_t s = activeSeq;
  uint8_t p = activePat[s];
  int8_t pend = pendingPat[s];
  const SeqPattern& pat = seqPat[s][p];
  uint8_t sel = seqSel[s];
  uint8_t nSteps = seqStepsOf(pat);
  uint8_t mode = seqRoute[s].mode;
  bool isPoly = (mode == SEQ_MODE_POLY);
  bool isDrum = (mode == SEQ_MODE_DRUM);
  bool key = (mode != SEQ_MODE_CC);
  const int BLEN = 64;
  const int NBLEN = 10;
  const int OBLEN = 28;
  char b[BLEN];
  char nb[NBLEN];
  char ob[OBLEN];

  drawHeaderPatch(false);

  snprintf(b, sizeof(b), "SEQ %02u", (unsigned)(s + 1));
  drawField(F_TITLE, 5, 24, 86, 25, 4, TFT_YELLOW, b);
  drawField(F_MODE, 5, 51, 86, 16, 2, TFT_GREEN, SHORT_SEQMODE[mode]);

  if (pend >= 0) {
    snprintf(b, sizeof(b), "Pattern: %02u>%02u", (unsigned)(p + 1), (unsigned)(pend + 1));
    drawField(F_SEQ_PAT, 94, 24, 152, 16, 2, TFT_ORANGE, b);
  } else {
    snprintf(b, sizeof(b), "Pattern: %02u", (unsigned)(p + 1));
    drawField(F_SEQ_PAT, 94, 24, 152, 16, 2, TFT_CYAN, b);
  }

  if (seqRecMode[s] == 2 && seqTranspose[s] != 0) {
    snprintf(b, sizeof(b), "Midi In: Trans %+d", (int)seqTranspose[s]);
  } else {
    snprintf(b, sizeof(b), "Midi In: %s", SEQ_REC_TXT[seqRecMode[s]]);
  }
  drawField(F_I3, 94, 40, 152, 16, 2, TFT_CYAN, b);

  describeSeq(ob, sizeof(ob), seqRoute[s]);
  snprintf(b, sizeof(b), "Out: %s", ob);
  drawField(F_SEQ_OUT, 94, 56, 152, 15, 2, TFT_CYAN, b);

  snprintf(b, sizeof(b), "Steps: %02u", (unsigned)nSteps);
  drawField(F_SEQ_STEPS, 250, 55, 68, 15, 2, TFT_YELLOW, b);

  if (isPoly || isDrum) {
    seqClampView(s);
    uint8_t curNote = seqKeyIdxToNote(s, pianoKeyIdx[s]);
    int8_t slot = polyFindNoteSlot(s, pat, sel, curNote);
    bool hasNote = (slot >= 0);
    uint8_t attr = hasNote ? pat.polyAttr[sel][slot] : 0;
    uint8_t g = hasNote ? polyGetGate(attr) : pianoDefGate[s];
    uint8_t gm = hasNote ? polyGetGateMod(attr) : pianoDefGateMod[s];
    uint8_t vel = hasNote ? pat.polyVel[sel][slot] : pianoDefVel[s];
    uint8_t rat = hasNote ? polyGetRatN(attr) : pianoDefRat[s];
    if (rat < 1) {
      rat = 1;
    }
    uint8_t vc = polyStepVoiceCount(pat, sel);

    if (isDrum) {
      const int MTLEN = 16;
      char mapT[MTLEN];
      getDrumMapTitle(seqDrumMap[s], mapT, sizeof(mapT));
      snprintf(b, sizeof(b), "St %02u/%02u  Map:%02u %s  V:%u/%u  Base:%s%s",
               (unsigned)(sel + 1), (unsigned)nSteps,
               (unsigned)(seqDrumMap[s] + 1), mapT,
               (unsigned)vc, (unsigned)SEQ_POLY_VOICES,
               SEQ_BASE_TXT[pat.base], SEQ_MOD_TXT[pat.baseMod]);
      drawField(F_PIANO_STAT, 5, 184, 310, 9, 1, TFT_YELLOW, b);

      getDrumNoteLabel(seqDrumMap[s], curNote, nb, sizeof(nb), true);
      drawGridCell(0, 0, hasNote ? TFT_GREEN : TFT_CYAN, nb);
      drawGridCell(0, 1, TFT_DARKGREY, "-");
      snprintf(b, sizeof(b), "Vel: %02u", (unsigned)vel);
      drawGridCell(0, 2, hasNote ? TFT_GREEN : TFT_YELLOW, b);
      snprintf(b, sizeof(b), "Rat: %02u", (unsigned)rat);
      drawGridCell(0, 3, hasNote ? TFT_GREEN : TFT_YELLOW, b);

      drawGridCell(1, 0, hasNote ? TFT_RED : TFT_CYAN, hasNote ? "Del" : "Add");
      drawGridCell(1, 1, TFT_CYAN, "Drummap");
      drawGridCell(1, 2, TFT_CYAN, "#Steps");
      snprintf(b, sizeof(b), "Dir: %s", SEQ_DIR_TXT[pat.dir]);
      drawGridCell(1, 3, TFT_CYAN, b);
    } else {
      seqNoteName(nb, sizeof(nb), curNote);
      snprintf(b, sizeof(b), "St %02u/%02u  Key:%-4s  V:%u/%u  Base:%s%s  RatD:%s",
               (unsigned)(sel + 1), (unsigned)nSteps, nb,
               (unsigned)vc, (unsigned)SEQ_POLY_VOICES,
               SEQ_BASE_TXT[pat.base], SEQ_MOD_TXT[pat.baseMod],
               NAMES_RATCHET[pat.ratLenIdx]);
      drawField(F_PIANO_STAT, 5, 184, 310, 9, 1, TFT_YELLOW, b);

      snprintf(b, sizeof(b), "Ptc: %s", nb);
      drawGridCell(0, 0, hasNote ? TFT_GREEN : TFT_CYAN, b);
      snprintf(b, sizeof(b), "G: %s", SEQ_GATE_TXT[g]);
      drawGridCell(0, 1, hasNote ? TFT_GREEN : TFT_YELLOW, b);
      snprintf(b, sizeof(b), "Vel: %02u", (unsigned)vel);
      drawGridCell(0, 2, hasNote ? TFT_GREEN : TFT_YELLOW, b);
      snprintf(b, sizeof(b), "Rat: %02u", (unsigned)rat);
      drawGridCell(0, 3, hasNote ? TFT_GREEN : TFT_YELLOW, b);

      drawGridCell(1, 0, hasNote ? TFT_RED : TFT_CYAN, hasNote ? "Del" : "Add");
      if (gm == 1) {
        drawGridCell(1, 1, TFT_GREEN, "G: trpl");
      } else if (gm == 2) {
        drawGridCell(1, 1, TFT_GREEN, "G: dot");
      } else {
        drawGridCell(1, 1, TFT_CYAN, "G: nrm");
      }
      drawGridCell(1, 2, TFT_CYAN, "#Steps");
      snprintf(b, sizeof(b), "Dir: %s", SEQ_DIR_TXT[pat.dir]);
      drawGridCell(1, 3, TFT_CYAN, b);
    }
  } else {
    snprintf(b, sizeof(b), "St %02u/%02u", (unsigned)(sel + 1), (unsigned)nSteps);
    drawField(F_SEQ_ST, 5, 173, 74, 16, 2, pat.mute[sel] ? TFT_DARKGREY : TFT_YELLOW, b);
    snprintf(b, sizeof(b), "Base: %s%s", SEQ_BASE_TXT[pat.base], SEQ_MOD_TXT[pat.baseMod]);
    drawField(F_SEQ_BASE, 86, 173, 94, 16, 2, TFT_YELLOW, b);
    if (key) {
      snprintf(b, sizeof(b), "RatD: %s", NAMES_RATCHET[pat.ratLenIdx]);
      drawField(F_SEQ_DIR, 184, 173, 84, 16, 2, TFT_YELLOW, b);
    } else {
      drawField(F_SEQ_DIR, 184, 173, 84, 16, 2, TFT_DARKGREY, "");
    }
    drawField(F_SEQ_MUTE, 272, 173, 44, 16, 2, TFT_RED, pat.mute[sel] ? "MUTE" : "");

    if (key) {
      seqNoteName(nb, sizeof(nb), quantizeScaleDown(pat.val[sel]));
      snprintf(b, sizeof(b), "Ptc: %s", nb);
      drawGridCell(0, 0, pat.mute[sel] ? TFT_DARKGREY : TFT_CYAN, b);
      snprintf(b, sizeof(b), "G: %s", SEQ_GATE_TXT[pat.gate[sel]]);
      drawGridCell(0, 1, TFT_YELLOW, b);
      snprintf(b, sizeof(b), "Vel: %02u", (unsigned)pat.vel[sel]);
      drawGridCell(0, 2, TFT_YELLOW, b);
      snprintf(b, sizeof(b), "Rat: %02u", (unsigned)pat.ratN[sel]);
      drawGridCell(0, 3, TFT_YELLOW, b);

      drawGridCell(1, 0, pat.mute[sel] ? TFT_RED : TFT_CYAN, "On/Off");
      if (pat.gateMod[sel] == 1) {
        drawGridCell(1, 1, TFT_GREEN, "G: trpl");
      } else if (pat.gateMod[sel] == 2) {
        drawGridCell(1, 1, TFT_GREEN, "G: dot");
      } else {
        drawGridCell(1, 1, TFT_CYAN, "G: nrm");
      }
      drawGridCell(1, 2, TFT_CYAN, "#Steps");
      snprintf(b, sizeof(b), "Dir: %s", SEQ_DIR_TXT[pat.dir]);
      drawGridCell(1, 3, TFT_CYAN, b);
    } else {
      snprintf(b, sizeof(b), "CC: %02u", (unsigned)pat.val[sel]);
      drawGridCell(0, 0, pat.mute[sel] ? TFT_DARKGREY : TFT_ORANGE, b);
      drawGridCell(0, 1, TFT_DARKGREY, "-");
      drawGridCell(0, 2, TFT_DARKGREY, "-");
      drawGridCell(0, 3, TFT_DARKGREY, "-");

      drawGridCell(1, 0, pat.mute[sel] ? TFT_RED : TFT_CYAN, "On/Off");
      drawGridCell(1, 1, TFT_DARKGREY, "-");
      drawGridCell(1, 2, TFT_CYAN, "#Steps");
      snprintf(b, sizeof(b), "Dir: %s", SEQ_DIR_TXT[pat.dir]);
      drawGridCell(1, 3, TFT_CYAN, b);
    }
  }
}