#pragma once

// ==================== STEP SEQUENCER: DRUMMAPS, DRUMPATTERNS, LOOP, LFO & ADSR ====================

void initStepSeqScreen();
void openDrumHubMenu(uint8_t sel);
void openDrumMapMenu(uint8_t sel);
void openDrumMapEdit(uint8_t mapIdx, uint8_t note);
void openDrumPatMenu(uint8_t bank, uint8_t pat, uint8_t mode);

static uint8_t drumMapAction = 0;  // 0 = Load, 1 = Name, 2 = Edit
static uint8_t drumPatTop = 0;

inline void startDrumPatFsCmd(uint8_t cmd, uint8_t seqIdx, uint8_t slot) {
  fsArgBank = seqIdx;
  fsArgPatch = slot;
  fsDone = false;
  fsResult = 0;
  fsLastDoneCmd = FS_NONE;
  __dmb();
  fsCmd = cmd;
  fsPending = true;
  drumPatBusy = true;
}

void restoreDrumPatBackup(uint8_t s) {
  if (!drumPatHasBackup) {
    return;
  }
  uint8_t p = (drumPatBackupPat < SEQ_PATTERNS) ? drumPatBackupPat : activePat[s];
  seqFlush(s);
  seqClearRecState(s);
  seqPat[s][p] = drumPatBackup;
  activePat[s] = p;
  seqSel[s] = drumPatBackupSel;
  uint8_t nSteps = seqStepsOf(seqPat[s][p]);
  if (seqSel[s] >= nSteps) {
    seqSel[s] = nSteps - 1;
  }
  seqResync(s);
  drumPatHasBackup = false;
}

void triggerDrumPatPreview(uint8_t s) {
  if (drumPatMode != 0) {
    return;
  }
  if (drumPatBank == 0) {
    drumPatNeedReload = false;
    drumPatDebounceUntil = 0;
    loadFixedDrumPreset(s, drumPatSel);
  } else {
    drumPatNeedReload = true;
    drumPatDebounceUntil = millis() + 150;
  }
}

// ==================== TRANSPOSE ROW & TRANSPOSE PATTERN ====================

void applyDrumTransposeRow(uint8_t s, uint8_t srcNote, uint8_t tgtNote) {
  if (srcNote == tgtNote) {
    return;
  }
  SeqPattern& pat = seqPat[s][activePat[s]];
  for (uint8_t st = 0; st < SEQ_MAX_STEPS; st++) {
    int8_t srcSlot = -1;
    int8_t tgtSlot = -1;
    for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
      if (pat.polyVel[st][v] == 0) {
        continue;
      }
      if (pat.polyNote[st][v] == srcNote) {
        srcSlot = (int8_t)v;
      } else if (pat.polyNote[st][v] == tgtNote) {
        tgtSlot = (int8_t)v;
      }
    }
    if (srcSlot >= 0) {
      if (tgtSlot >= 0) {
        if (pat.polyVel[st][srcSlot] > pat.polyVel[st][tgtSlot]) {
          pat.polyVel[st][tgtSlot] = pat.polyVel[st][srcSlot];
          pat.polyAttr[st][tgtSlot] = pat.polyAttr[st][srcSlot];
        }
        pat.polyVel[st][srcSlot] = 0;
      } else {
        pat.polyNote[st][srcSlot] = tgtNote;
      }
    }
  }
  pianoKeyIdx[s] = seqNoteToKeyIdx(s, tgtNote);
  seqClampView(s);
}

void drawDrumTransposeWindow() {
  uint8_t s = activeSeq;
  const int wx = 18;
  const int wy = 46;
  const int ww = 284;
  const int wh = 138;
  const int BLEN = 48;
  const int NLEN = 8;
  const int LLEN = 10;
  uint16_t bg = thBg();
  char b[BLEN];
  char nSrc[NLEN];
  char nTgt[NLEN];
  char lSrc[LLEN];
  char lTgt[LLEN];

  seqNoteName(nSrc, sizeof(nSrc), drumTrnspSrcNote);
  seqNoteName(nTgt, sizeof(nTgt), drumTrnspTgtNote);
  getDrumNoteLabel(seqDrumMap[s], drumTrnspSrcNote, lSrc, sizeof(lSrc), false);
  getDrumNoteLabel(seqDrumMap[s], drumTrnspTgtNote, lTgt, sizeof(lTgt), false);

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 10);
  tft.print("Transpose Row");

  if (lSrc[0]) {
    snprintf(b, sizeof(b), "From: %03u %-4s (%s)", (unsigned)drumTrnspSrcNote, nSrc, lSrc);
  } else {
    snprintf(b, sizeof(b), "From: %03u %-4s", (unsigned)drumTrnspSrcNote, nSrc);
  }
  tft.setTextColor(thMap(TFT_LIGHTGREY), bg);
  tft.setCursor(wx + 12, wy + 36);
  tft.print(b);

  int diff = (int)drumTrnspTgtNote - (int)drumTrnspSrcNote;
  if (lTgt[0]) {
    snprintf(b, sizeof(b), "To:   %03u %-4s (%s) [%+d]", (unsigned)drumTrnspTgtNote, nTgt, lTgt, diff);
  } else {
    snprintf(b, sizeof(b), "To:   %03u %-4s [%+d]", (unsigned)drumTrnspTgtNote, nTgt, diff);
  }
  tft.setTextColor(thMap(TFT_GREEN), bg);
  tft.setCursor(wx + 12, wy + 58);
  tft.print(b);

  snprintf(b, sizeof(b), "Hits in Pattern: %u", (unsigned)drumTrnspHits);
  tft.setTextColor(thMap(TFT_CYAN), bg);
  tft.setCursor(wx + 12, wy + 84);
  tft.print(b);

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 110);
  tft.print("Enc 0/4: Note  Btn 12: OK  Other: Exit");
}

void startDrumTransposeRow() {
  uint8_t s = activeSeq;
  const int NBTN = 16;
  const int E0 = 0;
  const int E4 = 4;
  for (int i = 0; i < NBTN; i++) {
    trigger_flag[i] = 0;
  }
  drumTrnspOpen = true;
  drumTrnspSrcNote = seqKeyIdxToNote(s, pianoKeyIdx[s]);
  drumTrnspTgtNote = drumTrnspSrcNote;
  drumTrnspHits = 0;
  const SeqPattern& pat = seqPat[s][activePat[s]];
  for (uint8_t st = 0; st < SEQ_MAX_STEPS; st++) {
    for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
      if (pat.polyVel[st][v] > 0 && pat.polyNote[st][v] == drumTrnspSrcNote) {
        drumTrnspHits++;
      }
    }
  }
  confirmWaitUntil = millis() + 250;

  encLock();
  enc_minValue[E0] = 0;
  enc_maxValue[E0] = PIANO_MAX_NOTE;
  enc_currentValue[E0] = drumTrnspTgtNote;
  enc_lastValue[E0] = drumTrnspTgtNote;
  enc_stepOnly[E0] = false;
  encValueChangeFlag[E0] = false;

  enc_minValue[E4] = 0;
  enc_maxValue[E4] = PIANO_MAX_NOTE;
  enc_currentValue[E4] = drumTrnspTgtNote;
  enc_lastValue[E4] = drumTrnspTgtNote;
  enc_stepOnly[E4] = false;
  encValueChangeFlag[E4] = false;
  encUnlock();

  drawDrumTransposeWindow();
}

void applyDrumTransposePattern(uint8_t s, int8_t delta) {
  if (delta == 0) {
    return;
  }
  SeqPattern& pat = seqPat[s][activePat[s]];
  for (uint8_t st = 0; st < SEQ_MAX_STEPS; st++) {
    for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
      if (pat.polyVel[st][v] == 0) {
        continue;
      }
      int nn = (int)pat.polyNote[st][v] + (int)delta;
      if (nn < 0) {
        nn = 0;
      }
      if (nn > PIANO_MAX_NOTE) {
        nn = PIANO_MAX_NOTE;
      }
      pat.polyNote[st][v] = (uint8_t)nn;
    }
  }
  int curN = (int)seqKeyIdxToNote(s, pianoKeyIdx[s]) + (int)delta;
  if (curN < 0) {
    curN = 0;
  }
  if (curN > PIANO_MAX_NOTE) {
    curN = PIANO_MAX_NOTE;
  }
  pianoKeyIdx[s] = seqNoteToKeyIdx(s, (uint8_t)curN);
  seqClampView(s);
}

void drawDrumTransPatWindow() {
  const int wx = 18;
  const int wy = 46;
  const int ww = 284;
  const int wh = 138;
  const int BLEN = 48;
  const int NLEN = 8;
  uint16_t bg = thBg();
  char b[BLEN];
  char nA[NLEN];
  char nB[NLEN];

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 10);
  tft.print("Transpose Pattern");

  if (drumTrnspPatMin == 0 && drumTrnspPatMax == 0 && drumTrnspPatMaxNote < drumTrnspPatMinNote) {
    tft.setTextColor(thMap(TFT_DARKGREY), bg);
    tft.setCursor(wx + 12, wy + 52);
    tft.print("Pattern has no drum hits");
  } else {
    seqNoteName(nA, sizeof(nA), drumTrnspPatMinNote);
    seqNoteName(nB, sizeof(nB), drumTrnspPatMaxNote);
    snprintf(b, sizeof(b), "Old: %03u(%s) .. %03u(%s)",
             (unsigned)drumTrnspPatMinNote, nA,
             (unsigned)drumTrnspPatMaxNote, nB);
    tft.setTextColor(thMap(TFT_LIGHTGREY), bg);
    tft.setCursor(wx + 12, wy + 36);
    tft.print(b);

    snprintf(b, sizeof(b), "Shift: %+d Semitones", (int)drumTrnspPatDelta);
    tft.setTextColor(thMap(TFT_GREEN), bg);
    tft.setCursor(wx + 12, wy + 60);
    tft.print(b);

    uint8_t newMin = (uint8_t)((int)drumTrnspPatMinNote + (int)drumTrnspPatDelta);
    uint8_t newMax = (uint8_t)((int)drumTrnspPatMaxNote + (int)drumTrnspPatDelta);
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

void startDrumTransposePattern() {
  uint8_t s = activeSeq;
  const int NBTN = 16;
  const int E0 = 0;
  const int E4 = 4;
  for (int i = 0; i < NBTN; i++) {
    trigger_flag[i] = 0;
  }
  drumTrnspPatOpen = true;
  drumTrnspPatDelta = 0;
  uint8_t minN = 255;
  uint8_t maxN = 0;
  const SeqPattern& pat = seqPat[s][activePat[s]];
  for (uint8_t st = 0; st < SEQ_MAX_STEPS; st++) {
    for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
      if (pat.polyVel[st][v] > 0) {
        uint8_t nt = pat.polyNote[st][v];
        if (nt < minN) {
          minN = nt;
        }
        if (nt > maxN) {
          maxN = nt;
        }
      }
    }
  }
  drumTrnspPatMinNote = minN;
  drumTrnspPatMaxNote = maxN;
  if (minN <= maxN) {
    drumTrnspPatMin = (int8_t)(-(int)minN);
    drumTrnspPatMax = (int8_t)((int)PIANO_MAX_NOTE - (int)maxN);
  } else {
    drumTrnspPatMin = 0;
    drumTrnspPatMax = 0;
  }
  confirmWaitUntil = millis() + 250;

  encLock();
  enc_minValue[E0] = drumTrnspPatMin;
  enc_maxValue[E0] = drumTrnspPatMax;
  enc_currentValue[E0] = 0;
  enc_lastValue[E0] = 0;
  enc_stepOnly[E0] = false;
  encValueChangeFlag[E0] = false;

  enc_minValue[E4] = drumTrnspPatMin;
  enc_maxValue[E4] = drumTrnspPatMax;
  enc_currentValue[E4] = 0;
  enc_lastValue[E4] = 0;
  enc_stepOnly[E4] = false;
  encValueChangeFlag[E4] = false;
  encUnlock();

  drawDrumTransPatWindow();
}

