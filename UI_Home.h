#pragma once

// ==================== GEMEINSAME UI-HELFER (Header & 4x2 Raster) ====================

void drawHeaderPatch(bool fresh) {
  char pb[32];
  strncpy(pb, patchBanner, sizeof(pb) - 1);
  pb[sizeof(pb) - 1] = 0;
  size_t len = strlen(pb);
  while (len > 4 && tft.textWidth(pb, 2) > 184) {
    pb[--len] = 0;
  }
  drawFieldBold(F_PATCH, 5, 3, 186, 16, 2, TFT_YELLOW, pb);

  if (songModeActive) {
    drawFieldRaw(F_HDR_MODE, 194, 3, 58, 16, 2, thViolet(), "Song");
  } else {
    drawField(F_HDR_MODE, 194, 3, 58, 16, 2, TFT_CYAN, "Pattern");
  }

  bool isRec = false;
  bool isTrans = false;
  if (songModeActive) {
    isRec = songRecMode;
  } else if (currentScreen == SCREEN_STEPSEQ) {
    isRec = (seqRecMode[activeSeq] == 1);
    isTrans = (seqRecMode[activeSeq] == 2);
  } else {
    for (uint8_t s = 0; s < SEQ_COUNT; s++) {
      if (seqRecMode[s] == 1) {
        isRec = true;
        break;
      }
      if (seqRecMode[s] == 2) {
        isTrans = true;
      }
    }
  }

  const char* stTxt;
  uint16_t stCol;
  if (isRec) {
    stTxt = "Rec";
    stCol = TFT_RED;
  } else if (isTrans) {
    stTxt = "Trans";
    stCol = TFT_ORANGE;
  } else if (seqIsClockActive()) {
    stTxt = "Play";
    stCol = TFT_GREEN;
  } else {
    stTxt = "Stop";
    stCol = TFT_RED;
  }
  drawField(F_HDR_STAT, 256, 3, 60, 16, 2, stCol, stTxt);

  if (fresh) {
    tft.drawFastHLine(0, 21, SCREENWIDTH, thMap(TFT_BLUE));
  }
}

void drawGridFrame() {
  uint16_t c = thMap(TFT_BLUE);
  tft.drawRect(0, GRID_Y0, SCREENWIDTH, SCREENHEIGHT - GRID_Y0, c);
  tft.drawFastHLine(0, GRID_Y0 + GRID_ROW_H, SCREENWIDTH, c);
  tft.drawFastVLine(GRID_COL_W, GRID_Y0, SCREENHEIGHT - GRID_Y0, c);
  tft.drawFastVLine(GRID_COL_W * 2, GRID_Y0, SCREENHEIGHT - GRID_Y0, c);
  tft.drawFastVLine(GRID_COL_W * 3, GRID_Y0, SCREENHEIGHT - GRID_Y0, c);
}

void drawGridCell(uint8_t row, uint8_t col, uint16_t colTxt, const char* text) {
  uint8_t fid = (row == 0) ? (F_G00 + col) : (F_G10 + col);
  int x = col * GRID_COL_W + 3;
  int y = GRID_Y0 + row * GRID_ROW_H + 4;
  drawField(fid, x, y, GRID_COL_W - 6, 16, 2, colTxt, text);
}

void showFeedback(const char* title, const char* msg, uint16_t col) {
  for (int i = 0; i < 16; i++) {
    trigger_flag[i] = 0;
  }
  const int wx = 30;
  const int wy = 72;
  const int ww = 260;
  const int wh = 82;
  uint16_t bg = thBg();
  uint16_t mc = thMap(col);

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, mc);
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 14, wy + 14);
  tft.print(title);

  tft.setTextColor(mc, bg);
  tft.setCursor(wx + 14, wy + 44);
  tft.print(msg);

  feedbackActive = true;
  feedbackUntil = millis() + 1200;
}

// ==================== SYSTEM SCREEN & PATCH HOME ====================

#define LED_HW_X 125
#define LED_USB_X 295
#define LED_Y 78

const char NAME_SPECIAL[3] = { ' ', '-', '_' };

void drawLed(int x, int y, bool on) {
  uint16_t c = on ? thLedOn() : thLedOff();
  tft.fillCircle(x, y, 7, c);
  tft.drawCircle(x, y, 7, thLedBorder());
}

