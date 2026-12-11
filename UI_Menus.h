#pragma once

// ==================== HELPER: ROUTE TEXTE ====================

void describeOut(char* b, size_t n, const OutRoute& r) {
  if (r.target == TGT_USB || r.target == TGT_HW) {
    snprintf(b, n, "%s CC %02u Ch %02u", SHORT_TGT[r.target], (unsigned)r.cc, (unsigned)r.ch);
  } else {
    snprintf(b, n, "%s", SHORT_TGT[r.target]);
  }
}

void describeIn(char* b, size_t n, const InRoute& r) {
  if (r.source == 0) snprintf(b, n, "off");
  else if (r.source <= 2) snprintf(b, n, "%s Ch %02u", SHORT_ADSR_IN[r.source], (unsigned)r.ch);
  else if (r.source <= (2 + SEQ_COUNT)) snprintf(b, n, "%s", SHORT_ADSR_IN[r.source]);
  else snprintf(b, n, "off");
}

void describeSeq(char* b, size_t n, const OutRoute& r) {
  if (r.target == TGT_USB || r.target == TGT_HW) {
    if (r.mode != SEQ_MODE_CC) {
      snprintf(b, n, "%s Notes Ch %02u", SHORT_TGT[r.target], (unsigned)r.ch);
    } else if (r.cc > 127) {
      snprintf(b, n, "%s CC off", SHORT_TGT[r.target]);
    } else {
      snprintf(b, n, "%s CC %02u Ch %02u", SHORT_TGT[r.target], (unsigned)r.cc, (unsigned)r.ch);
    }
  } else {
    snprintf(b, n, "%s", SHORT_TGT[r.target]);
  }
}

// ==================== MENUE ENGINE ====================

#define MENU_ROWS 10
#define MENU_Y0 30
#define MENU_ROW_H 20
#define PATCH_MENU_COUNT 2
#define MIDI_MENU_COUNT 11
#define GLOBAL_MENU_COUNT 3
#define LFO_ROUTE_COUNT 3
#define ADSR_ROUTE_COUNT 5
#define SEQ_ROUTE_COUNT 5
#define SEQ_SET_MENU_COUNT 10

MenuItem patchMenu[PATCH_MENU_COUNT];
MenuState patchMS;
MenuItem midiMenu[MIDI_MENU_COUNT];
MenuState midiMS;
MenuItem globalMenu[GLOBAL_MENU_COUNT];
MenuState globalMS;

MenuItem lfoRouteMenu[LFO_ROUTE_COUNT];
MenuState lfoRouteMS;
MenuItem adsrRouteMenu[ADSR_ROUTE_COUNT];
MenuState adsrRouteMS;
MenuItem seqRouteMenu[SEQ_ROUTE_COUNT];
MenuState seqRouteMS;

MenuItem seqSetMenu[SEQ_SET_MENU_COUNT];
MenuState seqSetMS;

char routeItemLbl[8][18];

void setMenuItem(MenuItem& m, const char* label, uint8_t* var, uint8_t mn, uint8_t mx, const char* const* names) {
  m.label = label;
  m.var = var;
  m.minV = mn;
  m.maxV = mx;
  m.names = names;
  m.offVal = 255;
}

void buildMenus() {
  setMenuItem(patchMenu[0], "Scale Base", (uint8_t*)&scaleBase, 0, 11, NAMES_SCALE_BASE);
  setMenuItem(patchMenu[1], "Scale", (uint8_t*)&scaleType, 0, 12, NAMES_SCALE);

  setMenuItem(midiMenu[0], "Midi Sync", &syncSource, 0, 2, NAMES_SYNC);
  setMenuItem(midiMenu[1], "Clock Resolution", &clockResIdx, 0, 2, NAMES_PPQN);
  setMenuItem(midiMenu[2], "Midi Thru Source", &thruSource, 0, 2, NAMES_IO);
  setMenuItem(midiMenu[3], "Midi Thru Target", &thruTarget, 0, 2, NAMES_IO);
  setMenuItem(midiMenu[4], "Midi In", &midiInSel, 0, 3, NAMES_MIDIIN);
  setMenuItem(midiMenu[5], "DirectCV 01 Src", &directCV[0].source, 0, 2, NAMES_IO);
  setMenuItem(midiMenu[6], "DirectCV 01 CC", &directCV[0].cc, 0, 127, nullptr);
  setMenuItem(midiMenu[7], "DirectCV 01 Ch", &directCV[0].ch, 1, 16, nullptr);
  setMenuItem(midiMenu[8], "DirectCV 02 Src", &directCV[1].source, 0, 2, NAMES_IO);
  setMenuItem(midiMenu[9], "DirectCV 02 CC", &directCV[1].cc, 0, 127, nullptr);
  setMenuItem(midiMenu[10], "DirectCV 02 Ch", &directCV[1].ch, 1, 16, nullptr);

  setMenuItem(globalMenu[0], "RGB Brightness", (uint8_t*)&rgbBrightness, 0, 127, nullptr);
  setMenuItem(globalMenu[1], "Theme", (uint8_t*)&uiTheme, 0, 1, NAMES_THEME);
  setMenuItem(globalMenu[2], "save globals", nullptr, 0, 0, nullptr);
}