// ==================== DRUM NAME EDITOR (NOTE / MAP / DRUMPATTERN) ====================

void drumSyncCharEncoders() {
  char c = drumNameBuf[drumNamePos];
  const int E0 = 0;
  const int E1 = 1;
  const int E2 = 2;
  const int E3 = 3;
  encLock();

  enc_minValue[E0] = 0;
  enc_maxValue[E0] = 25;
  enc_stepOnly[E0] = true;
  enc_currentValue[E0] = (c >= 'A' && c <= 'Z') ? (c - 'A') : 0;
  enc_lastValue[E0] = enc_currentValue[E0];
  encValueChangeFlag[E0] = false;

  enc_minValue[E1] = 0;
  enc_maxValue[E1] = 25;
  enc_stepOnly[E1] = true;
  enc_currentValue[E1] = (c >= 'a' && c <= 'z') ? (c - 'a') : 0;
  enc_lastValue[E1] = enc_currentValue[E1];
  encValueChangeFlag[E1] = false;

  enc_minValue[E2] = 0;
  enc_maxValue[E2] = 9;
  enc_stepOnly[E2] = true;
  enc_currentValue[E2] = (c >= '0' && c <= '9') ? (c - '0') : 0;
  enc_lastValue[E2] = enc_currentValue[E2];
  encValueChangeFlag[E2] = false;

  enc_minValue[E3] = 0;
  enc_maxValue[E3] = 2;
  enc_stepOnly[E3] = true;
  int sp = 0;
  for (int k = 0; k < 3; k++) {
    if (c == DRUM_NAME_SPEC[k]) {
      sp = k;
    }
  }
  enc_currentValue[E3] = sp;
  enc_lastValue[E3] = sp;
  encValueChangeFlag[E3] = false;

  encUnlock();
}

void drawDrumNameWindow(bool full) {
  const int wx = 12;
  const int wy = 38;
  const int ww = 296;
  const int wh = 154;
  const int BLEN = 44;
  const int NBLEN = 8;
  uint16_t bg = thBg();
  char b[BLEN];

  if (full) {
    tft.fillRect(wx, wy, ww, wh, bg);
    tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
    tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

    tft.setTextFont(2);
    tft.setTextColor(thMap(TFT_YELLOW), bg);
    tft.setCursor(wx + 12, wy + 10);
    if (drumNameKind == 1) {
      snprintf(b, sizeof(b), "Name Drummap %02u", (unsigned)(drumNameTargetMap + 1));
    } else if (drumNameKind == 2) {
      snprintf(b, sizeof(b), "Name Drumpattern B-%03u", (unsigned)(drumNameTargetNote + 1));
    } else {
      char nb[NBLEN];
      seqNoteName(nb, sizeof(nb), drumNameTargetNote);
      snprintf(b, sizeof(b), "Name Note %03u (%s) Map %02u",
               (unsigned)drumNameTargetNote, nb, (unsigned)(drumNameTargetMap + 1));
    }
    tft.print(b);
  }

  int cx0 = wx + (ww - drumNameMaxLen * 16) / 2;
  int cy = wy + 40;
  tft.setTextFont(2);
  for (int i = 0; i < drumNameMaxLen; i++) {
    int cx = cx0 + i * 16;
    bool sel = (i == drumNamePos);
    uint16_t cbg = sel ? TFT_BLUE : bg;
    uint16_t cfg = sel ? TFT_WHITE : thMap(TFT_GREEN);
    tft.fillRect(cx, cy, 15, 22, cbg);
    tft.drawRect(cx, cy, 15, 22, sel ? thMap(TFT_YELLOW) : thMap(TFT_DARKGREY));
    tft.setTextColor(cfg, cbg);
    tft.setCursor(cx + 4, cy + 3);
    tft.print(drumNameBuf[i]);
  }

  if (full) {
    tft.setTextColor(thMap(TFT_DARKGREY), bg);
    tft.setCursor(wx + 10, wy + 76);
    tft.print("E0: A-Z   E1: a-z   E2: 0-9");
    tft.setCursor(wx + 10, wy + 94);
    tft.print("E3: Space / - / _");
    tft.setCursor(wx + 10, wy + 112);
    tft.print("E4: Cursor Position");
    tft.setTextColor(thMap(TFT_YELLOW), bg);
    tft.setCursor(wx + 10, wy + 132);
    tft.print("Btn 12: SAVE      Other: Exit");
  }
}

void startDrumNameEditor(uint8_t kind, uint8_t mapIdx, uint8_t noteOrSlot, uint8_t returnTo) {
  if (kind != 2 && (mapIdx == 0 || mapIdx > DRUMMAP_USER_COUNT)) {
    showFeedback("Drummap", "GM Std is fixed!", TFT_RED);
    return;
  }
  const int NBTN = 16;
  const int E4 = 4;
  for (int i = 0; i < NBTN; i++) {
    trigger_flag[i] = 0;
  }
  drumNameOpen = true;
  drumNameKind = kind;
  drumNameTargetMap = mapIdx;
  drumNameTargetNote = noteOrSlot;
  drumNameReturnTo = returnTo;
  drumNameMaxLen = (kind == 0) ? DRUMMAP_NOTE_LEN : DRUMMAP_NAME_LEN;
  confirmWaitUntil = millis() + 350;

  memset(drumNameBuf, ' ', drumNameMaxLen);
  drumNameBuf[drumNameMaxLen] = 0;
  const char* src = "";
  if (kind == 1) {
    src = drumStore.maps[mapIdx - 1].name;
  } else if (kind == 2) {
    src = drumPatIdx.names[noteOrSlot];
  } else {
    src = drumStore.maps[mapIdx - 1].notes[noteOrSlot];
  }
  size_t len = strlen(src);
  if (len > drumNameMaxLen) {
    len = drumNameMaxLen;
  }
  memcpy(drumNameBuf, src, len);

  drumNamePos = 0;
  encLock();
  enc_minValue[E4] = 0;
  enc_maxValue[E4] = drumNameMaxLen - 1;
  enc_currentValue[E4] = 0;
  enc_lastValue[E4] = 0;
  enc_stepOnly[E4] = true;
  encValueChangeFlag[E4] = false;
  encUnlock();

  drumSyncCharEncoders();
  drawDrumNameWindow(true);
}

// ==================== DRUMMAP & DRUMPATTERN HUB MENU (6 EINTRAEGE) ====================

void drawDrumHubScreen(bool fresh) {
  const int BLEN = 36;
  const int LCNT = 6;
  char b[BLEN];
  if (fresh) {
    prepareScreen(DK_DRUM_HUB);
    snprintf(b, sizeof(b), "SEQ %02u - Drummap / Pattern", (unsigned)(activeSeq + 1));
    drawField(F_TITLE, 5, 5, 310, 16, 2, TFT_YELLOW, b);
    drawGridFrame();
  }

  const char* labels[LCNT] = {
    "1. Name Drummap",
    "2. Load Drummap",
    "3. Edit Drummap",
    "4. Name Drumpattern",
    "5. Load Drumpattern",
    "6. Save Drumpattern"
  };

  for (uint8_t r = 0; r < LCNT; r++) {
    int y = 32 + r * 22;
    drawRow(r, y, 8, 220, labels[r], "", (r == drumHubSel) ? 1 : 0);
  }

  drawGridCell(0, 0, TFT_DARKGREY, "-");
  drawGridCell(0, 1, TFT_DARKGREY, "-");
  drawGridCell(0, 2, TFT_DARKGREY, "-");
  drawGridCell(0, 3, TFT_DARKGREY, "-");

  drawGridCell(1, 0, TFT_CYAN, "Open");
  drawGridCell(1, 1, TFT_DARKGREY, "-");
  drawGridCell(1, 2, TFT_DARKGREY, "-");
  drawGridCell(1, 3, TFT_CYAN, "Back");
}

void openDrumHubMenu(uint8_t sel) {
  const int E4 = 4;
  drumHubOpen = true;
  drumMapMenuOpen = false;
  drumMapEditOpen = false;
  drumPatMenuOpen = false;
  drumHubSel = (sel < 6) ? sel : 0;

  encLock();
  enc_minValue[E4] = 0;
  enc_maxValue[E4] = 5;
  enc_currentValue[E4] = drumHubSel;
  enc_lastValue[E4] = drumHubSel;
  enc_stepOnly[E4] = true;
  encValueChangeFlag[E4] = false;
  encUnlock();

  drawnKind = DK_NONE;
  drawDrumHubScreen(true);
}

// ==================== DRUMMAP MENU & EDIT DRUMMAP ====================

void drawDrumMapMenuScreen(bool fresh) {
  const int BLEN = 48;
  const int NMLEN = 16;
  char b[BLEN];
  char nm[NMLEN];

  if (fresh) {
    prepareScreen(DK_DRUMMAP_MENU);
    snprintf(b, sizeof(b), "SEQ %02u - Drummaps", (unsigned)(activeSeq + 1));
    drawField(F_TITLE, 5, 5, 220, 16, 2, TFT_YELLOW, b);
    drawGridFrame();
  }
  snprintf(b, sizeof(b), "Act:%02u", (unsigned)(seqDrumMap[activeSeq] + 1));
  drawField(F_POS, 244, 5, 72, 16, 2, TFT_GREEN, b);

  const uint8_t visRows = 8;
  for (uint8_t r = 0; r < visRows; r++) {
    uint8_t idx = drumMapTop + r;
    int y = 28 + r * 19;
    if (idx >= DRUMMAP_COUNT) {
      drawRow(r, y, 8, 220, "", "", 0);
      continue;
    }
    getDrumMapTitle(idx, nm, sizeof(nm));
    snprintf(b, sizeof(b), "%02u: %s", (unsigned)(idx + 1), nm);
    const char* tag = (idx == 0) ? "[FIX]" : ((idx == seqDrumMap[activeSeq]) ? "[ACT]" : "");
    drawRow(r, y, 8, 250, b, tag, (idx == drumMapSel) ? 1 : 0);
  }

  drawGridCell(0, 0, TFT_DARKGREY, "-");
  drawGridCell(0, 1, TFT_DARKGREY, "-");
  drawGridCell(0, 2, TFT_DARKGREY, "-");
  drawGridCell(0, 3, TFT_DARKGREY, "-");

  drawGridCell(1, 0, (drumMapAction == 0) ? TFT_GREEN : TFT_CYAN, "Load");
  drawGridCell(1, 1, (drumMapSel == 0) ? TFT_DARKGREY : ((drumMapAction == 1) ? TFT_GREEN : TFT_CYAN), "Name");
  drawGridCell(1, 2, (drumMapSel == 0) ? TFT_DARKGREY : ((drumMapAction == 2) ? TFT_GREEN : TFT_CYAN), "Edit");
  drawGridCell(1, 3, TFT_CYAN, "Back");
}