void drawMidiChBar(uint8_t port, int x0, int y0, uint16_t mask) {
  if (mask == chBarShown[port]) {
    return;
  }
  uint16_t prev = chBarShown[port];
  bool full = (prev == 0xFFFF);
  chBarShown[port] = mask;
  uint16_t onCol = thMap(TFT_GREEN);
  uint16_t offCol = thSegUnavail();
  uint16_t brd = thLedBorder();

  for (uint8_t c = 0; c < 16; c++) {
    uint16_t bit = (uint16_t)(1u << c);
    if (!full && ((prev ^ mask) & bit) == 0) {
      continue;
    }
    int sx = x0 + c * 8;
    bool on = (mask & bit) != 0;
    tft.fillRect(sx + 1, y0 + 1, 6, 8, on ? onCol : offCol);
    if (full) {
      tft.drawRect(sx, y0, 8, 10, brd);
    }
  }
}

void homeLoadEncoders() {
  encLock();
  enc_minValue[0] = 0;
  enc_maxValue[0] = PATCH_PER_BANK - 1;
  enc_currentValue[0] = selPatch;
  enc_lastValue[0] = selPatch;
  enc_stepOnly[0] = false;
  encValueChangeFlag[0] = false;

  enc_minValue[1] = 0;
  enc_maxValue[1] = PATCH_BANKS - 1;
  enc_currentValue[1] = selBank;
  enc_lastValue[1] = selBank;
  enc_stepOnly[1] = true;
  encValueChangeFlag[1] = false;

  enc_minValue[3] = 30;
  enc_maxValue[3] = 200;
  enc_currentValue[3] = internalBPM;
  enc_lastValue[3] = internalBPM;
  enc_stepOnly[3] = false;
  encValueChangeFlag[3] = false;
  encUnlock();
}

void triggerFsCmd(uint8_t cmd, uint8_t b, uint8_t p) {
  fsArgBank = b;
  fsArgPatch = p;
  fsDone = false;
  fsResult = 0;
  fsLastDoneCmd = FS_NONE;
  __dmb();
  fsCmd = cmd;
  fsPending = true;
}

void updateSystemHome() {
  uint32_t now = millis();
  char b[48];

  drawHeaderPatch(false);

  bool diff = (selBank != curBank) || (selPatch != curPatch);
  snprintf(b, sizeof(b), "Sel: %c-%03u %s%s",
           'A' + selBank, (unsigned)selPatch,
           bankIdx[selBank].names[selPatch], diff ? " *" : "");
  drawField(F_HOME_SEL, 5, 26, 310, 16, 2, diff ? TFT_ORANGE : TFT_CYAN, b);

  if (fsPending) {
    drawField(F_HOME_STAT, 5, 46, 310, 16, 2, TFT_YELLOW, "Working...");
  } else if (pendingLoadActive) {
    snprintf(b, sizeof(b), "Load queued: %c-%03u", 'A' + pendingLoadBank, (unsigned)pendingLoadPatch);
    drawField(F_HOME_STAT, 5, 46, 310, 16, 2, TFT_ORANGE, b);
  } else if (homeMsg[0] && (int32_t)(homeMsgUntil - now) > 0) {
    drawField(F_HOME_STAT, 5, 46, 310, 16, 2, TFT_GREEN, homeMsg);
  } else {
    homeMsg[0] = 0;
    drawField(F_HOME_STAT, 5, 46, 310, 16, 2, TFT_BLACK, "");
  }

  drawField(F_LBL1, 5, 70, 110, 16, 2, TFT_YELLOW, "HW MIDI IN");
  drawField(F_LBL2, 170, 70, 110, 16, 2, TFT_YELLOW, "USB MIDI IN");
  drawField(F_SYNC, 170, 114, 145, 16, 2, TFT_CYAN, NAMES_SYNC[syncSource]);
  drawField(F_STOPPED, 170, 148, 120, 16, 2, TFT_RED,
            (syncSource == SYNC_INTERN && !internalRunning) ? "STOPPED" : "");

  int8_t hw = ((now - lastEventMs[PORT_HW]) < 10) ? 1 : 0;
  int8_t usb = ((now - lastEventMs[PORT_USB]) < 10) ? 1 : 0;
  if (hw != ledHwShown) {
    ledHwShown = hw;
    drawLed(LED_HW_X, LED_Y, hw);
  }
  if (usb != ledUsbShown) {
    ledUsbShown = usb;
    drawLed(LED_USB_X, LED_Y, usb);
  }

  uint16_t hwMask = 0;
  uint16_t usbMask = 0;
  for (uint8_t c = 0; c < 16; c++) {
    if (lastChNoteMs[PORT_HW][c] != 0 && (uint32_t)(now - lastChNoteMs[PORT_HW][c]) < 120) {
      hwMask |= (uint16_t)(1u << c);
    }
    if (lastChNoteMs[PORT_USB][c] != 0 && (uint32_t)(now - lastChNoteMs[PORT_USB][c]) < 120) {
      usbMask |= (uint16_t)(1u << c);
    }
  }
  drawMidiChBar(PORT_HW, 5, 89, hwMask);
  drawMidiChBar(PORT_USB, 170, 89, usbMask);

  if (now - lastBpmUpdate >= 100) {
    lastBpmUpdate = now;
    if (syncSource == SYNC_INTERN) {
      bpmDisplay = internalBPM;
      bpmShownInt = internalBPM;
    } else {
      float q = quarterNoteTime;
      if (q < 0.01f) {
        q = 0.01f;
      }
      float targetBpm = 60.0f / q;
      bpmDisplay += (targetBpm - bpmDisplay) * 0.25f;
      if (fabsf(bpmDisplay - (float)bpmShownInt) >= 0.55f) {
        bpmShownInt = (int)(bpmDisplay + 0.5f);
      }
    }
    snprintf(b, sizeof(b), "%02d BPM", bpmShownInt);
    drawField(F_BPM, 5, 108, 140, 28, 4, TFT_GREEN, b);
  }

  snprintf(b, sizeof(b), "Pat: %03u", (unsigned)selPatch);
  drawGridCell(0, 0, TFT_YELLOW, b);
  snprintf(b, sizeof(b), "Bnk: %c", 'A' + selBank);
  drawGridCell(0, 1, TFT_YELLOW, b);
  drawGridCell(0, 2, TFT_DARKGREY, "-");
  if (syncSource == SYNC_INTERN) {
    snprintf(b, sizeof(b), "BPM: %02u", (unsigned)internalBPM);
    drawGridCell(0, 3, TFT_YELLOW, b);
  } else {
    drawGridCell(0, 3, TFT_DARKGREY, "-");
  }

  drawGridCell(1, 0, TFT_CYAN, "Load");
  drawGridCell(1, 1, TFT_CYAN, "Save");
  drawGridCell(1, 2, TFT_CYAN, "Name");
  drawGridCell(1, 3, TFT_CYAN, "Init");
}