void bindLfoRouteMenu(uint8_t i) {
  snprintf(routeItemLbl[0], 18, "LFO %02u Target", (unsigned)(i + 1));
  snprintf(routeItemLbl[1], 18, "LFO %02u CC", (unsigned)(i + 1));
  snprintf(routeItemLbl[2], 18, "LFO %02u Ch", (unsigned)(i + 1));
  setMenuItem(lfoRouteMenu[0], routeItemLbl[0], &lfoRoute[i].target, 0, 4, NAMES_TARGET);
  setMenuItem(lfoRouteMenu[1], routeItemLbl[1], &lfoRoute[i].cc, 0, 127, nullptr);
  setMenuItem(lfoRouteMenu[2], routeItemLbl[2], &lfoRoute[i].ch, 1, 16, nullptr);
}

void bindAdsrRouteMenu(uint8_t i) {
  snprintf(routeItemLbl[0], 18, "ADSR %02u Source", (unsigned)(i + 1));
  snprintf(routeItemLbl[1], 18, "ADSR %02u In Ch", (unsigned)(i + 1));
  snprintf(routeItemLbl[2], 18, "ADSR %02u Target", (unsigned)(i + 1));
  snprintf(routeItemLbl[3], 18, "ADSR %02u CC", (unsigned)(i + 1));
  snprintf(routeItemLbl[4], 18, "ADSR %02u Out Ch", (unsigned)(i + 1));
  setMenuItem(adsrRouteMenu[0], routeItemLbl[0], &adsrIn[i].source, 0, 2 + SEQ_COUNT, NAMES_ADSR_IN);
  setMenuItem(adsrRouteMenu[1], routeItemLbl[1], &adsrIn[i].ch, 1, 16, nullptr);
  setMenuItem(adsrRouteMenu[2], routeItemLbl[2], &adsrRoute[i].target, 0, 4, NAMES_TARGET);
  setMenuItem(adsrRouteMenu[3], routeItemLbl[3], &adsrRoute[i].cc, 0, 127, nullptr);
  setMenuItem(adsrRouteMenu[4], routeItemLbl[4], &adsrRoute[i].ch, 1, 16, nullptr);
}

void bindSeqRouteMenu(uint8_t i) {
  snprintf(routeItemLbl[0], 18, "SEQ %02u Target", (unsigned)(i + 1));
  snprintf(routeItemLbl[1], 18, "SEQ %02u CC", (unsigned)(i + 1));
  snprintf(routeItemLbl[2], 18, "SEQ %02u Ch", (unsigned)(i + 1));
  setMenuItem(seqRouteMenu[0], routeItemLbl[0], &seqRoute[i].target, 0, 4, NAMES_TARGET);
  setMenuItem(seqRouteMenu[1], routeItemLbl[1], &seqRoute[i].cc, 0, 128, nullptr);
  seqRouteMenu[1].offVal = 128;
  setMenuItem(seqRouteMenu[2], routeItemLbl[2], &seqRoute[i].ch, 1, 16, nullptr);
  setMenuItem(seqRouteMenu[3], "Midi Input", &seqInSrc[i], 0, 3, NAMES_MIDIIN);
  setMenuItem(seqRouteMenu[4], "Midi In Ch", &seqInCh[i], 0, 16, NAMES_IN_CH);
}

void menuSetNavEncoder(uint8_t n, const MenuState& ms) {
  encLock();
  enc_minValue[4] = 0;
  enc_maxValue[4] = n - 1;
  enc_currentValue[4] = ms.sel;
  enc_lastValue[4] = ms.sel;
  enc_stepOnly[4] = true;
  encValueChangeFlag[4] = false;
  encUnlock();
}

void menuSetEditEncoder(const MenuItem& it) {
  encLock();
  enc_minValue[4] = it.minV;
  enc_maxValue[4] = it.maxV;
  enc_currentValue[4] = *it.var;
  enc_lastValue[4] = *it.var;
  enc_stepOnly[4] = (it.names != nullptr) || ((it.maxV - it.minV) < 20);
  encValueChangeFlag[4] = false;
  encUnlock();
}