void openDrumMapMenu(uint8_t sel) {
  const int E4 = 4;
  drumHubOpen = false;
  drumMapMenuOpen = true;
  drumMapEditOpen = false;
  drumMapSel = (sel < DRUMMAP_COUNT) ? sel : 0;
  drumMapTop = (drumMapSel >= 4) ? (drumMapSel - 3) : 0;
  if (drumMapTop > DRUMMAP_COUNT - 8) {
    drumMapTop = DRUMMAP_COUNT - 8;
  }

  encLock();
  enc_minValue[E4] = 0;
  enc_maxValue[E4] = DRUMMAP_COUNT - 1;
  enc_currentValue[E4] = drumMapSel;
  enc_lastValue[E4] = drumMapSel;
  enc_stepOnly[E4] = true;
  encValueChangeFlag[E4] = false;
  encUnlock();

  drawnKind = DK_NONE;
  drawDrumMapMenuScreen(true);
}
void drawDrumMapEditScreen(bool fresh) {
  const int BLEN = 48;
  const int NBLEN = 8;
  const int LBLLEN = 12;
  const int MTLEN = 16;
  const int LHSLEN = 16;
  char b[BLEN];
  char nb[NBLEN];
  char lbl[LBLLEN];
  char gm[LBLLEN];

  if (fresh) {
    prepareScreen(DK_DRUMMAP_EDIT);
    char mt[MTLEN];
    getDrumMapTitle(drumMapEditMap, mt, sizeof(mt));
    snprintf(b, sizeof(b), "Edit Map %02u: %s", (unsigned)(drumMapEditMap + 1), mt);
    drawField(F_TITLE, 5, 5, 250, 16, 2, TFT_YELLOW, b);
    drawGridFrame();
  }
  snprintf(b, sizeof(b), "%03u", (unsigned)drumMapEditNote);
  drawField(F_POS, 268, 5, 48, 16, 2, TFT_CYAN, b);

  const uint8_t visRows = 8;
  for (uint8_t r = 0; r < visRows; r++) {
    uint8_t nt = drumMapEditTop + r;
    int y = 28 + r * 19;
    if (nt > PIANO_MAX_NOTE) {
      drawRow(r, y, 8, 170, "", "", 0);
      continue;
    }
    seqNoteName(nb, sizeof(nb), nt);
    getDrumNoteLabel(drumMapEditMap, nt, lbl, sizeof(lbl), false);
    if (!lbl) {
      getDrumNoteLabel(0, nt, gm, sizeof(gm), false);
      if (gm) {
        snprintf(b, sizeof(b), "--- (GM:%s)", gm);
      } else {
        snprintf(b, sizeof(b), "---");
      }
    } else {
      snprintf(b, sizeof(b), "%s", lbl);
    }
    char lhs[LHSLEN];
    snprintf(lhs, sizeof(lhs), "%03u %-4s", (unsigned)nt, nb);
    drawRow(r, y, 8, 120, lhs, b, (nt == drumMapEditNote) ? 1 : 0);
  }

  drawGridCell(0, 0, TFT_DARKGREY, "-");
  drawGridCell(0, 1, TFT_DARKGREY, "-");
  drawGridCell(0, 2, TFT_DARKGREY, "-");
  drawGridCell(0, 3, TFT_DARKGREY, "-");

  drawGridCell(1, 0, TFT_RED, "Clear");
  drawGridCell(1, 1, TFT_CYAN, "Copy GM");
  drawGridCell(1, 2, TFT_CYAN, "Name");
  drawGridCell(1, 3, TFT_CYAN, "Back");
}

void openDrumMapEdit(uint8_t mapIdx, uint8_t note) {
  if (mapIdx == 0 || mapIdx > DRUMMAP_USER_COUNT) {
    showFeedback("Drummap", "GM Std is fixed!", TFT_RED);
    return;
  }
  const int E4 = 4;
  drumMapMenuOpen = false;
  drumMapEditOpen = true;
  drumMapEditMap = mapIdx;
  drumMapEditNote = (note <= PIANO_MAX_NOTE) ? note : 36;
  drumMapEditTop = (drumMapEditNote >= 4) ? (drumMapEditNote - 3) : 0;
  if (drumMapEditTop > PIANO_MAX_NOTE - 7) {
    drumMapEditTop = PIANO_MAX_NOTE - 7;
  }

  encLock();
  enc_minValue[E4] = 0;
  enc_maxValue[E4] = PIANO_MAX_NOTE;
  enc_currentValue[E4] = drumMapEditNote;
  enc_lastValue[E4] = drumMapEditNote;
  enc_stepOnly[E4] = false;
  encValueChangeFlag[E4] = false;
  encUnlock();

  drawnKind = DK_NONE;
  drawDrumMapEditScreen(true);
}

// ==================== DRUMPATTERN MENU (BANK A FIXED / BANK B USER + PREVIEW) ====================

void drawDrumPatMenuScreen(bool fresh) {
  const int BLEN = 48;
  char b[BLEN];
  if (fresh) {
    prepareScreen(DK_DRUMPAT_MENU);
    snprintf(b, sizeof(b), "SEQ %02u - Drumpatterns", (unsigned)(activeSeq + 1));
    drawField(F_TITLE, 5, 5, 220, 16, 2, TFT_YELLOW, b);
    drawGridFrame();
  }

  const char* mTag = (drumPatMode == 1) ? "[SAVE]" : ((drumPatMode == 2) ? "[NAME]" : "[PRV]");
  drawField(F_POS, 240, 5, 76, 16, 2, TFT_ORANGE, mTag);

  if (drumPatBank == 0) {
    drawField(F_LBL1, 5, 25, 310, 16, 2, TFT_CYAN, "Bank A: Fixed Presets (128)");
  } else {
    drawField(F_LBL1, 5, 25, 310, 16, 2, TFT_GREEN, "Bank B: User Presets (128)");
  }

  const uint8_t visRows = 7;
  for (uint8_t r = 0; r < visRows; r++) {
    uint8_t idx = drumPatTop + r;
    int y = 46 + r * 19;
    if (idx >= DRUMPAT_PER_BANK) {
      drawRow(r, y, 8, 220, "", "", 0);
      continue;
    }
    if (drumPatBank == 0) {
      snprintf(b, sizeof(b), "A-%03u %s", (unsigned)(idx + 1), FIXED_DRUM_PRESETS[idx].name);
      drawRow(r, y, 8, 248, b, "[FIX]", (idx == drumPatSel) ? 1 : 0);
    } else {
      bool valid = isDrumPatValid(idx);
      snprintf(b, sizeof(b), "B-%03u %s", (unsigned)(idx + 1), drumPatIdx.names[idx]);
      drawRow(r, y, 8, 248, b, valid ? "*" : "", (idx == drumPatSel) ? 1 : 0);
    }
  }

  snprintf(b, sizeof(b), "Pat: %03u", (unsigned)(drumPatSel + 1));
  drawGridCell(0, 0, TFT_YELLOW, b);
  drawGridCell(0, 1, TFT_YELLOW, (drumPatBank == 0) ? "Bank: A" : "Bank: B");
  drawGridCell(0, 2, TFT_DARKGREY, "-");
  drawGridCell(0, 3, TFT_DARKGREY, "-");

  if (drumPatMode == 0) {
    drawGridCell(1, 0, TFT_GREEN, "Load");
    drawGridCell(1, 1, TFT_DARKGREY, "-");
    drawGridCell(1, 2, TFT_DARKGREY, "-");
    drawGridCell(1, 3, TFT_RED, "Cancel");
  } else {
    drawGridCell(1, 0, TFT_CYAN, "Load");
    drawGridCell(1, 1, (drumPatBank == 0) ? TFT_DARKGREY : ((drumPatMode == 1) ? TFT_GREEN : TFT_CYAN), "Save");
    drawGridCell(1, 2, (drumPatBank == 0) ? TFT_DARKGREY : ((drumPatMode == 2) ? TFT_GREEN : TFT_CYAN), "Name");
    drawGridCell(1, 3, TFT_CYAN, "Back");
  }
}

void drumPatSyncEncoders() {
  const int E0 = 0;
  const int E1 = 1;
  const int E4 = 4;
  encLock();
  enc_minValue[E0] = 0;
  enc_maxValue[E0] = DRUMPAT_PER_BANK - 1;
  enc_currentValue[E0] = drumPatSel;
  enc_lastValue[E0] = drumPatSel;
  enc_stepOnly[E0] = false;
  encValueChangeFlag[E0] = false;

  enc_minValue[E1] = 0;
  enc_maxValue[E1] = 1;
  enc_currentValue[E1] = drumPatBank;
  enc_lastValue[E1] = drumPatBank;
  enc_stepOnly[E1] = true;
  encValueChangeFlag[E1] = false;

  enc_minValue[E4] = 0;
  enc_maxValue[E4] = DRUMPAT_PER_BANK - 1;
  enc_currentValue[E4] = drumPatSel;
  enc_lastValue[E4] = drumPatSel;
  enc_stepOnly[E4] = false;
  encValueChangeFlag[E4] = false;
  encUnlock();
}

void openDrumPatMenu(uint8_t bank, uint8_t pat, uint8_t mode) {
  uint8_t s = activeSeq;
  drumHubOpen = false;
  drumPatMenuOpen = true;
  drumPatBusy = false;
  drumPatNeedReload = false;
  drumPatDebounceUntil = 0;
  drumPatPostAction = 0;
  drumPatBank = (bank <= 1) ? bank : 0;
  drumPatSel = (pat < DRUMPAT_PER_BANK) ? pat : 0;
  drumPatMode = (mode <= 2) ? mode : 0;
  drumPatTop = (drumPatSel >= 3) ? (drumPatSel - 3) : 0;
  if (drumPatTop > DRUMPAT_PER_BANK - 7) {
    drumPatTop = DRUMPAT_PER_BANK - 7;
  }

  if (drumPatMode == 0 && !drumPatHasBackup) {
    drumPatBackupPat = activePat[s];
    drumPatBackup = seqPat[s][drumPatBackupPat];
    drumPatBackupSel = seqSel[s];
    drumPatHasBackup = true;
  } else if (drumPatMode != 0) {
    drumPatHasBackup = false;
  }

  drumPatSyncEncoders();
  drawnKind = DK_NONE;
  drawDrumPatMenuScreen(true);

  if (drumPatMode == 0) {
    triggerDrumPatPreview(s);
  }
}

// ==================== BUTTON 9 POPUP & MODALS ====================

void drawDrumBtn9Popup() {
  uint8_t s = activeSeq;
  uint8_t curNote = seqKeyIdxToNote(s, pianoKeyIdx[s]);
  const int NBLEN = 8;
  const int LBLLEN = 12;
  const int OPTLEN = 36;
  const int OPTCNT = 4;
  char nb[NBLEN];
  char lbl[LBLLEN];
  seqNoteName(nb, sizeof(nb), curNote);
  getDrumNoteLabel(seqDrumMap[s], curNote, lbl, sizeof(lbl), false);

  const int wx = 20;
  const int wy = 32;
  const int ww = 280;
  const int wh = 158;
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 8);
  tft.print("Drum Options");

  char opt0[OPTLEN];
  if (lbl) {
    snprintf(opt0, sizeof(opt0), "1. Name Note %s (%s)", nb, lbl);
  } else {
    snprintf(opt0, sizeof(opt0), "1. Name Note %s", nb);
  }

  const char* opts[OPTCNT] = {
    opt0,
    "2. Transpose Row",
    "3. Transpose Pattern",
    "4. Drummap / Pattern"
  };

  for (int i = 0; i < OPTCNT; i++) {
    int oy = wy + 34 + i * 22;
    bool sel = (drumBtn9Sel == i);
    tft.fillRect(wx + 8, oy - 2, ww - 16, 20, bg);
    tft.setTextColor(thMap(sel ? TFT_GREEN : TFT_LIGHTGREY), bg);
    tft.setCursor(wx + 14, oy);
    tft.print(opts[i]);
    if (sel) {
      tft.drawRect(wx + 8, oy - 2, ww - 16, 20, thMap(TFT_WHITE));
    }
  }

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 132);
  tft.print("Enc 4: Sel  Btn 12: OK  Other: Exit");
}