void initSystemHome() {
  bool fresh = prepareScreen(DK_SYS_HOME);
  drawHeaderPatch(fresh);
  if (fresh) {
    drawGridFrame();
  }
  homeLoadEncoders();
  lastBpmUpdate = 0;
  updateSystemHome();
}

// ---- Load Sicherheitsabfrage (Btn 8 -> Confirm Btn 12) ----

void drawLoadConfirmWindow() {
  const int wx = 18;
  const int wy = 56;
  const int ww = 284;
  const int wh = 116;
  char b[48];
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 12);
  tft.print("Load Patch?");

  snprintf(b, sizeof(b), "%c-%03u %s", 'A' + selBank, (unsigned)selPatch, bankIdx[selBank].names[selPatch]);
  tft.setTextColor(thMap(TFT_GREEN), bg);
  tft.setCursor(wx + 12, wy + 44);
  tft.print(b);

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 82);
  tft.print("Btn 12: CONFIRM   Other: Exit");
}

void startLoadConfirmMode() {
  for (int i = 0; i < 16; i++) {
    trigger_flag[i] = 0;
  }
  loadConfirmMode = true;
  confirmWaitUntil = millis() + 500;
  drawLoadConfirmWindow();
}

void handleLoadConfirmMode() {
  if (trigger_flag[BTN_CONFIRM]) {
    trigger_flag[BTN_CONFIRM] = 0;
    if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
      loadConfirmMode = false;
      if (seqIsClockActive()) {
        pendingLoadBank = selBank;
        pendingLoadPatch = selPatch;
        pendingLoadActive = true;
        showFeedback("Load Patch", "Load queued (Pat End)", TFT_ORANGE);
      } else {
        pendingLoadActive = false;
        triggerFsCmd(FS_LOAD, selBank, selPatch);
        drawnKind = DK_NONE;
        initSystemHome();
      }
    }
    return;
  }
  for (int b = 0; b < 16; b++) {
    if (b != BTN_CONFIRM && trigger_flag[b]) {
      for (int k = 0; k < 16; k++) {
        trigger_flag[k] = 0;
      }
      loadConfirmMode = false;
      showFeedback("Load Patch", "Cancelled", TFT_RED);
      return;
    }
  }
}