void menuDrawAll(const MenuItem* items, uint8_t n, const MenuState& ms) {
  char vb[24];
  for (uint8_t r = 0; r < MENU_ROWS; r++) {
    uint8_t idx = ms.top + r;
    int y = MENU_Y0 + r * MENU_ROW_H;
    if (idx >= n) {
      drawRow(r, y, 8, 170, "", "", 0);
      continue;
    }
    if (items[idx].var == nullptr) {
      vb[0] = 0;
    } else {
      uint8_t v = *items[idx].var;
      if (v == items[idx].offVal) snprintf(vb, sizeof(vb), "off");
      else if (items[idx].names) snprintf(vb, sizeof(vb), "%s", items[idx].names[v]);
      else snprintf(vb, sizeof(vb), "%02u", (unsigned)v);
    }
    drawRow(r, y, 8, 170, items[idx].label, vb, (idx == ms.sel) ? (ms.edit ? 2 : 1) : 0);
  }
  char pb[16];
  snprintf(pb, sizeof(pb), "%02u/%02u", (unsigned)(ms.sel + 1), (unsigned)n);
  drawField(F_POS, 254, 5, 64, 16, 2, TFT_DARKGREY, pb);
}

void menuInitKind(const MenuItem* items, uint8_t n, MenuState& ms, const char* title, DrawKind dk) {
  ms.sel = 0;
  ms.top = 0;
  ms.edit = false;
  prepareScreen(dk);
  drawField(F_TITLE, 5, 5, 240, 16, 2, TFT_YELLOW, title);
  menuSetNavEncoder(n, ms);
  menuDrawAll(items, n, ms);
}

void menuInit(const MenuItem* items, uint8_t n, MenuState& ms, const char* title) {
  menuInitKind(items, n, ms, title, DK_MENU);
}

bool menuHandle(const MenuItem* items, uint8_t n, MenuState& ms) {
  bool draw = false;
  bool valChanged = false;

  if (trigger_flag[12]) {
    trigger_flag[12] = 0;
    if (items[ms.sel].var != nullptr) {
      ms.edit = !ms.edit;
      if (ms.edit) menuSetEditEncoder(items[ms.sel]);
      else menuSetNavEncoder(n, ms);
      draw = true;
    }
  }

  if (encValueChangeFlag[4]) {
    encValueChangeFlag[4] = false;
    int v = enc_currentValue[4];
    if (!ms.edit) {
      ms.sel = (uint8_t)v;
      if (ms.sel < ms.top) ms.top = ms.sel;
      if (ms.sel >= ms.top + MENU_ROWS) ms.top = ms.sel - MENU_ROWS + 1;
    } else if (items[ms.sel].var != nullptr) {
      *items[ms.sel].var = (uint8_t)v;
      valChanged = true;
    }
    draw = true;
  }

  if (draw) menuDrawAll(items, n, ms);
  return valChanged;
}

// ==================== DEBUG SCREEN ====================

#if DEBUGMODE
void initDebugScreen() {
  uint16_t bg = thBg();
  tft.fillScreen(bg);
  drawnKind = DK_DEBUG;
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setTextFont(2);
  tft.setCursor(5, 5);
  tft.print("=== DEBUG MODE ===");
  tft.setCursor(5, 20);
  tft.print("(No Exit - Power Cycle)");

  for (int i = 0; i < 16; i++) {
    trigger_flag[i] = 0;
    release_flag[i] = 0;
  }

  encLock();
  for (int i = 0; i < ENCODER_Count; i++) {
    enc_minValue[i] = 0;
    enc_maxValue[i] = 1024;
    enc_currentValue[i] = 0;
    enc_lastValue[i] = 0;
    enc_stepOnly[i] = false;
  }
  encUnlock();

  for (int i = 0; i < ENCODER_Count; i++) {
    tft.setCursor(5, 50 + i * 20);
    tft.print("Encoder ");
    if (i < 10) tft.print("0");
    tft.print(i);
    tft.print(": ");
  }

  tft.setCursor(5, 170);
  tft.print("Last Button: ");

  lastButtonPressed = -1;
  lastDebugUpdate = 0;
}

void handleDebugScreen() {
  unsigned long now = millis();

  for (int i = 0; i < 16; i++) {
    if (trigger_flag[i]) {
      lastButtonPressed = i;
      trigger_flag[i] = 0;
      lastDebugUpdate = 0;
    }
  }

  if (now - lastDebugUpdate > 100) {
    lastDebugUpdate = now;

    tft.setTextColor(thMap(TFT_GREEN), thBg());
    for (int i = 0; i < ENCODER_Count; i++) {
      tft.setCursor(120, 50 + i * 20);
      tft.print("      ");
      tft.setCursor(120, 50 + i * 20);
      if (enc_currentValue[i] < 10) tft.print("0");
      tft.print(enc_currentValue[i]);
    }

    tft.setCursor(120, 170);
    tft.print("      ");
    tft.setCursor(120, 170);
    if (lastButtonPressed >= 0) {
      if (lastButtonPressed < 10) tft.print("0");
      tft.print(lastButtonPressed);
    } else {
      tft.print("none");
    }
  }
}
#endif