void startDrumBtn9Popup() {
  const int NBTN = 16;
  const int E4 = 4;
  for (int i = 0; i < NBTN; i++) {
    trigger_flag[i] = 0;
  }
  drumBtn9Open = true;
  drumBtn9Sel = 0;
  confirmWaitUntil = millis() + 250;

  encLock();
  enc_minValue[E4] = 0;
  enc_maxValue[E4] = 3;
  enc_currentValue[E4] = 0;
  enc_lastValue[E4] = 0;
  enc_stepOnly[E4] = true;
  encValueChangeFlag[E4] = false;
  encUnlock();

  drawDrumBtn9Popup();
}

void returnFromDrumNameEditor() {
  drumNameOpen = false;
  if (drumNameReturnTo == 1) {
    openDrumMapMenu(drumNameTargetMap);
  } else if (drumNameReturnTo == 2) {
    openDrumMapEdit(drumNameTargetMap, drumNameTargetNote);
  } else if (drumNameReturnTo == 3) {
    openDrumPatMenu(1, drumNameTargetNote, drumPatMode);
  } else {
    drawnKind = DK_NONE;
    initStepSeqScreen();
  }
}
bool handleDrumModals() {
  uint8_t s = activeSeq;
  const int NBTN = 16;
  const int E0 = 0;
  const int E1 = 1;
  const int E2 = 2;
  const int E3 = 3;
  const int E4 = 4;
  const int B8 = 8;
  const int B9 = 9;
  const int B10 = 10;
  const int B11 = 11;

  if (drumPatBusy) {
    if (drumPatMode == 0 && drumPatMenuOpen) {
      bool redraw = false;
      if (encValueChangeFlag[E0]) {
        encValueChangeFlag[E0] = false;
        drumPatSel = (uint8_t)enc_currentValue[E0];
        encLock();
        enc_currentValue[E4] = drumPatSel;
        enc_lastValue[E4] = drumPatSel;
        encUnlock();
        drumPatNeedReload = true;
        drumPatDebounceUntil = millis() + 150;
        redraw = true;
      }
      if (encValueChangeFlag[E4]) {
        encValueChangeFlag[E4] = false;
        drumPatSel = (uint8_t)enc_currentValue[E4];
        encLock();
        enc_currentValue[E0] = drumPatSel;
        enc_lastValue[E0] = drumPatSel;
        encUnlock();
        drumPatNeedReload = true;
        drumPatDebounceUntil = millis() + 150;
        redraw = true;
      }
      if (encValueChangeFlag[E1]) {
        encValueChangeFlag[E1] = false;
        drumPatBank = (uint8_t)enc_currentValue[E1];
        drumPatNeedReload = true;
        drumPatDebounceUntil = millis() + 150;
        redraw = true;
      }
      if (redraw) {
        if (drumPatSel < drumPatTop) {
          drumPatTop = drumPatSel;
        }
        if (drumPatSel >= drumPatTop + 7) {
          drumPatTop = drumPatSel - 6;
        }
        drawDrumPatMenuScreen(false);
      }
      if (trigger_flag[B8] || trigger_flag[BTN_CONFIRM]) {
        trigger_flag[B8] = 0;
        trigger_flag[BTN_CONFIRM] = 0;
        drumPatPostAction = 1;
      } else if (trigger_flag[B11]) {
        trigger_flag[B11] = 0;
        drumPatPostAction = 2;
      } else if (trigger_flag[BTN_SEQ_SET]) {
        trigger_flag[BTN_SEQ_SET] = 0;
        drumPatPostAction = 3;
      }
    }

    if (fsDone) {
      __dmb();
      fsDone = false;
      fsPending = false;
      drumPatBusy = false;
      uint8_t cmd = fsLastDoneCmd;

      if (cmd == FS_SAVE_DRUMPAT) {
        drumPatMenuOpen = false;
        const char* msg = (fsResult > 0) ? "User Pattern Saved!" : ((fsResult == -2) ? "Nur im Stop!" : "Flash Error!");
        showFeedback("Drumpattern", msg, (fsResult > 0) ? TFT_GREEN : TFT_RED);
      } else if (cmd == FS_LOAD_DRUMPAT) {
        uint8_t nSteps = seqStepsOf(seqPat[s][activePat[s]]);
        if (seqSel[s] >= nSteps) {
          seqSel[s] = nSteps - 1;
        }
        if (drumPatMode == 0 && drumPatMenuOpen) {
          if (drumPatPostAction == 2) {
            drumPatPostAction = 0;
            drumPatNeedReload = false;
            restoreDrumPatBackup(s);
            drumPatMenuOpen = false;
            openDrumHubMenu(drumHubSel);
          } else if (drumPatPostAction == 3) {
            drumPatPostAction = 0;
            drumPatNeedReload = false;
            restoreDrumPatBackup(s);
            drumPatMenuOpen = false;
            drawnKind = DK_NONE;
            initStepSeqScreen();
          } else if (drumPatPostAction == 1) {
            if (drumPatNeedReload) {
              if (drumPatBank == 0) {
                drumPatNeedReload = false;
                loadFixedDrumPreset(s, drumPatSel);
                drumPatPostAction = 0;
                drumPatHasBackup = false;
                drumPatMenuOpen = false;
                drawnKind = DK_NONE;
                initStepSeqScreen();
              } else if (fsCmd == FS_NONE) {
                drumPatNeedReload = false;
                startDrumPatFsCmd(FS_LOAD_DRUMPAT, s, drumPatSel);
              }
            } else {
              drumPatPostAction = 0;
              drumPatHasBackup = false;
              drumPatMenuOpen = false;
              drawnKind = DK_NONE;
              initStepSeqScreen();
            }
          } else if (drumPatNeedReload) {
            triggerDrumPatPreview(s);
          }
        } else {
          drumPatMenuOpen = false;
          drawnKind = DK_NONE;
          initStepSeqScreen();
        }
      }
    }
    return true;
  }

  if (drumNameOpen) {
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        int lastNS = -1;
        for (int i = drumNameMaxLen - 1; i >= 0; i--) {
          if (drumNameBuf[i] != ' ') {
            lastNS = i;
            break;
          }
        }
        if (drumNameKind == 1) {
          if (lastNS < 0) {
            snprintf(drumStore.maps[drumNameTargetMap - 1].name, DRUMMAP_NAME_LEN + 1,
                     "User %02u", (unsigned)drumNameTargetMap);
          } else {
            memcpy(drumStore.maps[drumNameTargetMap - 1].name, drumNameBuf, lastNS + 1);
            drumStore.maps[drumNameTargetMap - 1].name[lastNS + 1] = 0;
          }
          saveDrumMapsAsync();
        } else if (drumNameKind == 2) {
          if (lastNS < 0) {
            snprintf(drumPatIdx.names[drumNameTargetNote], DRUMPAT_NAME_LEN + 1,
                     "User %03u", (unsigned)(drumNameTargetNote + 1));
          } else {
            memcpy(drumPatIdx.names[drumNameTargetNote], drumNameBuf, lastNS + 1);
            drumPatIdx.names[drumNameTargetNote][lastNS + 1] = 0;
          }
          if (fsCmd == FS_NONE) {
            fsArgBank = 0;
            fsArgPatch = drumNameTargetNote;
            fsDone = false;
            __dmb();
            fsCmd = FS_RENAME_DRUMPAT;
          }
        } else {
          if (lastNS < 0) {
            drumStore.maps[drumNameTargetMap - 1].notes[drumNameTargetNote][0] = 0;
          } else {
            memcpy(drumStore.maps[drumNameTargetMap - 1].notes[drumNameTargetNote], drumNameBuf, lastNS + 1);
            drumStore.maps[drumNameTargetMap - 1].notes[drumNameTargetNote][lastNS + 1] = 0;
          }
          saveDrumMapsAsync();
        }
        returnFromDrumNameEditor();
      }
      return true;
    }

    for (int b = 0; b < NBTN; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < NBTN; k++) {
          trigger_flag[k] = 0;
        }
        returnFromDrumNameEditor();
        return true;
      }
    }

    bool redraw = false;
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      drumNamePos = (uint8_t)enc_currentValue[E4];
      drumSyncCharEncoders();
      redraw = true;
    }
    if (encValueChangeFlag[E0]) {
      encValueChangeFlag[E0] = false;
      drumNameBuf[drumNamePos] = 'A' + (char)enc_currentValue[E0];
      redraw = true;
    }
    if (encValueChangeFlag[E1]) {
      encValueChangeFlag[E1] = false;
      drumNameBuf[drumNamePos] = 'a' + (char)enc_currentValue[E1];
      redraw = true;
    }
    if (encValueChangeFlag[E2]) {
      encValueChangeFlag[E2] = false;
      drumNameBuf[drumNamePos] = '0' + (char)enc_currentValue[E2];
      redraw = true;
    }
    if (encValueChangeFlag[E3]) {
      encValueChangeFlag[E3] = false;
      drumNameBuf[drumNamePos] = DRUM_NAME_SPEC[enc_currentValue[E3]];
      redraw = true;
    }
    if (redraw) {
      drawDrumNameWindow(false);
    }
    return true;
  }

  if (drumTrnspOpen) {
    bool redraw = false;
    if (encValueChangeFlag[E0]) {
      encValueChangeFlag[E0] = false;
      drumTrnspTgtNote = (uint8_t)enc_currentValue[E0];
      encLock();
      enc_currentValue[E4] = drumTrnspTgtNote;
      enc_lastValue[E4] = drumTrnspTgtNote;
      encUnlock();
      redraw = true;
    }
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      drumTrnspTgtNote = (uint8_t)enc_currentValue[E4];
      encLock();
      enc_currentValue[E0] = drumTrnspTgtNote;
      enc_lastValue[E0] = drumTrnspTgtNote;
      encUnlock();
      redraw = true;
    }
    if (redraw) {
      drawDrumTransposeWindow();
    }
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        applyDrumTransposeRow(s, drumTrnspSrcNote, drumTrnspTgtNote);
        drumTrnspOpen = false;
        drawnKind = DK_NONE;
        initStepSeqScreen();
      }
      return true;
    }
    for (int b = 0; b < NBTN; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < NBTN; k++) {
          trigger_flag[k] = 0;
        }
        drumTrnspOpen = false;
        drawnKind = DK_NONE;
        initStepSeqScreen();
        return true;
      }
    }
    return true;
  }

  if (drumTrnspPatOpen) {
    bool redraw = false;
    if (encValueChangeFlag[E0]) {
      encValueChangeFlag[E0] = false;
      drumTrnspPatDelta = (int8_t)enc_currentValue[E0];
      encLock();
      enc_currentValue[E4] = drumTrnspPatDelta;
      enc_lastValue[E4] = drumTrnspPatDelta;
      encUnlock();
      redraw = true;
    }
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      drumTrnspPatDelta = (int8_t)enc_currentValue[E4];
      encLock();
      enc_currentValue[E0] = drumTrnspPatDelta;
      enc_lastValue[E0] = drumTrnspPatDelta;
      encUnlock();
      redraw = true;
    }
    if (redraw) {
      drawDrumTransPatWindow();
    }
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        applyDrumTransposePattern(s, drumTrnspPatDelta);
        drumTrnspPatOpen = false;
        drawnKind = DK_NONE;
        initStepSeqScreen();
      }
      return true;
    }
    for (int b = 0; b < NBTN; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < NBTN; k++) {
          trigger_flag[k] = 0;
        }
        drumTrnspPatOpen = false;
        drawnKind = DK_NONE;
        initStepSeqScreen();
        return true;
      }
    }
    return true;
  }
  if (drumBtn9Open) {
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      drumBtn9Sel = (uint8_t)enc_currentValue[E4];
      drawDrumBtn9Popup();
    }
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        drumBtn9Open = false;
        if (drumBtn9Sel == 0) {
          if (seqDrumMap[s] == 0) {
            showFeedback("Name Note", "GM Std is fixed! Load Map 02-20", TFT_RED);
          } else {
            uint8_t curNote = seqKeyIdxToNote(s, pianoKeyIdx[s]);
            startDrumNameEditor(0, seqDrumMap[s], curNote, 0);
          }
        } else if (drumBtn9Sel == 1) {
          startDrumTransposeRow();
        } else if (drumBtn9Sel == 2) {
          startDrumTransposePattern();
        } else {
          openDrumHubMenu(0);
        }
      }
      return true;
    }
    for (int b = 0; b < NBTN; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < NBTN; k++) {
          trigger_flag[k] = 0;
        }
        drumBtn9Open = false;
        drawnKind = DK_NONE;
        initStepSeqScreen();
        return true;
      }
    }
    return true;
  }

  if (drumHubOpen) {
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      drumHubSel = (uint8_t)enc_currentValue[E4];
      drawDrumHubScreen(false);
    }
    if (trigger_flag[B8] || trigger_flag[BTN_CONFIRM]) {
      trigger_flag[B8] = 0;
      trigger_flag[BTN_CONFIRM] = 0;
      drumHubOpen = false;
      switch (drumHubSel) {
        case 0:
          drumMapAction = 1;
          openDrumMapMenu((seqDrumMap[s] == 0) ? 1 : seqDrumMap[s]);
          break;
        case 1:
          drumMapAction = 0;
          openDrumMapMenu(seqDrumMap[s]);
          break;
        case 2:
          drumMapAction = 2;
          openDrumMapMenu((seqDrumMap[s] == 0) ? 1 : seqDrumMap[s]);
          break;
        case 3:
          openDrumPatMenu(1, drumPatSel, 2);
          break;
        case 4:
          openDrumPatMenu(drumPatBank, drumPatSel, 0);
          break;
        case 5:
          openDrumPatMenu(1, drumPatSel, 1);
          break;
      }
      return true;
    }
    if (trigger_flag[B11] || trigger_flag[BTN_SEQ_SET]) {
      trigger_flag[B11] = 0;
      trigger_flag[BTN_SEQ_SET] = 0;
      drumHubOpen = false;
      drawnKind = DK_NONE;
      initStepSeqScreen();
      return true;
    }
    return true;
  }

  if (drumMapMenuOpen) {
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      drumMapSel = (uint8_t)enc_currentValue[E4];
      if (drumMapSel < drumMapTop) {
        drumMapTop = drumMapSel;
      }
      if (drumMapSel >= drumMapTop + 8) {
        drumMapTop = drumMapSel - 7;
      }
      drawDrumMapMenuScreen(false);
    }
    bool execConfirm = trigger_flag[BTN_CONFIRM];
    if (execConfirm) {
      trigger_flag[BTN_CONFIRM] = 0;
    }
    if (trigger_flag[B8] || (execConfirm && drumMapAction == 0)) {
      trigger_flag[B8] = 0;
      seqDrumMap[s] = drumMapSel;
      drumMapMenuOpen = false;
      drawnKind = DK_NONE;
      initStepSeqScreen();
      return true;
    }
    if (trigger_flag[B9] || (execConfirm && drumMapAction == 1)) {
      trigger_flag[B9] = 0;
      if (drumMapSel == 0) {
        drumMapMenuOpen = false;
        showFeedback("Name Drummap", "GM Std is fixed!", TFT_RED);
      } else {
        startDrumNameEditor(1, drumMapSel, 0, 1);
      }
      return true;
    }
    if (trigger_flag[B10] || (execConfirm && drumMapAction == 2)) {
      trigger_flag[B10] = 0;
      if (drumMapSel == 0) {
        drumMapMenuOpen = false;
        showFeedback("Edit Drummap", "GM Std is fixed!", TFT_RED);
      } else {
        openDrumMapEdit(drumMapSel, seqKeyIdxToNote(s, pianoKeyIdx[s]));
      }
      return true;
    }
    if (trigger_flag[B11]) {
      trigger_flag[B11] = 0;
      drumMapMenuOpen = false;
      openDrumHubMenu(drumHubSel);
      return true;
    }
    if (trigger_flag[BTN_SEQ_SET]) {
      trigger_flag[BTN_SEQ_SET] = 0;
      drumMapMenuOpen = false;
      drawnKind = DK_NONE;
      initStepSeqScreen();
      return true;
    }
    return true;
  }

  if (drumMapEditOpen) {
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      drumMapEditNote = (uint8_t)enc_currentValue[E4];
      if (drumMapEditNote < drumMapEditTop) {
        drumMapEditTop = drumMapEditNote;
      }
      if (drumMapEditNote >= drumMapEditTop + 8) {
        drumMapEditTop = drumMapEditNote - 7;
      }
      drawDrumMapEditScreen(false);
    }
    if (trigger_flag[B8]) {
      trigger_flag[B8] = 0;
      drumStore.maps[drumMapEditMap - 1].notes[drumMapEditNote][0] = 0;
      saveDrumMapsAsync();
      drawDrumMapEditScreen(false);
      return true;
    }
    if (trigger_flag[B9]) {
      trigger_flag[B9] = 0;
      for (uint8_t n = 35; n <= 81; n++) {
        strncpy(drumStore.maps[drumMapEditMap - 1].notes[n], GM_DRUM_35_81[n - 35], DRUMMAP_NOTE_LEN);
        drumStore.maps[drumMapEditMap - 1].notes[n][DRUMMAP_NOTE_LEN] = 0;
      }
      saveDrumMapsAsync();
      drawDrumMapEditScreen(false);
      return true;
    }
    if (trigger_flag[B10] || trigger_flag[BTN_CONFIRM]) {
      trigger_flag[B10] = 0;
      trigger_flag[BTN_CONFIRM] = 0;
      startDrumNameEditor(0, drumMapEditMap, drumMapEditNote, 2);
      return true;
    }
    if (trigger_flag[B11]) {
      trigger_flag[B11] = 0;
      openDrumMapMenu(drumMapEditMap);
      return true;
    }
    if (trigger_flag[BTN_SEQ_SET]) {
      trigger_flag[BTN_SEQ_SET] = 0;
      drumMapEditOpen = false;
      drawnKind = DK_NONE;
      initStepSeqScreen();
      return true;
    }
    return true;
  }

  if (drumPatMenuOpen) {
    if (drumPatMode == 0 && drumPatNeedReload && drumPatBank == 1) {
      if ((int32_t)(millis() - drumPatDebounceUntil) >= 0 && fsCmd == FS_NONE) {
        drumPatNeedReload = false;
        startDrumPatFsCmd(FS_LOAD_DRUMPAT, s, drumPatSel);
        return true;
      }
    }

    bool redraw = false;
    if (encValueChangeFlag[E0]) {
      encValueChangeFlag[E0] = false;
      drumPatSel = (uint8_t)enc_currentValue[E0];
      encLock();
      enc_currentValue[E4] = drumPatSel;
      enc_lastValue[E4] = drumPatSel;
      encUnlock();
      redraw = true;
    }
    if (encValueChangeFlag[E4]) {
      encValueChangeFlag[E4] = false;
      drumPatSel = (uint8_t)enc_currentValue[E4];
      encLock();
      enc_currentValue[E0] = drumPatSel;
      enc_lastValue[E0] = drumPatSel;
      encUnlock();
      redraw = true;
    }
    if (encValueChangeFlag[E1]) {
      encValueChangeFlag[E1] = false;
      drumPatBank = (uint8_t)enc_currentValue[E1];
      redraw = true;
    }
    if (redraw) {
      if (drumPatSel < drumPatTop) {
        drumPatTop = drumPatSel;
      }
      if (drumPatSel >= drumPatTop + 7) {
        drumPatTop = drumPatSel - 6;
      }
      drawDrumPatMenuScreen(false);
      if (drumPatMode == 0) {
        triggerDrumPatPreview(s);
      }
    }

    bool execConfirm = trigger_flag[BTN_CONFIRM];
    if (execConfirm) {
      trigger_flag[BTN_CONFIRM] = 0;
    }

    if (drumPatMode == 0) {
      if (trigger_flag[B8] || execConfirm) {
        trigger_flag[B8] = 0;
        if (drumPatNeedReload) {
          if (drumPatBank == 0) {
            drumPatNeedReload = false;
            loadFixedDrumPreset(s, drumPatSel);
          } else if (fsCmd == FS_NONE) {
            drumPatNeedReload = false;
            drumPatPostAction = 1;
            startDrumPatFsCmd(FS_LOAD_DRUMPAT, s, drumPatSel);
            return true;
          }
        }
        drumPatHasBackup = false;
        drumPatMenuOpen = false;
        drawnKind = DK_NONE;
        initStepSeqScreen();
        return true;
      }
      if (trigger_flag[B9] || trigger_flag[B10]) {
        trigger_flag[B9] = 0;
        trigger_flag[B10] = 0;
        return true;
      }
      if (trigger_flag[B11]) {
        trigger_flag[B11] = 0;
        drumPatNeedReload = false;
        restoreDrumPatBackup(s);
        drumPatMenuOpen = false;
        openDrumHubMenu(drumHubSel);
        return true;
      }
      if (trigger_flag[BTN_SEQ_SET]) {
        trigger_flag[BTN_SEQ_SET] = 0;
        drumPatNeedReload = false;
        restoreDrumPatBackup(s);
        drumPatMenuOpen = false;
        drawnKind = DK_NONE;
        initStepSeqScreen();
        return true;
      }
      return true;
    }

    if (trigger_flag[B8]) {
      trigger_flag[B8] = 0;
      if (drumPatBank == 0) {
        loadFixedDrumPreset(s, drumPatSel);
        drumPatMenuOpen = false;
        drawnKind = DK_NONE;
        initStepSeqScreen();
      } else {
        startDrumPatFsCmd(FS_LOAD_DRUMPAT, s, drumPatSel);
      }
      return true;
    }
    if (trigger_flag[B9] || (execConfirm && drumPatMode == 1)) {
      trigger_flag[B9] = 0;
      if (drumPatBank == 0) {
        drumPatMenuOpen = false;
        showFeedback("Save Drumpat", "Bank A is fixed! Use Bank B", TFT_RED);
      } else {
        startDrumPatFsCmd(FS_SAVE_DRUMPAT, s, drumPatSel);
      }
      return true;
    }
    if (trigger_flag[B10] || (execConfirm && drumPatMode == 2)) {
      trigger_flag[B10] = 0;
      if (drumPatBank == 0) {
        drumPatMenuOpen = false;
        showFeedback("Name Drumpat", "Bank A is fixed! Use Bank B", TFT_RED);
      } else {
        drumPatMenuOpen = false;
        startDrumNameEditor(2, 1, drumPatSel, 3);
      }
      return true;
    }
    if (trigger_flag[B11]) {
      trigger_flag[B11] = 0;
      drumPatMenuOpen = false;
      openDrumHubMenu(drumHubSel);
      return true;
    }
    if (trigger_flag[BTN_SEQ_SET]) {
      trigger_flag[BTN_SEQ_SET] = 0;
      drumPatMenuOpen = false;
      drawnKind = DK_NONE;
      initStepSeqScreen();
      return true;
    }
    return true;
  }

  return false;
}
// ==================== STEP SEQUENCER INIT & LOOP ====================