// ---- Save Mini-Fenster (Btn 9 -> Enc 0=Patch, Enc 1=Bank -> Confirm Btn 12) ----

void drawSaveWindow() {
  const int wx = 18;
  const int wy = 40;
  const int ww = 284;
  const int wh = 152;
  char b[48];
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 10);
  tft.print("Save Patch");

  snprintf(b, sizeof(b), "Target: %c-%03u", 'A' + saveBank, (unsigned)savePatch);
  tft.setTextColor(thMap(TFT_GREEN), bg);
  tft.setCursor(wx + 12, wy + 34);
  tft.print(b);

  snprintf(b, sizeof(b), "Old: %s", bankIdx[saveBank].names[savePatch]);
  tft.setTextColor(thMap(TFT_CYAN), bg);
  tft.setCursor(wx + 12, wy + 56);
  tft.print(b);

  snprintf(b, sizeof(b), "New: %s", curPatchName);
  tft.setTextColor(thMap(TFT_WHITE), bg);
  tft.setCursor(wx + 12, wy + 76);
  tft.print(b);

  tft.setTextColor(thMap(TFT_DARKGREY), bg);
  tft.setCursor(wx + 12, wy + 102);
  tft.print("Enc 00: Patch   Enc 01: Bank");
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 124);
  tft.print("Btn 12: SAVE    Other: Exit");
}

void startSaveMenuMode() {
  for (int i = 0; i < 16; i++) {
    trigger_flag[i] = 0;
  }
  saveMenuMode = true;
  confirmWaitUntil = millis() + 500;
  saveBank = curBank;
  savePatch = curPatch;

  encLock();
  enc_minValue[0] = 0;
  enc_maxValue[0] = PATCH_PER_BANK - 1;
  enc_currentValue[0] = savePatch;
  enc_lastValue[0] = savePatch;
  enc_stepOnly[0] = false;
  encValueChangeFlag[0] = false;

  enc_minValue[1] = 0;
  enc_maxValue[1] = PATCH_BANKS - 1;
  enc_currentValue[1] = saveBank;
  enc_lastValue[1] = saveBank;
  enc_stepOnly[1] = true;
  encValueChangeFlag[1] = false;
  encUnlock();

  drawSaveWindow();
}

void handleSaveMenuMode() {
  bool redraw = false;
  if (encValueChangeFlag[0]) {
    encValueChangeFlag[0] = false;
    savePatch = (uint8_t)enc_currentValue[0];
    redraw = true;
  }
  if (encValueChangeFlag[1]) {
    encValueChangeFlag[1] = false;
    saveBank = (uint8_t)enc_currentValue[1];
    redraw = true;
  }
  if (redraw) {
    drawSaveWindow();
  }

  if (trigger_flag[BTN_CONFIRM]) {
    trigger_flag[BTN_CONFIRM] = 0;
    if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
      saveMenuMode = false;
      triggerFsCmd(FS_SAVE, saveBank, savePatch);
      drawnKind = DK_NONE;
      initSystemHome();
    }
    return;
  }
  for (int b = 0; b < 16; b++) {
    if (b != BTN_CONFIRM && trigger_flag[b]) {
      for (int k = 0; k < 16; k++) {
        trigger_flag[k] = 0;
      }
      saveMenuMode = false;
      showFeedback("Save Patch", "Cancelled", TFT_RED);
      return;
    }
  }
}

// ---- Init Mini-Fenster (Btn 11 -> Next Btn 12 -> Confirm Btn 12 nach 500ms) ----