void initStepSeqScreen() {
  seqDelConfirm = false;
  seqCopyMode = false;
  seqShiftMode = false;
  seqInitConfirm = false;
  drumBtn9Open = false;
  drumTrnspOpen = false;
  drumTrnspPatOpen = false;
  drumNameOpen = false;
  drumHubOpen = false;
  drumMapMenuOpen = false;
  drumMapEditOpen = false;
  drumPatMenuOpen = false;
  drumPatBusy = false;
  drumPatHasBackup = false;
  drumPatNeedReload = false;
  drumPatDebounceUntil = 0;
  drumPatPostAction = 0;

  if (seqSubPage == 1) {
    initSeqSetScreen();
    return;
  }
  if (seqSubPage == 2) {
    initSeqRouteScreen();
    return;
  }

  uint8_t mode = seqRoute[activeSeq].mode;
  bool isDrum = (mode == SEQ_MODE_DRUM);
  bool isGrid = (mode == SEQ_MODE_POLY || isDrum);
  DrawKind dk = isDrum ? DK_SEQ_DRUM : ((mode == SEQ_MODE_POLY) ? DK_SEQ_PIANO : DK_SEQ);
  bool fresh = prepareScreen(dk);
  drawHeaderPatch(fresh);

  if (fresh) {
    if (isGrid) {
      int gridX = isDrum ? DRUM_GRID_X : PIANO_GRID_X;
      tft.drawRect(PIANO_FRAME_X, PIANO_FRAME_Y, PIANO_FRAME_W, PIANO_FRAME_H, thMap(TFT_BLUE));
      tft.drawFastVLine(gridX - 1, PIANO_FRAME_Y + 1,
                        PIANO_ROWS_Y + PIANO_VIS_ROWS * PIANO_ROW_H - PIANO_FRAME_Y - 1, thMap(TFT_BLUE));
      tft.drawFastHLine(PIANO_FRAME_X + 1, PIANO_ROWS_Y + PIANO_VIS_ROWS * PIANO_ROW_H,
                        PIANO_FRAME_W - 2, thMap(TFT_BLUE));
    } else {
      tft.drawRect(SEQ_FRAME_X, SEQ_FRAME_Y, SEQ_FRAME_W, SEQ_FRAME_H, thMap(TFT_BLUE));
    }
    drawGridFrame();
  }

  seqLightShown = -2;
  seqPageBoxShown = 0xFFFF;
  for (int i = 0; i < SEQ_PAGE_STEPS; i++) {
    seqBarKey[i] = 0xFFFFFFFFUL;
  }
  for (int i = 0; i < PIANO_VIS_ROWS; i++) {
    pianoRowKey[i] = 0xFFFFFFFFUL;
  }

  seqLastPoll = 0;
  seqLoadEncoders();
  if (isGrid) {
    updatePolyGrid();
  } else {
    updateSeqBars();
  }
  updateSeqLights();
  updateSeqPageBox();
  updateSeqInfo();
}

void handleSeqScreen() {
  uint8_t s = activeSeq;
  const int NBTN = 16;
  const int E0 = 0;
  const int E1 = 1;
  const int E2 = 2;
  const int E3 = 3;
  const int E4 = 4;

  if (seqSubPage == 0 && handleDrumModals()) {
    return;
  }

  if (!seqDelConfirm && !seqCopyMode && !seqShiftMode && !seqInitConfirm && trigger_flag[BTN_SEQ_SET]) {
    trigger_flag[BTN_SEQ_SET] = 0;
    seqSubPage = (seqSubPage + 1) % 3;
    initStepSeqScreen();
    return;
  }

  if (seqSubPage == 1) {
    handleSeqSetScreen();
    return;
  }
  if (seqSubPage == 2) {
    menuHandle(seqRouteMenu, SEQ_ROUTE_COUNT, seqRouteMS);
    return;
  }

  uint8_t p = activePat[s];
  SeqPattern& pat = seqPat[s][p];
  uint8_t mode = seqRoute[s].mode;
  bool isPoly = (mode == SEQ_MODE_POLY);
  bool isDrum = (mode == SEQ_MODE_DRUM);
  bool isGrid = (isPoly || isDrum);
  bool key = (mode != SEQ_MODE_CC);
  bool dirty = false;

  if (seqDelConfirm) {
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        seqDelConfirm = false;
        seqFlush(s);
        seqDeleteNotes(s, p);
        seqLoadEncoders();
        showFeedback("Pattern", "Notes Deleted!", TFT_GREEN);
      }
      return;
    }
    for (int b = 0; b < NBTN; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < NBTN; k++) {
          trigger_flag[k] = 0;
        }
        seqDelConfirm = false;
        showFeedback("Pattern", "Cancelled", TFT_RED);
        return;
      }
    }
    return;
  }

  if (trigger_flag[BTN_SEQ_CLEAR]) {
    trigger_flag[BTN_SEQ_CLEAR] = 0;
    for (int i = 0; i < NBTN; i++) {
      trigger_flag[i] = 0;
    }
    seqDelConfirm = true;
    confirmWaitUntil = millis() + 500;
    drawSeqDelWindow();
    return;
  }

  if (trigger_flag[BTN_SEQ_MUTE]) {
    trigger_flag[BTN_SEQ_MUTE] = 0;
    if (isGrid) {
      seqClampView(s);
      uint8_t note = seqKeyIdxToNote(s, pianoKeyIdx[s]);
      uint8_t st = seqSel[s];
      bool sc = seqUseScale(s);
      bool removed = false;
      for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
        if (pat.polyVel[st][v] == 0) {
          continue;
        }
        uint8_t vn = sc ? quantizeScaleDown(pat.polyNote[st][v]) : pat.polyNote[st][v];
        if (vn == note) {
          pat.polyVel[st][v] = 0;
          removed = true;
        }
      }
      if (!removed) {
        for (uint8_t v = 0; v < SEQ_POLY_VOICES; v++) {
          if (pat.polyVel[st][v] == 0) {
            pat.polyNote[st][v] = note;
            pat.polyVel[st][v] = pianoDefVel[s];
            pat.polyAttr[st][v] = polyPackAttr(isDrum ? 1 : pianoDefGate[s],
                                               isDrum ? 0 : pianoDefGateMod[s],
                                               pianoDefRat[s]);
            break;
          }
        }
      }
      polySyncEditEncoders(false);
      dirty = true;
    } else {
      pat.mute[seqSel[s]] = !pat.mute[seqSel[s]];
      dirty = true;
    }
  }

  if (trigger_flag[BTN_SEQ_GATEMOD]) {
    trigger_flag[BTN_SEQ_GATEMOD] = 0;
    if (isDrum) {
      startDrumBtn9Popup();
      return;
    } else if (isPoly) {
      seqClampView(s);
      int8_t slot = polyFindNoteSlot(s, pat, seqSel[s], seqKeyIdxToNote(s, pianoKeyIdx[s]));
      if (slot >= 0) {
        uint8_t gm = (polyGetGateMod(pat.polyAttr[seqSel[s]][slot]) + 1) % 3;
        polySetGateMod(pat.polyAttr[seqSel[s]][slot], gm);
        pianoDefGateMod[s] = gm;
      } else {
        pianoDefGateMod[s] = (pianoDefGateMod[s] + 1) % 3;
      }
      dirty = true;
    } else if (key) {
      pat.gateMod[seqSel[s]] = (pat.gateMod[seqSel[s]] + 1) % 3;
      dirty = true;
    }
  }

  if (trigger_flag[BTN_SEQ_STEPS]) {
    trigger_flag[BTN_SEQ_STEPS] = 0;
    pat.stepsIdx = (pat.stepsIdx + 1) % 4;
    uint8_t nSteps = seqStepsOf(pat);
    if (seqSel[s] >= nSteps) {
      seqSel[s] = nSteps - 1;
    }
    seqLoadEncoders();
    dirty = true;
  }

  if (trigger_flag[BTN_SEQ_DIR]) {
    trigger_flag[BTN_SEQ_DIR] = 0;
    pat.dir = (pat.dir + 1) % 4;
    seqDirSign[s] = 1;
    dirty = true;
  }

  if (trigger_flag[BTN_SEQ_PAT_NXT] || trigger_flag[BTN_SEQ_PAT_PRV]) {
    int8_t stepDir = trigger_flag[BTN_SEQ_PAT_NXT] ? 1 : -1;
    trigger_flag[BTN_SEQ_PAT_NXT] = 0;
    trigger_flag[BTN_SEQ_PAT_PRV] = 0;
    if (seqIsClockActive()) {
      uint8_t baseP = (pendingPat[s] >= 0) ? (uint8_t)pendingPat[s] : activePat[s];
      uint8_t nxtP = (uint8_t)((baseP + SEQ_PATTERNS + stepDir) % SEQ_PATTERNS);
      pendingPat[s] = (nxtP == activePat[s]) ? -1 : (int8_t)nxtP;
    } else {
      pendingPat[s] = -1;
      activePat[s] = (uint8_t)((activePat[s] + SEQ_PATTERNS + stepDir) % SEQ_PATTERNS);
      seqLoadEncoders();
    }
    dirty = true;
  }

  if (trigger_flag[BTN_SEQ_REC]) {
    trigger_flag[BTN_SEQ_REC] = 0;
    bool wasRec = (seqRecMode[s] == 1);

    // Falls Rec gerade verlassen wird: eventuell noch gehaltene Thru-Noten sauber beenden
    if (wasRec) {
      const OutRoute& r = seqRoute[s];
      if (r.target == TGT_USB || r.target == TGT_HW) {
        if (recActive[s]) {
          uint8_t outNote = (mode == SEQ_MODE_DRUM) ? recNote[s] : quantizeScaleDown(recNote[s]);
          seqSendNote(r.target, r.ch, outNote, 0, false);
        }
        for (uint8_t rv = 0; rv < SEQ_POLY_VOICES; rv++) {
          if (polyRec[s][rv].active) {
            uint8_t outNote = (mode == SEQ_MODE_DRUM) ? polyRec[s][rv].note : quantizeScaleDown(polyRec[s][rv].note);
            seqSendNote(r.target, r.ch, outNote, 0, false);
          }
        }
      }
    }

    if (isDrum) {
      seqRecMode[s] = (seqRecMode[s] == 1) ? 0 : 1;
      seqTranspose[s] = 0;
    } else {
      // Neue Schaltreihenfolge: 0 (Off/Play) -> 2 (Trans) -> 1 (Rec) -> 0 (Off/Play)
      if (seqRecMode[s] == 0) {
        seqRecMode[s] = 2;
      } else if (seqRecMode[s] == 2) {
        seqRecMode[s] = 1;
      } else {
        seqRecMode[s] = 0;
      }
      if (seqRecMode[s] != 2) {
        seqTranspose[s] = 0;
      }
    }
    seqClearRecState(s);

    // Wenn ein Sequencer auf Rec geht: alle anderen Sequencer aus Rec UND Trans in normalen Play-Modus (0) schalten
    if (seqRecMode[s] == 1) {
      for (uint8_t k = 0; k < SEQ_COUNT; k++) {
        if (k != s && seqRecMode[k] != 0) {
          seqRecMode[k] = 0;
          seqTranspose[k] = 0;
          seqClearRecState(k);
        }
      }
    }
    dirty = true;
  }



  if (encValueChangeFlag[E4]) {
    encValueChangeFlag[E4] = false;
    seqSel[s] = (uint8_t)enc_currentValue[E4];
    if (isGrid) {
      polySyncEditEncoders(false);
      seqSnap = seqStepSnap();
    } else {
      seqLoadEncoders();
    }
    dirty = true;
  }

  if (encValueChangeFlag[E0]) {
    encValueChangeFlag[E0] = false;
    if (isGrid) {
      pianoKeyIdx[s] = (uint8_t)enc_currentValue[E0];
      seqClampView(s);
      polySyncEditEncoders(false);
      seqSnap = seqStepSnap();
      dirty = true;
    } else {
      if (key && scaleType != 0 && scaleType != 5) {
        pat.val[seqSel[s]] = scaleIdxToNote((uint8_t)enc_currentValue[E0]);
      } else {
        pat.val[seqSel[s]] = (uint8_t)enc_currentValue[E0];
      }
      dirty = true;
    }
  }

  if (encValueChangeFlag[E1]) {
    encValueChangeFlag[E1] = false;
    if (isPoly) {
      uint8_t g = (uint8_t)enc_currentValue[E1];
      pianoDefGate[s] = g;
      int8_t slot = polyFindNoteSlot(s, pat, seqSel[s], seqKeyIdxToNote(s, pianoKeyIdx[s]));
      if (slot >= 0) {
        polySetGate(pat.polyAttr[seqSel[s]][slot], g);
      }
      dirty = true;
    } else if (!isDrum && key) {
      pat.gate[seqSel[s]] = enc_currentValue[E1];
      dirty = true;
    }
  }

  if (encValueChangeFlag[E2]) {
    encValueChangeFlag[E2] = false;
    if (isGrid) {
      uint8_t vel = (uint8_t)enc_currentValue[E2];
      pianoDefVel[s] = vel;
      int8_t slot = polyFindNoteSlot(s, pat, seqSel[s], seqKeyIdxToNote(s, pianoKeyIdx[s]));
      if (slot >= 0) {
        pat.polyVel[seqSel[s]][slot] = vel;
      }
      dirty = true;
    } else if (key) {
      pat.vel[seqSel[s]] = enc_currentValue[E2];
      dirty = true;
    }
  }

  if (encValueChangeFlag[E3]) {
    encValueChangeFlag[E3] = false;
    if (isGrid) {
      uint8_t rn = (uint8_t)enc_currentValue[E3];
      pianoDefRat[s] = rn;
      int8_t slot = polyFindNoteSlot(s, pat, seqSel[s], seqKeyIdxToNote(s, pianoKeyIdx[s]));
      if (slot >= 0) {
        polySetRatN(pat.polyAttr[seqSel[s]][slot], rn);
      }
      dirty = true;
    } else if (key) {
      pat.ratN[seqSel[s]] = enc_currentValue[E3];
      dirty = true;
    }
  }

  if (dirty) {
    if (isGrid) {
      updatePolyGrid();
    } else {
      updateSeqBars();
    }
    updateSeqInfo();
  }
  updateSeqLights();
  updateSeqPageBox();

  uint32_t now = millis();
  if (now - seqLastPoll >= 100) {
    seqLastPoll = now;
    if (isGrid) {
      updatePolyGrid();
    } else {
      updateSeqBars();
    }
    updateSeqInfo();
    if (seqStepSnap() != seqSnap) {
      seqLoadEncoders();
    }
  }
}
 