void drawInitWindow() {
  const int wx = 14;
  const int wy = 36;
  const int ww = 292;
  const int wh = 160;
  char b[48];
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 8);
  tft.print("Init");

  snprintf(b, sizeof(b), "2. Init Bank %c (Flash)", 'A' + initBank);
  const char* opts[3] = {
    "1. Init Patch (RAM)",
    b,
    "3. Init Memory (All Flash)"
  };

  for (int i = 0; i < 3; i++) {
    int oy = wy + 34 + i * 24;
    bool sel = (initMenuSel == i);
    tft.fillRect(wx + 8, oy - 2, ww - 16, 20, bg);
    tft.setTextColor(thMap(sel ? TFT_GREEN : TFT_LIGHTGREY), bg);
    tft.setCursor(wx + 14, oy);
    tft.print(opts[i]);
    if (sel) {
      tft.drawRect(wx + 8, oy - 2, ww - 16, 20, thMap(initMenuConfirm ? TFT_RED : TFT_WHITE));
    }
  }

  tft.fillRect(wx + 8, wy + 108, ww - 16, 44, bg);
  if (initMenuConfirm) {
    tft.setTextColor(thMap(TFT_RED), bg);
    tft.setCursor(wx + 12, wy + 112);
    if (initMenuSel == 0) {
      tft.print("Reset RAM Patch to init?");
    } else if (initMenuSel == 1) {
      snprintf(b, sizeof(b), "FORMAT BANK %c (128 Patches)?", 'A' + initBank);
      tft.print(b);
    } else {
      tft.print("FORMAT ALL FLASH MEMORY?");
    }

    tft.setTextColor(thMap(TFT_YELLOW), bg);
    tft.setCursor(wx + 12, wy + 134);
    tft.print("Btn 12: CONFIRM   Other: Exit");
  } else {
    tft.setTextColor(thMap(TFT_DARKGREY), bg);
    tft.setCursor(wx + 12, wy + 112);
    tft.print("Enc 04: Mode   Enc 01: Bank");
    tft.setTextColor(thMap(TFT_CYAN), bg);
    tft.setCursor(wx + 12, wy + 134);
    tft.print("Btn 12: Next   Other: Exit");
  }
}

void startInitMenuMode() {
  for (int i = 0; i < 16; i++) {
    trigger_flag[i] = 0;
  }
  initMenuMode = true;
  initMenuConfirm = false;
  confirmWaitUntil = millis() + 500;
  initMenuSel = 0;
  initBank = selBank;

  encLock();
  enc_minValue[4] = 0;
  enc_maxValue[4] = 2;
  enc_currentValue[4] = 0;
  enc_lastValue[4] = 0;
  enc_stepOnly[4] = true;
  encValueChangeFlag[4] = false;

  enc_minValue[1] = 0;
  enc_maxValue[1] = PATCH_BANKS - 1;
  enc_currentValue[1] = initBank;
  enc_lastValue[1] = initBank;
  enc_stepOnly[1] = true;
  encValueChangeFlag[1] = false;
  encUnlock();

  drawInitWindow();
}

void handleInitMenuMode() {
  if (!initMenuConfirm) {
    bool redraw = false;
    if (encValueChangeFlag[4]) {
      encValueChangeFlag[4] = false;
      initMenuSel = (uint8_t)enc_currentValue[4];
      redraw = true;
    }
    if (encValueChangeFlag[1]) {
      encValueChangeFlag[1] = false;
      initBank = (uint8_t)enc_currentValue[1];
      redraw = true;
    }
    if (redraw) {
      drawInitWindow();
    }

    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        initMenuConfirm = true;
        confirmWaitUntil = millis() + 500;
        drawInitWindow();
      }
      return;
    }
    for (int b = 0; b < 16; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < 16; k++) {
          trigger_flag[k] = 0;
        }
        initMenuMode = false;
        showFeedback("Init", "Cancelled", TFT_RED);
        return;
      }
    }
  } else {
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        uint8_t sel = initMenuSel;
        uint8_t bank = initBank;
        initMenuMode = false;
        initMenuConfirm = false;
        uint8_t cmd = (sel == 0) ? FS_INIT_PATCH : ((sel == 1) ? FS_INIT_BANK : FS_INIT_ALL);
        triggerFsCmd(cmd, bank, 0);
        drawnKind = DK_NONE;
        initSystemHome();
      }
      return;
    }
    for (int b = 0; b < 16; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < 16; k++) {
          trigger_flag[k] = 0;
        }
        initMenuMode = false;
        initMenuConfirm = false;
        showFeedback("Init", "Cancelled", TFT_RED);
        return;
      }
    }
  }
}

// ---- Name Mini-Fenster (Btn 10 -> Finish Btn 12 -> Confirm Btn 12 nach 500ms) ----

void nameSyncCharEncoders() {
  char c = nameBuf[namePos];
  encLock();
  enc_minValue[0] = 0;
  enc_maxValue[0] = 25;
  enc_stepOnly[0] = true;
  enc_currentValue[0] = (c >= 'A' && c <= 'Z') ? (c - 'A') : 0;
  enc_lastValue[0] = enc_currentValue[0];
  encValueChangeFlag[0] = false;

  enc_minValue[1] = 0;
  enc_maxValue[1] = 25;
  enc_stepOnly[1] = true;
  enc_currentValue[1] = (c >= 'a' && c <= 'z') ? (c - 'a') : 0;
  enc_lastValue[1] = enc_currentValue[1];
  encValueChangeFlag[1] = false;

  enc_minValue[2] = 0;
  enc_maxValue[2] = 9;
  enc_stepOnly[2] = true;
  enc_currentValue[2] = (c >= '0' && c <= '9') ? (c - '0') : 0;
  enc_lastValue[2] = enc_currentValue[2];
  encValueChangeFlag[2] = false;

  enc_minValue[3] = 0;
  enc_maxValue[3] = 2;
  enc_stepOnly[3] = true;
  int sp = 0;
  for (int k = 0; k < 3; k++) {
    if (c == NAME_SPECIAL[k]) {
      sp = k;
    }
  }
  enc_currentValue[3] = sp;
  enc_lastValue[3] = sp;
  encValueChangeFlag[3] = false;
  encUnlock();
}

void drawNameWindow(bool full) {
  const int wx = 12;
  const int wy = 36;
  const int ww = 296;
  const int wh = 160;
  uint16_t bg = thBg();

  if (full) {
    tft.fillRect(wx, wy, ww, wh, bg);
    tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
    tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

    tft.setTextFont(2);
    tft.setTextColor(thMap(TFT_YELLOW), bg);
    tft.setCursor(wx + 12, wy + 10);
    tft.print("Name");
  }

  const int cx0 = wx + 20;
  const int cy = wy + 40;
  tft.setTextFont(2);
  for (int i = 0; i < PATCH_NAME_LEN; i++) {
    int cx = cx0 + i * 16;
    bool sel = (i == namePos);
    uint16_t cbg = sel ? TFT_BLUE : bg;
    uint16_t cfg = sel ? TFT_WHITE : thMap(TFT_GREEN);
    tft.fillRect(cx, cy, 15, 22, cbg);
    tft.drawRect(cx, cy, 15, 22, sel ? thMap(TFT_YELLOW) : thMap(TFT_DARKGREY));
    tft.setTextColor(cfg, cbg);
    tft.setCursor(cx + 4, cy + 3);
    tft.print(nameBuf[i]);
  }

  tft.fillRect(wx + 8, wy + 74, ww - 16, 78, bg);
  if (nameConfirm) {
    tft.setTextColor(thMap(TFT_RED), bg);
    tft.setCursor(wx + 12, wy + 90);
    tft.print("Apply new Name to RAM?");
    tft.setTextColor(thMap(TFT_YELLOW), bg);
    tft.setCursor(wx + 12, wy + 120);
    tft.print("Btn 12: CONFIRM   Other: Exit");
  } else {
    tft.setTextColor(thMap(TFT_DARKGREY), bg);
    tft.setCursor(wx + 10, wy + 78);
    tft.print("E0: A-Z   E1: a-z   E2: 0-9");
    tft.setCursor(wx + 10, wy + 96);
    tft.print("E3: Space / - / _");
    tft.setCursor(wx + 10, wy + 114);
    tft.print("E4: Cursor Position");
    tft.setTextColor(thMap(TFT_CYAN), bg);
    tft.setCursor(wx + 10, wy + 134);
    tft.print("Btn 12: Finish    Other: Exit");
  }
}

void startNameMode() {
  for (int i = 0; i < 16; i++) {
    trigger_flag[i] = 0;
  }
  nameMode = true;
  nameConfirm = false;
  confirmWaitUntil = millis() + 500;
  memset(nameBuf, ' ', PATCH_NAME_LEN);
  nameBuf[PATCH_NAME_LEN] = 0;
  size_t len = strlen(curPatchName);
  if (len > PATCH_NAME_LEN) {
    len = PATCH_NAME_LEN;
  }
  memcpy(nameBuf, curPatchName, len);

  namePos = 0;
  encLock();
  enc_minValue[4] = 0;
  enc_maxValue[4] = PATCH_NAME_LEN - 1;
  enc_currentValue[4] = 0;
  enc_lastValue[4] = 0;
  enc_stepOnly[4] = true;
  encValueChangeFlag[4] = false;
  encUnlock();

  nameSyncCharEncoders();
  drawNameWindow(true);
}