// ==================== LFO SCREEN ====================

#define WAVE_BOX_X 135
#define WAVE_BOX_Y 25
#define WAVE_BOX_W 180
#define WAVE_BOX_H 106
#define PHASE_BAR_X 135
#define PHASE_BAR_Y 134
#define PHASE_BAR_W 180
#define PHASE_BAR_H 11


void setLFONavEncoder() {
  const int E4 = 4;
  encLock();
  enc_minValue[E4] = 0;
  enc_maxValue[E4] = LFO_MENU_COUNT - 1;
  enc_currentValue[E4] = lfoSelectedItem;
  enc_lastValue[E4] = lfoSelectedItem;
  enc_stepOnly[E4] = true;
  encUnlock();
}
void updateEncoderRanges() {
  const int E0 = 0;
  encLock();
  if (LFO_Sync[activeLFO] == 0) {
    enc_minValue[E0] = 0;
    enc_maxValue[E0] = 14;
    enc_currentValue[E0] = LFO_Div[activeLFO];
    enc_stepOnly[E0] = true;
  } else {
    enc_minValue[E0] = 1;
    enc_maxValue[E0] = 6000;
    enc_currentValue[E0] = (int)(LFO_Freq[activeLFO] * 100.0f + 0.5f);
    enc_stepOnly[E0] = false;
  }
  enc_lastValue[E0] = enc_currentValue[E0];

  for (int i = 1; i <= 3; i++) {
    enc_minValue[i] = 0;
    enc_maxValue[i] = 4095;
  }
  encUnlock();
}

void updateLFOPhaseDot(bool force) {
  uint32_t now = millis();
  if (!force && (now - lfoLastPhaseMs) < 25) {
    return;
  }
  lfoLastPhaseMs = now;

  uint32_t ph = phase[activeLFO];
  int px = PHASE_BAR_X + 5 + (int)(((uint64_t)(ph >> 16) * (PHASE_BAR_W - 10)) >> 16);
  if (!force && px == lfoLastPhaseX) {
    return;
  }
  lfoLastPhaseX = px;

  tft.fillRect(PHASE_BAR_X + 1, PHASE_BAR_Y + 1, PHASE_BAR_W - 2, PHASE_BAR_H - 2, thBg());
  tft.fillCircle(px, PHASE_BAR_Y + PHASE_BAR_H / 2, 3, thMap(TFT_RED));
}

int waveY(float v, float ampVis) {
  float c = (v - 0.5f) * ampVis + 0.5f;
  return WAVE_BOX_Y + WAVE_BOX_H - 2 - (int)(c * (WAVE_BOX_H - 4));
}

void drawWaveform() {
  const int boxX = WAVE_BOX_X;
  const int boxY = WAVE_BOX_Y;
  const int boxW = WAVE_BOX_W;
  const int boxH = WAVE_BOX_H;

  tft.fillRect(boxX, boxY, boxW, boxH, thBg());
  tft.drawRect(boxX, boxY, boxW, boxH, thMap(TFT_BLUE));

  uint16_t waveColor = thMap(TFT_CYAN);
  int waveType = LFO_Wave[activeLFO];
  float ampVis = 0.2f + 0.8f * (LFO_Amp[activeLFO] / 4095.0f);

  int prevY = 0;
  for (int x = 1; x < boxW - 1; x++) {
    float ph = (float)(x - 1) / (boxW - 3);
    float value = 0;

    switch (waveType) {
      case 0:
        value = (ph < 0.5f) ? 1.0f : 0.0f;
        break;
      case 1:
        value = (ph < 0.5f) ? (ph * 2.0f) : (2.0f - ph * 2.0f);
        break;
      case 2:
        value = (sin(ph * 2.0f * PI) + 1.0f) * 0.5f;
        break;
      case 3:
        value = ph;
        break;
      case 4:
        value = 1.0f - ph;
        break;
      case 5: {
        uint32_t step = (uint32_t)((x - 1) / 10);
        uint32_t h = (step + 1) * 2654435761u;
        value = ((h >> 16) & 0xFF) / 255.0f;
        break;
      }
    }

    int y = waveY(value, ampVis);

    if (x == 1) {
      tft.drawPixel(boxX + x, y, waveColor);
    } else if (waveType == 0 || waveType == 5) {
      if (y != prevY) {
        int y0 = (y < prevY) ? y : prevY;
        int len = abs(y - prevY) + 1;
        tft.drawFastVLine(boxX + x, y0, len, waveColor);
      }
      tft.drawPixel(boxX + x, y, waveColor);
    } else {
      tft.drawLine(boxX + x - 1, prevY, boxX + x, y, waveColor);
    }
    prevY = y;
  }

  float offsetNorm = LFO_Offset[activeLFO] / 4095.0f;
  int offsetY = boxY + boxH - 2 - (int)(offsetNorm * (boxH - 4));
  uint16_t offCol = thMap(TFT_ORANGE);
  for (int x = boxX + 2; x < boxX + boxW - 2; x += 4) {
    tft.drawPixel(x, offsetY, offCol);
  }

  float phaseNorm = LFO_PhaseStart[activeLFO] / 4095.0f;
  int phaseX = boxX + 2 + (int)(phaseNorm * (boxW - 4));
  uint16_t phCol = thMap(TFT_GREEN);
  for (int y = boxY + 2; y < boxY + boxH - 2; y += 4) {
    tft.drawPixel(phaseX, y, phCol);
  }
}

void updateLFOFields() {
  const int BLEN = 40;
  char b[BLEN];
  uint8_t a = activeLFO;

  drawHeaderPatch(false);
  snprintf(b, sizeof(b), "LFO %02u", (unsigned)(a + 1));
  drawField(F_TITLE, 5, 25, 125, 26, 4, TFT_YELLOW, b);

  snprintf(b, sizeof(b), "Wave: %s", LFO_WAVES[LFO_Wave[a]]);
  drawField(F_WAVE, 5, 55, 125, 16, 2, TFT_CYAN, b);

  drawField(F_OUTL, 5, 75, 125, 16, 2, TFT_YELLOW, "Out:");
  describeOut(b, sizeof(b), lfoRoute[a]);
  drawField(F_OUTV, 5, 93, 125, 16, 2, TFT_GREEN, b);

  uint8_t st0 = (lfoSelectedItem == SEL_SYNC) ? (lfoEditMode ? 2 : 1) : 0;
  uint8_t st1 = (lfoSelectedItem == SEL_TRIGGER) ? (lfoEditMode ? 2 : 1) : 0;
  drawRow(0, 152, 5, 85, "Sync:", LFO_SYNC_TEXT[LFO_Sync[a]], st0);
  drawRow(1, 172, 5, 85, "Trigger:", LFO_RETRIGGERS[LFO_Retrigger[a]], st1);

  if (LFO_Sync[a] == 0) {
    snprintf(b, sizeof(b), "Div: %s%s", ClockDiv[LFO_Div[a]], ClockDivExt[LFO_DivExt[a]]);
  } else {
    int hz = (int)(LFO_Freq[a] * 100.0f + 0.5f);
    if (hz >= 1000) {
      snprintf(b, sizeof(b), "Div: %d.%dHz", hz / 100, (hz % 100) / 10);
    } else {
      snprintf(b, sizeof(b), "Div: %d.%02d", hz / 100, hz % 100);
    }
  }
  drawGridCell(0, 0, TFT_YELLOW, b);
  snprintf(b, sizeof(b), "Offs: %02u", (unsigned)LFO_Offset[a]);
  drawGridCell(0, 1, TFT_YELLOW, b);
  snprintf(b, sizeof(b), "Phs: %02u", (unsigned)LFO_PhaseStart[a]);
  drawGridCell(0, 2, TFT_YELLOW, b);
  snprintf(b, sizeof(b), "Amp: %02u", (unsigned)LFO_Amp[a]);
  drawGridCell(0, 3, TFT_YELLOW, b);

  drawGridCell(1, 0, TFT_CYAN, "trpl/dot");
  drawGridCell(1, 1, TFT_CYAN, "Wave");
  drawGridCell(1, 2, TFT_DARKGREY, "-");
  drawGridCell(1, 3, TFT_DARKGREY, "-");
}

bool handleLFOEdit() {
  const int E4 = 4;
  switch (lfoSelectedItem) {
    case SEL_SYNC:
      if (LFO_Sync[activeLFO] != (bool)enc_currentValue[E4]) {
        LFO_Sync[activeLFO] = enc_currentValue[E4];
        updateEncoderRanges();
        return true;
      }
      break;
    case SEL_TRIGGER:
      if (LFO_Retrigger[activeLFO] != enc_currentValue[E4]) {
        LFO_Retrigger[activeLFO] = enc_currentValue[E4];
        lfoLastSeqCnt[activeLFO] = 0;
        return true;
      }
      break;
  }
  return false;
}

void initLfoRouteScreen() {
  uint8_t a = activeLFO;
  bindLfoRouteMenu(a);
  const int TLEN = 32;
  char title[TLEN];
  snprintf(title, sizeof(title), "LFO %02u - Routing", (unsigned)(a + 1));
  menuInitKind(lfoRouteMenu, LFO_ROUTE_COUNT, lfoRouteMS, title, DK_LFO_ROUTE);
}

void initLFOScreen() {
  if (lfoSubPage) {
    initLfoRouteScreen();
    return;
  }
  bool fresh = prepareScreen(DK_LFO);
  drawHeaderPatch(fresh);
  if (fresh) {
    drawGridFrame();
  }
  lfoSelectedItem = 0;
  lfoEditMode = false;

  const int E1 = 1;
  const int E2 = 2;
  const int E3 = 3;
  updateEncoderRanges();
  encLock();
  enc_currentValue[E1] = LFO_Offset[activeLFO];
  enc_currentValue[E2] = LFO_PhaseStart[activeLFO];
  enc_currentValue[E3] = LFO_Amp[activeLFO];
  for (int i = 0; i < ENCODER_Count; i++) {
    enc_lastValue[i] = enc_currentValue[i];
  }
  encUnlock();
  setLFONavEncoder();

  drawWaveform();
  tft.drawRect(PHASE_BAR_X, PHASE_BAR_Y, PHASE_BAR_W, PHASE_BAR_H, thMap(TFT_BLUE));
  updateLFOPhaseDot(true);
  updateLFOFields();
}

void handleLFOScreen() {
  const int B8 = 8;
  const int B9 = 9;
  const int B12 = 12;
  const int B15 = 15;
  const int E0 = 0;
  const int E1 = 1;
  const int E2 = 2;
  const int E3 = 3;
  const int E4 = 4;

  if (trigger_flag[B15]) {
    trigger_flag[B15] = 0;
    lfoSubPage = !lfoSubPage;
    initLFOScreen();
    return;
  }

  if (lfoSubPage) {
    menuHandle(lfoRouteMenu, LFO_ROUTE_COUNT, lfoRouteMS);
    return;
  }

  bool changed = false;
  bool wave = false;

  if (trigger_flag[B8]) {
    LFO_DivExt[activeLFO]++;
    if (LFO_DivExt[activeLFO] > 2) {
      LFO_DivExt[activeLFO] = 0;
    }
    changed = true;
    trigger_flag[B8] = 0;
  }

  if (trigger_flag[B9]) {
    LFO_Wave[activeLFO]++;
    if (LFO_Wave[activeLFO] > 5) {
      LFO_Wave[activeLFO] = 0;
    }
    wave = true;
    changed = true;
    trigger_flag[B9] = 0;
  }

  if (trigger_flag[B12]) {
    lfoEditMode = !lfoEditMode;

    if (lfoEditMode) {
      encLock();
      switch (lfoSelectedItem) {
        case SEL_SYNC:
          enc_minValue[E4] = 0;
          enc_maxValue[E4] = 1;
          enc_currentValue[E4] = LFO_Sync[activeLFO];
          break;
        case SEL_TRIGGER:
          enc_minValue[E4] = 0;
          enc_maxValue[E4] = 3 + SEQ_COUNT;
          enc_currentValue[E4] = LFO_Retrigger[activeLFO];
          break;
      }
      enc_lastValue[E4] = enc_currentValue[E4];
      enc_stepOnly[E4] = true;
      encUnlock();
    } else {
      setLFONavEncoder();
    }
    encValueChangeFlag[E4] = false;
    changed = true;
    trigger_flag[B12] = 0;
  }

  if (encValueChangeFlag[E4]) {
    if (!lfoEditMode) {
      lfoSelectedItem = enc_currentValue[E4];
      changed = true;
    } else {
      if (handleLFOEdit()) {
        changed = true;
      }
    }
    encValueChangeFlag[E4] = false;
  }

  if (encValueChangeFlag[E0]) {
    if (LFO_Sync[activeLFO] == 0) {
      LFO_Div[activeLFO] = enc_currentValue[E0];
    } else {
      LFO_Freq[activeLFO] = enc_currentValue[E0] / 100.0f;
    }
    changed = true;
    encValueChangeFlag[E0] = false;
  }

  if (encValueChangeFlag[E1]) {
    LFO_Offset[activeLFO] = enc_currentValue[E1];
    wave = true;
    changed = true;
    encValueChangeFlag[E1] = false;
  }

  if (encValueChangeFlag[E2]) {
    LFO_PhaseStart[activeLFO] = enc_currentValue[E2];
    wave = true;
    changed = true;
    encValueChangeFlag[E2] = false;
  }

  if (encValueChangeFlag[E3]) {
    LFO_Amp[activeLFO] = enc_currentValue[E3];
    wave = true;
    changed = true;
    encValueChangeFlag[E3] = false;
  }

  if (wave) {
    drawWaveform();
  }
  if (changed) {
    updateLFOFields();
  }
  drawHeaderPatch(false);
  updateLFOPhaseDot(false);
}
// ==================== ADSR SCREEN ====================

#define ADSR_BOX_X 5
#define ADSR_BOX_Y 66
#define ADSR_BOX_W 310
#define ADSR_BOX_H 122

void drawADSRGraph() {
  uint8_t a = activeADSR;
  const int P0 = 0;
  const int P1 = 1;
  const int P2 = 2;
  const int P3 = 3;
  tft.fillRect(ADSR_BOX_X, ADSR_BOX_Y, ADSR_BOX_W, ADSR_BOX_H, thBg());
  tft.drawRect(ADSR_BOX_X, ADSR_BOX_Y, ADSR_BOX_W, ADSR_BOX_H, thMap(TFT_BLUE));

  bool isExp = (adsrCurve[a] == 0);
  float wa = 10.0f + adsrP[a][P0];
  float wd = 10.0f + adsrP[a][P1];
  float ws = 60.0f;
  float wr = 10.0f + adsrP[a][P3];
  float total = wa + wd + ws + wr;

  float sl = adsrP[a][P2] / 127.0f;
  if (isExp) {
    sl = sqrtf(sl);
  }

  const int innerW = ADSR_BOX_W - 6;
  const int x0 = ADSR_BOX_X + 3;
  const int bottom = ADSR_BOX_Y + ADSR_BOX_H - 4;
  const int plotH = ADSR_BOX_H - 8;
  uint16_t curveCol = thMap(TFT_CYAN);

  int prevY = bottom;
  for (int x = 0; x <= innerW; x++) {
    float pos = (float)x / innerW * total;
    float lvl;
    if (pos < wa) {
      lvl = pos / wa;
    } else if (pos < wa + wd) {
      lvl = 1.0f - ((pos - wa) / wd) * (1.0f - sl);
    } else if (pos < wa + wd + ws) {
      lvl = sl;
    } else {
      lvl = sl * (1.0f - (pos - wa - wd - ws) / wr);
      if (lvl < 0) {
        lvl = 0;
      }
    }
    float out = isExp ? lvl * lvl : lvl;
    int y = bottom - (int)(out * plotH);
    if (x > 0) {
      tft.drawLine(x0 + x - 1, prevY, x0 + x, y, curveCol);
    }
    prevY = y;
  }

  int xA = x0 + (int)(wa / total * innerW);
  int xD = x0 + (int)((wa + wd) / total * innerW);
  int xS = x0 + (int)((wa + wd + ws) / total * innerW);
  int xR = x0 + innerW;
  float susOut = isExp ? sl * sl : sl;
  int ySus = bottom - (int)(susOut * plotH);
  uint16_t dotCol = thMap(TFT_ORANGE);
  tft.fillCircle(xA, bottom - plotH, 3, dotCol);
  tft.fillCircle(xD, ySus, 3, dotCol);
  tft.fillCircle(xS, ySus, 3, dotCol);
  tft.fillCircle(xR, bottom, 3, dotCol);
}

void updateADSRFields() {
  uint8_t a = activeADSR;
  const int BLEN = 32;
  const int P0 = 0;
  const int P1 = 1;
  const int P2 = 2;
  const int P3 = 3;
  char b[BLEN];

  drawHeaderPatch(false);
  snprintf(b, sizeof(b), "ADSR %02u", (unsigned)(a + 1));
  drawField(F_TITLE, 5, 25, 120, 26, 4, TFT_YELLOW, b);

  drawField(F_INL, 130, 25, 32, 16, 2, TFT_YELLOW, "In:");
  describeIn(b, sizeof(b), adsrIn[a]);
  drawField(F_INV, 165, 25, 150, 16, 2, TFT_GREEN, b);
  drawField(F_OUTL, 130, 44, 32, 16, 2, TFT_YELLOW, "Out:");
  describeOut(b, sizeof(b), adsrRoute[a]);
  drawField(F_OUTV, 165, 44, 150, 16, 2, TFT_GREEN, b);

  snprintf(b, sizeof(b), "A: %02u", (unsigned)adsrP[a][P0]);
  drawGridCell(0, 0, TFT_YELLOW, b);
  snprintf(b, sizeof(b), "D: %02u", (unsigned)adsrP[a][P1]);
  drawGridCell(0, 1, TFT_YELLOW, b);
  snprintf(b, sizeof(b), "S: %02u", (unsigned)adsrP[a][P2]);
  drawGridCell(0, 2, TFT_YELLOW, b);
  snprintf(b, sizeof(b), "R: %02u", (unsigned)adsrP[a][P3]);
  drawGridCell(0, 3, TFT_YELLOW, b);

  snprintf(b, sizeof(b), "Curve: %s", ADSR_CURVE_TEXT[adsrCurve[a]]);
  drawGridCell(1, 0, TFT_CYAN, b);
  snprintf(b, sizeof(b), "Spd: %s", ADSR_SPEED_TEXT[adsrSpeed[a]]);
  drawGridCell(1, 1, TFT_CYAN, b);
  drawGridCell(1, 2, TFT_DARKGREY, "-");
  drawGridCell(1, 3, TFT_DARKGREY, "-");
}

void initAdsrRouteScreen() {
  uint8_t a = activeADSR;
  bindAdsrRouteMenu(a);
  const int TLEN = 32;
  char title[TLEN];
  snprintf(title, sizeof(title), "ADSR %02u - Routing", (unsigned)(a + 1));
  menuInitKind(adsrRouteMenu, ADSR_ROUTE_COUNT, adsrRouteMS, title, DK_ADSR_ROUTE);
}

void initADSRScreen() {
  if (adsrSubPage) {
    initAdsrRouteScreen();
    return;
  }
  bool fresh = prepareScreen(DK_ADSR);
  drawHeaderPatch(fresh);
  if (fresh) {
    drawGridFrame();
  }
  encLock();
  for (int k = 0; k < 4; k++) {
    enc_minValue[k] = 0;
    enc_maxValue[k] = 127;
    enc_currentValue[k] = adsrP[activeADSR][k];
    enc_lastValue[k] = enc_currentValue[k];
    enc_stepOnly[k] = false;
  }
  encUnlock();
  drawADSRGraph();
  updateADSRFields();
}

void handleADSRScreen() {
  const int B8 = 8;
  const int B9 = 9;
  const int B15 = 15;
  if (trigger_flag[B15]) {
    trigger_flag[B15] = 0;
    adsrSubPage = !adsrSubPage;
    initADSRScreen();
    return;
  }

  if (adsrSubPage) {
    menuHandle(adsrRouteMenu, ADSR_ROUTE_COUNT, adsrRouteMS);
    return;
  }

  bool changed = false;
  uint8_t a = activeADSR;

  if (trigger_flag[B8]) {
    trigger_flag[B8] = 0;
    adsrCurve[a] = !adsrCurve[a];
    adsrRecalc(a);
    changed = true;
  }
  if (trigger_flag[B9]) {
    trigger_flag[B9] = 0;
    adsrSpeed[a] = !adsrSpeed[a];
    adsrRecalc(a);
    changed = true;
  }

  for (int k = 0; k < 4; k++) {
    if (encValueChangeFlag[k]) {
      encValueChangeFlag[k] = false;
      adsrP[a][k] = enc_currentValue[k];
      adsrRecalc(a);
      changed = true;
    }
  }

  if (changed) {
    drawADSRGraph();
    updateADSRFields();
  }
  drawHeaderPatch(false);
}