void handleNameMode() {
  if (nameConfirm) {
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        int lastNonSpace = -1;
        for (int i = PATCH_NAME_LEN - 1; i >= 0; i--) {
          if (nameBuf[i] != ' ') {
            lastNonSpace = i;
            break;
          }
        }
        if (lastNonSpace < 0) {
          strcpy(curPatchName, "init");
        } else {
          memcpy(curPatchName, nameBuf, lastNonSpace + 1);
          curPatchName[lastNonSpace + 1] = 0;
        }
        updatePatchBanner();
        nameMode = false;
        nameConfirm = false;
        showFeedback("Name Patch", "Applied (RAM)!", TFT_GREEN);
      }
      return;
    }
    for (int b = 0; b < 16; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < 16; k++) {
          trigger_flag[k] = 0;
        }
        nameMode = false;
        nameConfirm = false;
        showFeedback("Name Patch", "Cancelled", TFT_RED);
        return;
      }
    }
    return;
  }

  if (trigger_flag[BTN_CONFIRM]) {
    trigger_flag[BTN_CONFIRM] = 0;
    if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
      nameConfirm = true;
      confirmWaitUntil = millis() + 500;
      drawNameWindow(false);
    }
    return;
  }
  for (int b = 0; b < 16; b++) {
    if (b != BTN_CONFIRM && trigger_flag[b]) {
      for (int k = 0; k < 16; k++) {
        trigger_flag[k] = 0;
      }
      nameMode = false;
      showFeedback("Name Patch", "Cancelled", TFT_RED);
      return;
    }
  }

  bool redrawChars = false;
  if (encValueChangeFlag[4]) {
    encValueChangeFlag[4] = false;
    namePos = (uint8_t)enc_currentValue[4];
    nameSyncCharEncoders();
    redrawChars = true;
  }
  if (encValueChangeFlag[0]) {
    encValueChangeFlag[0] = false;
    nameBuf[namePos] = 'A' + (char)enc_currentValue[0];
    redrawChars = true;
  }
  if (encValueChangeFlag[1]) {
    encValueChangeFlag[1] = false;
    nameBuf[namePos] = 'a' + (char)enc_currentValue[1];
    redrawChars = true;
  }
  if (encValueChangeFlag[2]) {
    encValueChangeFlag[2] = false;
    nameBuf[namePos] = '0' + (char)enc_currentValue[2];
    redrawChars = true;
  }
  if (encValueChangeFlag[3]) {
    encValueChangeFlag[3] = false;
    nameBuf[namePos] = NAME_SPECIAL[enc_currentValue[3]];
    redrawChars = true;
  }

  if (redrawChars) {
    drawNameWindow(false);
  }
}

void handleSystemHome() {
  if (fsDone) {
    __dmb();
    fsDone = false;
    uint8_t doneOk = (fsResult > 0);
    uint8_t cmd = fsLastDoneCmd;
    fsPending = false;
    homeLoadEncoders();
    bpmDisplay = internalBPM;
    bpmShownInt = internalBPM;
    lastBpmUpdate = 0;
    if (!doneOk) {
      showFeedback("Storage", "Flash Error!", TFT_RED);
      return;
    } else if (cmd == FS_INIT_PATCH) {
      showFeedback("Init", "RAM Patch Initialized!", TFT_GREEN);
      return;
    } else if (cmd == FS_INIT_BANK) {
      char msg[32];
      snprintf(msg, sizeof(msg), "Bank %c Initialized!", 'A' + fsArgBank);
      showFeedback("Init", msg, TFT_GREEN);
      return;
    } else if (cmd == FS_INIT_ALL) {
      showFeedback("Init", "Memory Formatted!", TFT_GREEN);
      return;
    } else if (cmd == FS_SAVE) {
      showFeedback("Save Patch", "Patch Saved!", TFT_GREEN);
      return;
    } else if (cmd == FS_LOAD) {
      showFeedback("Load Patch", "Patch Loaded!", TFT_GREEN);
      return;
    }
  }

  if (fsPending) {
    updateSystemHome();
    return;
  }

  if (loadConfirmMode) {
    handleLoadConfirmMode();
    return;
  }
  if (saveMenuMode) {
    handleSaveMenuMode();
    return;
  }
  if (nameMode) {
    handleNameMode();
    return;
  }
  if (initMenuMode) {
    handleInitMenuMode();
    return;
  }

  if (trigger_flag[BTN_HOME_LOAD]) {
    trigger_flag[BTN_HOME_LOAD] = 0;
    startLoadConfirmMode();
    return;
  }
  if (trigger_flag[BTN_HOME_SAVE]) {
    trigger_flag[BTN_HOME_SAVE] = 0;
    pendingLoadActive = false;
    startSaveMenuMode();
    return;
  }
  if (trigger_flag[BTN_HOME_NAME]) {
    trigger_flag[BTN_HOME_NAME] = 0;
    pendingLoadActive = false;
    startNameMode();
    return;
  }
  if (trigger_flag[BTN_HOME_INIT]) {
    trigger_flag[BTN_HOME_INIT] = 0;
    pendingLoadActive = false;
    startInitMenuMode();
    return;
  }

  if (encValueChangeFlag[0]) {
    encValueChangeFlag[0] = false;
    selPatch = (uint8_t)enc_currentValue[0];
  }
  if (encValueChangeFlag[1]) {
    encValueChangeFlag[1] = false;
    selBank = (uint8_t)enc_currentValue[1];
  }
  if (encValueChangeFlag[3]) {
    encValueChangeFlag[3] = false;
    if (syncSource == SYNC_INTERN) {
      internalBPM = (uint16_t)enc_currentValue[3];
    }
  }

  updateSystemHome();
}

// ---- Global Settings Confirm ("save globals") ----

void drawGlobalSaveWindow() {
  const int wx = 20;
  const int wy = 60;
  const int ww = 280;
  const int wh = 112;
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 12);
  tft.print("Save Globals?");

  tft.setTextColor(thMap(TFT_GREEN), bg);
  tft.setCursor(wx + 12, wy + 40);
  tft.print("Save Global & MIDI Settings");

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 78);
  tft.print("Btn 12: CONFIRM   Other: Exit");
}

void initSystemScreen() {
  globalSaveConfirm = false;
  switch (currentPage) {
    case 0:
      initSystemHome();
      break;
    case 1:
      menuInit(patchMenu, PATCH_MENU_COUNT, patchMS, "Patch settings");
      break;
    case 2:
      menuInit(midiMenu, MIDI_MENU_COUNT, midiMS, "MIDI settings");
      break;
    case 3:
      menuInit(globalMenu, GLOBAL_MENU_COUNT, globalMS, "Global settings");
      break;
  }
}

void handleSystemScreen() {
  switch (currentPage) {
    case 0:
      handleSystemHome();
      break;
    case 1:
      menuHandle(patchMenu, PATCH_MENU_COUNT, patchMS);
      break;
    case 2:
      menuHandle(midiMenu, MIDI_MENU_COUNT, midiMS);
      break;
    case 3:
      if (fsPending) {
        if (fsDone) {
          __dmb();
          fsDone = false;
          fsPending = false;
          showFeedback("Globals", (fsResult > 0) ? "Globals Saved!" : "Flash Error!",
                       (fsResult > 0) ? TFT_GREEN : TFT_RED);
        }
        return;
      }
      if (globalSaveConfirm) {
        if (trigger_flag[BTN_CONFIRM]) {
          trigger_flag[BTN_CONFIRM] = 0;
          if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
            globalSaveConfirm = false;
            triggerFsCmd(FS_SAVE_SYS, 0, 0);
          }
          return;
        }
        for (int b = 0; b < 16; b++) {
          if (b != BTN_CONFIRM && trigger_flag[b]) {
            for (int k = 0; k < 16; k++) {
              trigger_flag[k] = 0;
            }
            globalSaveConfirm = false;
            showFeedback("Globals", "Cancelled", TFT_RED);
            return;
          }
        }
        return;
      }
      if (!globalMS.edit && globalMS.sel == 2 && trigger_flag[BTN_CONFIRM]) {
        trigger_flag[BTN_CONFIRM] = 0;
        for (int i = 0; i < 16; i++) {
          trigger_flag[i] = 0;
        }
        globalSaveConfirm = true;
        confirmWaitUntil = millis() + 500;
        drawGlobalSaveWindow();
        return;
      }
      if (menuHandle(globalMenu, GLOBAL_MENU_COUNT, globalMS) && globalMS.sel == 1) {
        tft.fillScreen(thBg());
        invalidateCaches();
        drawField(F_TITLE, 5, 5, 240, 16, 2, TFT_YELLOW, "Global settings");
        menuDrawAll(globalMenu, GLOBAL_MENU_COUNT, globalMS);
      }
      break;
  }
}