#pragma once

// ==================== SONG MODE TIMELINE & SETTINGS ====================

#define SONG_POS_X    94
#define SONG_POS_Y    55
#define SONG_POS_W    220
#define SONG_POS_H    10
#define SONG_DOT_Y    69
#define SONG_FRAME_X  4
#define SONG_FRAME_Y  73
#define SONG_FRAME_W  312
#define SONG_FRAME_H  109
#define SONG_LBL_X    5
#define SONG_LBL_W    36
#define SONG_GRID_X   42
#define SONG_COL_W    17
#define SONG_ROW_Y0   74
#define SONG_ROW_H    15
#define SONG_RULER_Y  165
#define SONG_SET_COUNT 4

MenuItem songSetMenu[SONG_SET_COUNT];
MenuState songSetMS;

inline uint16_t songGridStep32() {
  return SONG_GRID_32[songGridIdx];
}

void songClampWindow(bool followPlayhead) {
  uint16_t g32 = songGridStep32();
  uint32_t span32 = (uint32_t)g32 * SONG_VIS_COLS;
  songCursor32 = (uint16_t)((songCursor32 / g32) * g32);
  if (songCursor32 >= SONG_MAX_32) {
    songCursor32 = (uint16_t)(SONG_MAX_32 - g32);
  }

  if (followPlayhead) {
    uint32_t p32 = songPlayTick / 12UL;
    if (p32 >= SONG_MAX_32) {
      p32 = 0;
    }
    if (p32 < songViewStart32 || p32 >= (uint32_t)songViewStart32 + span32) {
      songViewStart32 = (uint16_t)((p32 / span32) * span32);
    }
  } else {
    if (songCursor32 < songViewStart32) {
      songViewStart32 = songCursor32;
    }
    if ((uint32_t)songCursor32 >= (uint32_t)songViewStart32 + span32) {
      songViewStart32 = (uint16_t)(songCursor32 - (span32 - g32));
    }
  }

  if ((uint32_t)songViewStart32 + span32 > SONG_MAX_32) {
    songViewStart32 = (SONG_MAX_32 > span32) ? (uint16_t)(SONG_MAX_32 - span32) : 0;
  }
}

void songFormatPos(char* b, size_t n, uint32_t ticks) {
  if (songTimeMode == 0) {
    uint32_t bar = (ticks / 384UL) + 1;
    uint32_t remBar = ticks % 384UL;
    uint32_t beat = (remBar / 96UL) + 1;
    uint32_t sixt = ((remBar % 96UL) / 24UL) + 1;
    snprintf(b, n, "%03lu:%lu:%02lu", (unsigned long)bar, (unsigned long)beat, (unsigned long)sixt);
  } else {
    float q = (syncSource == SYNC_INTERN) ? (60.0f / (float)internalBPM) : quarterNoteTime;
    if (q < 0.05f) {
      q = 0.5f;
    }
    float secTotal = ((float)ticks / (float)SEQ_PPQN) * q;
    uint32_t tenths = (uint32_t)(secTotal * 10.0f + 0.5f);
    uint32_t mins = tenths / 600UL;
    uint32_t secs = (tenths / 10UL) % 60UL;
    uint32_t d = tenths % 10UL;
    snprintf(b, n, "%02lu:%02lu.%lu", (unsigned long)mins, (unsigned long)secs, (unsigned long)d);
  }
}

void songLoadEncoders() {
  uint16_t g32 = songGridStep32();
  songClampWindow(false);
  int maxColIdx = (SONG_MAX_32 / g32) - 1;
  int curColIdx = songCursor32 / g32;

  encLock();
  enc_minValue[0] = 0;
  enc_maxValue[0] = SEQ_COUNT - 1;
  enc_currentValue[0] = songSelSeq;
  enc_lastValue[0] = songSelSeq;
  enc_stepOnly[0] = true;
  encValueChangeFlag[0] = false;

  enc_minValue[1] = 0;
  enc_maxValue[1] = SONG_GRID_COUNT - 1;
  enc_currentValue[1] = songGridIdx;
  enc_lastValue[1] = songGridIdx;
  enc_stepOnly[1] = true;
  encValueChangeFlag[1] = false;

  enc_minValue[2] = 0;
  enc_maxValue[2] = 4;
  enc_currentValue[2] = songPreLen;
  enc_lastValue[2] = songPreLen;
  enc_stepOnly[2] = true;
  encValueChangeFlag[2] = false;

  enc_minValue[3] = 30;
  enc_maxValue[3] = 200;
  enc_currentValue[3] = internalBPM;
  enc_lastValue[3] = internalBPM;
  enc_stepOnly[3] = false;
  encValueChangeFlag[3] = false;

  enc_minValue[4] = 0;
  enc_maxValue[4] = maxColIdx;
  enc_currentValue[4] = curColIdx;
  enc_lastValue[4] = curColIdx;
  enc_stepOnly[4] = false;
  encValueChangeFlag[4] = false;
  encUnlock();
}

// ==================== SONG SETTINGS (BUTTON 15) ====================

void initSongSetScreen() {
  setMenuItem(songSetMenu[0], "Midi Source", &songInSrc, 0, 3, NAMES_MIDIIN);
  setMenuItem(songSetMenu[1], "Midi In Ch", &songInCh, 0, 16, NAMES_IN_CH);
  setMenuItem(songSetMenu[2], "Grid", &songGridIdx, 0, SONG_GRID_COUNT - 1, NAMES_SONG_GRID);
  setMenuItem(songSetMenu[3], "Playback", &songLoopMode, 0, 1, NAMES_SONG_PLAYMODE);
  menuInitKind(songSetMenu, SONG_SET_COUNT, songSetMS, "SONG - Settings", DK_SONG_SET);
}

void handleSongSetScreen() {
  if (menuHandle(songSetMenu, SONG_SET_COUNT, songSetMS)) {
    songClampWindow(false);
  }
}

// ==================== SONG POPUPS (CLEAR & MULTI-INSERT) ====================

void drawSongClearWindow() {
  const int wx = 26;
  const int wy = 62;
  const int ww = 268;
  const int wh = 104;
  uint16_t bg = thBg();

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_RED));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_RED), bg);
  tft.setCursor(wx + 14, wy + 14);
  tft.print("CLEAR ENTIRE SONG?");

  tft.setTextColor(thMap(TFT_DARKGREY), bg);
  tft.setCursor(wx + 14, wy + 40);
  tft.print("All 6 Sequencer Timelines");

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 14, wy + 70);
  tft.print("Btn 12: CONFIRM   Other: Exit");
}

void drawSongMultiWindow() {
  const int wx = 24;
  const int wy = 48;
  const int ww = 272;
  const int wh = 128;
  uint16_t bg = thBg();
  char b[48];

  tft.fillRect(wx, wy, ww, wh, bg);
  tft.drawRect(wx, wy, ww, wh, thMap(TFT_CYAN));
  tft.drawRect(wx + 2, wy + 2, ww - 4, wh - 4, thMap(TFT_WHITE));

  tft.setTextFont(2);
  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 10);
  tft.print("Insert Multiple Patterns");

  snprintf(b, sizeof(b), "SEQ %02u  Pat %02u  Len: %s",
           (unsigned)(songSelSeq + 1),
           (unsigned)(songPrePat + 1),
           NAMES_SONG_LEN[songPreLen]);
  tft.setTextColor(thMap(TFT_CYAN), bg);
  tft.setCursor(wx + 12, wy + 38);
  tft.print(b);

  snprintf(b, sizeof(b), "Count: %02u Pattern(s)", (unsigned)songMultiCount);
  tft.setTextColor(thMap(TFT_GREEN), bg);
  tft.setCursor(wx + 12, wy + 64);
  tft.print(b);

  tft.setTextColor(thMap(TFT_YELLOW), bg);
  tft.setCursor(wx + 12, wy + 96);
  tft.print("Enc 4: 1-32  Btn 12: OK  Other: Exit");
}

void startSongMultiPopup() {
  for (int i = 0; i < 16; i++) {
    trigger_flag[i] = 0;
  }
  songMultiOpen = true;
  if (songMultiCount < 1 || songMultiCount > 32) {
    songMultiCount = 4;
  }
  confirmWaitUntil = millis() + 300;

  encLock();
  enc_minValue[4] = 1;
  enc_maxValue[4] = 32;
  enc_currentValue[4] = songMultiCount;
  enc_lastValue[4] = songMultiCount;
  enc_stepOnly[4] = true;
  encValueChangeFlag[4] = false;
  encUnlock();

  drawSongMultiWindow();
}

// ==================== TIMELINE RENDERING (FLIMMERFREI) ====================

uint32_t songCalcRowKey(uint8_t s) {
  uint16_t g32 = songGridStep32();
  uint32_t span32 = (uint32_t)g32 * SONG_VIS_COLS;
  uint32_t viewEnd32 = (uint32_t)songViewStart32 + span32;

  uint32_t h = 2166136261UL;
  auto mix = [&](uint32_t v) {
    h ^= v;
    h *= 16777619UL;
  };

  mix(s);
  mix(songSelSeq == s ? 1 : 0);
  mix(songGridIdx);
  mix(songViewStart32);
  mix(songCursor32);
  mix(uiTheme);
  mix((songRecMode && songRecActive[s]) ? 1 : 0);
  if (songRecMode && songRecActive[s]) {
    mix(songRecStart32[s]);
    mix(songRecPat[s]);
    mix((uint32_t)((songPlayTick / 12UL) / g32));
  }

  for (uint8_t c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
    const SongClip& cl = songClips[s][c];
    if (cl.len32 == 0) {
      continue;
    }
    uint32_t cEnd = (uint32_t)cl.start32 + cl.len32;
    if (cEnd <= songViewStart32 || cl.start32 >= viewEnd32) {
      continue;
    }
    mix(cl.start32);
    mix(cl.len32);
    mix(cl.pat);
    mix(cl.flags);
  }
  return h;
}

void drawSongRow(uint8_t s) {
  uint16_t g32 = songGridStep32();
  uint32_t span32 = (uint32_t)g32 * SONG_VIS_COLS;
  uint32_t viewEnd32 = (uint32_t)songViewStart32 + span32;
  int ry = SONG_ROW_Y0 + s * SONG_ROW_H;
  bool isSel = (s == songSelSeq);

  // Linke Spurbeschriftung
  uint16_t lblBg = isSel
    ? thMap(TFT_YELLOW)
    : ((uiTheme == 0) ? ((s & 1) ? 0x18E3 : 0x2945) : ((s & 1) ? 0xE71C : TFT_WHITE));
  uint16_t lblFg = isSel ? ((uiTheme == 0) ? TFT_BLACK : TFT_WHITE) : thMap(TFT_WHITE);
  tft.fillRect(SONG_LBL_X, ry, SONG_LBL_W, SONG_ROW_H, lblBg);
  tft.drawFastHLine(SONG_LBL_X, ry + SONG_ROW_H - 1, SONG_LBL_W, thMap(TFT_DARKGREY));
  char sb[8];
  snprintf(sb, sizeof(sb), "S%u", (unsigned)(s + 1));
  tft.setTextFont(1);
  tft.setTextColor(lblFg, lblBg);
  tft.setCursor(SONG_LBL_X + 12, ry + 4);
  tft.print(sb);

  // Hintergrund in 1-2 schnellen Rechtecken statt 16 Einzelaufrufen (kein Flimmern)
  uint16_t bgNorm = thBg();
  uint16_t bgSelCol = (uiTheme == 0) ? 0x0843 : 0xDEFB;
  uint16_t gridLine = (uiTheme == 0) ? 0x18E3 : 0xDEFB;
  uint16_t beatLine = (uiTheme == 0) ? 0x3186 : 0xAD55;
  uint16_t barLine = (uiTheme == 0) ? 0x5AEB : 0x7BEF;  // dunklerer Taktstrich bei 1/1

  tft.fillRect(SONG_GRID_X, ry, SONG_VIS_COLS * SONG_COL_W, SONG_ROW_H, bgNorm);
  if (songCursor32 >= songViewStart32 && songCursor32 < viewEnd32) {
    int curX = SONG_GRID_X + (int)(((songCursor32 - songViewStart32) / g32) * SONG_COL_W);
    tft.fillRect(curX, ry, SONG_COL_W, SONG_ROW_H, bgSelCol);
  }
  tft.drawFastHLine(SONG_GRID_X, ry + SONG_ROW_H - 1, SONG_VIS_COLS * SONG_COL_W, gridLine);

  for (uint8_t col = 0; col < SONG_VIS_COLS; col++) {
    uint32_t pos32 = (uint32_t)songViewStart32 + (uint32_t)col * g32;
    int cx = SONG_GRID_X + col * SONG_COL_W;
    if (pos32 % 32 == 0) {
      tft.drawFastVLine(cx, ry, SONG_ROW_H, barLine);
      tft.drawFastVLine(cx + 1, ry, SONG_ROW_H, barLine);
    } else if (pos32 % 8 == 0) {
      tft.drawFastVLine(cx, ry, SONG_ROW_H, beatLine);
    } else {
      tft.drawFastVLine(cx, ry, SONG_ROW_H, gridLine);
    }
  }

  // Pattern-Balken etwas dunkler + groessere Pattern-Nummer (Font 2)
  int gridRight = SONG_GRID_X + SONG_VIS_COLS * SONG_COL_W;
  uint16_t clipFillNorm = (uiTheme == 0) ? 0x03EF : 0x02B0;
  uint16_t clipFillMute = (uiTheme == 0) ? 0x3186 : 0x8410;
  uint16_t clipBorder = (uiTheme == 0) ? 0x9E7F : TFT_BLACK;

  for (uint8_t c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
    const SongClip& cl = songClips[s][c];
    if (cl.len32 == 0) {
      continue;
    }
    uint32_t cStart = cl.start32;
    uint32_t cEnd = cStart + cl.len32;
    if (cEnd <= songViewStart32 || cStart >= viewEnd32) {
      continue;
    }
    int startPx = SONG_GRID_X + (int)(((int32_t)cStart - (int32_t)songViewStart32) * SONG_COL_W / (int32_t)g32);
    int endPx = SONG_GRID_X + (int)(((int32_t)cEnd - (int32_t)songViewStart32) * SONG_COL_W / (int32_t)g32);
    if (endPx <= startPx) {
      endPx = startPx + 4;
    }
    int drawX = (startPx < SONG_GRID_X) ? SONG_GRID_X : startPx;
    int drawEnd = (endPx > gridRight) ? gridRight : endPx;
    int drawW = drawEnd - drawX;
    if (endPx <= gridRight && drawW > 3) {
      drawW--;
    }
    if (drawW >= 2) {
      bool muted = (cl.flags & 1) != 0;
      uint16_t fill = muted ? clipFillMute : clipFillNorm;
      uint16_t fg = muted ? TFT_LIGHTGREY : TFT_WHITE;
      tft.fillRect(drawX, ry + 2, drawW, SONG_ROW_H - 4, fill);
      tft.drawRect(drawX, ry + 2, drawW, SONG_ROW_H - 4, clipBorder);
      if (startPx >= SONG_GRID_X - 4) {
        char pb[4];
        snprintf(pb, sizeof(pb), "%u", (unsigned)(cl.pat + 1));
        if (drawW >= 12) {
          tft.setTextFont(2);
          tft.setTextColor(fg, fill);
          tft.setCursor(drawX + 4, ry + 3);
          tft.print(pb);
        } else if (drawW >= 7) {
          tft.setTextFont(1);
          tft.setTextColor(fg, fill);
          tft.setCursor(drawX + 2, ry + 7);
          tft.print(pb);
        }
      }
    }
  }

  // Aktive Aufnahme-Vorschau (Rot)
  if (songRecMode && songRecActive[s]) {
    uint32_t rStart = songRecStart32[s];
    uint32_t rEnd = songPlayTick / 12UL;
    if (rEnd <= rStart) {
      rEnd = rStart + g32;
    }
    if (rEnd > songViewStart32 && rStart < viewEnd32) {
      int sx = SONG_GRID_X + (int)(((int32_t)rStart - (int32_t)songViewStart32) * SONG_COL_W / (int32_t)g32);
      int ex = SONG_GRID_X + (int)(((int32_t)rEnd - (int32_t)songViewStart32) * SONG_COL_W / (int32_t)g32);
      if (sx < SONG_GRID_X) {
        sx = SONG_GRID_X;
      }
      if (ex > gridRight) {
        ex = gridRight;
      }
      if (ex - sx >= 2) {
        tft.fillRect(sx, ry + 2, ex - sx, SONG_ROW_H - 4, thMap(TFT_RED));
      }
    }
  }

  // Aktuelle Cursor-Zelle umrahmen
  if (isSel && songCursor32 >= songViewStart32 && songCursor32 < viewEnd32) {
    int curX = SONG_GRID_X + (int)(((songCursor32 - songViewStart32) / g32) * SONG_COL_W);
    bool hasClip = (songFindClipAt32(s, songCursor32) >= 0);
    tft.drawRect(curX, ry + 1, SONG_COL_W, SONG_ROW_H - 2, thMap(hasClip ? TFT_RED : TFT_YELLOW));
  }
}

void drawSongCursorDotAndRuler() {
  uint16_t g32 = songGridStep32();
  uint32_t span32 = (uint32_t)g32 * SONG_VIS_COLS;
  uint32_t viewEnd32 = (uint32_t)songViewStart32 + span32;
  uint32_t p32 = songPlayTick / 12UL;
  int32_t playPx = -1;
  if (p32 >= songViewStart32 && p32 < viewEnd32) {
    playPx = SONG_GRID_X + (int)(((p32 - songViewStart32) * SONG_COL_W) / g32);
  }

  uint32_t key = (uint32_t)songViewStart32
               | ((uint32_t)songGridIdx << 15)
               | ((uint32_t)songTimeMode << 19)
               | ((uint32_t)((songCursor32 - songViewStart32) / g32) << 20)
               | ((uint32_t)(playPx + 1) << 25)
               | ((uint32_t)uiTheme << 31);
  if (key == songRulerKey) {
    return;
  }
  songRulerKey = key;

  uint16_t bg = thBg();

  // Kleiner roter Punkt ueber dem aktiven Cursor direkt oberhalb der Timeline
  tft.fillRect(SONG_GRID_X, SONG_DOT_Y - 2, SONG_VIS_COLS * SONG_COL_W, 5, bg);
  if (songCursor32 >= songViewStart32 && songCursor32 < viewEnd32) {
    int curCx = SONG_GRID_X + (int)(((songCursor32 - songViewStart32) / g32) * SONG_COL_W) + SONG_COL_W / 2;
    tft.fillCircle(curCx, SONG_DOT_Y, 2, thMap(TFT_RED));
  }

  // Ruler unterhalb der 4 Spuren + schneller Playhead-Marker
  tft.fillRect(SONG_FRAME_X + 1, SONG_RULER_Y, SONG_FRAME_W - 2, 13, bg);
  tft.setTextFont(1);
  tft.setTextColor(thMap(TFT_CYAN), bg);

  uint8_t stepLabelEvery = (g32 >= 16) ? 2 : 4;
  for (uint8_t col = 0; col < SONG_VIS_COLS; col += stepLabelEvery) {
    uint32_t pos32 = (uint32_t)songViewStart32 + (uint32_t)col * g32;
    int cx = SONG_GRID_X + col * SONG_COL_W;
    char rb[12];
    if (songTimeMode == 0) {
      uint32_t bar = (pos32 / 32UL) + 1;
      uint32_t beat = ((pos32 % 32UL) / 8UL) + 1;
      if (pos32 % 32 == 0) {
        snprintf(rb, sizeof(rb), "%lu", (unsigned long)bar);
      } else {
        snprintf(rb, sizeof(rb), "%lu.%lu", (unsigned long)bar, (unsigned long)beat);
      }
    } else {
      float q = (syncSource == SYNC_INTERN) ? (60.0f / (float)internalBPM) : quarterNoteTime;
      if (q < 0.05f) {
        q = 0.5f;
      }
      uint32_t sec = (uint32_t)((((float)pos32 * 12.0f) / (float)SEQ_PPQN) * q);
      snprintf(rb, sizeof(rb), "%lu:%02lu", (unsigned long)(sec / 60), (unsigned long)(sec % 60));
    }
    tft.setCursor(cx + 1, SONG_RULER_Y + 3);
    tft.print(rb);
  }

  if (playPx >= SONG_GRID_X && playPx < SONG_GRID_X + SONG_VIS_COLS * SONG_COL_W) {
    uint16_t pCol = thMap(TFT_GREEN);
    tft.drawFastVLine(playPx, SONG_RULER_Y, 13, pCol);
    tft.fillTriangle(playPx - 3, SONG_RULER_Y, playPx + 3, SONG_RULER_Y, playPx, SONG_RULER_Y + 4, pCol);
  }
}

void drawSongOverviewBar() {
  uint16_t g32 = songGridStep32();
  uint32_t span32 = (uint32_t)g32 * SONG_VIS_COLS;
  uint32_t max32 = songGetEndTick() / 12UL;
  if ((uint32_t)songCursor32 + g32 > max32) {
    max32 = (uint32_t)songCursor32 + g32;
  }
  if ((uint32_t)songViewStart32 + span32 > max32) {
    max32 = (uint32_t)songViewStart32 + span32;
  }
  if (max32 < 512) {
    max32 = 512;
  }

  uint32_t p32 = songPlayTick / 12UL;
  int innerW = SONG_POS_W - 2;
  int pX = 1 + (int)((p32 * (uint32_t)(innerW - 1)) / max32);
  int cX = 1 + (int)(((uint32_t)songCursor32 * (uint32_t)(innerW - 1)) / max32);
  int vX = 1 + (int)(((uint32_t)songViewStart32 * (uint32_t)(innerW - 1)) / max32);
  int vW = (int)((span32 * (uint32_t)(innerW - 1)) / max32);
  if (vW < 4) {
    vW = 4;
  }
  if (vX + vW > SONG_POS_W - 1) {
    vW = (SONG_POS_W - 1) - vX;
  }

  uint32_t key = (uint32_t)pX
               | ((uint32_t)cX << 8)
               | ((uint32_t)vX << 16)
               | ((uint32_t)vW << 24)
               | ((uint32_t)uiTheme << 31);
  if (key == songOverviewKey) {
    return;
  }
  songOverviewKey = key;

  uint16_t bg = thBg();
  tft.fillRect(SONG_POS_X + 1, SONG_POS_Y + 1, innerW, SONG_POS_H - 2, bg);
  tft.drawRect(SONG_POS_X, SONG_POS_Y, SONG_POS_W, SONG_POS_H, thMap(TFT_BLUE));

  // Belegte Bereiche kompakt markieren
  uint16_t clipCol = (uiTheme == 0) ? 0x03EF : 0x02B0;
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    int y = SONG_POS_Y + 1 + s;
    for (uint8_t c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
      const SongClip& cl = songClips[s][c];
      if (cl.len32 == 0) {
        continue;
      }
      int x1 = SONG_POS_X + 1 + (int)(((uint32_t)cl.start32 * (uint32_t)(innerW - 1)) / max32);
      int x2 = SONG_POS_X + 1 + (int)((((uint32_t)cl.start32 + cl.len32) * (uint32_t)(innerW - 1)) / max32);
      if (x2 <= x1) {
        x2 = x1 + 1;
      }
      tft.drawFastHLine(x1, y, x2 - x1, (cl.flags & 1) ? thMap(TFT_DARKGREY) : clipCol);
    }
  }

  // Sichtbares Fenster, Cursor (Rot/Gelb) und Playhead (Gruen)
  tft.drawRect(SONG_POS_X + vX, SONG_POS_Y + 1, vW, SONG_POS_H - 2, thMap(TFT_WHITE));
  tft.drawFastVLine(SONG_POS_X + cX, SONG_POS_Y + 1, SONG_POS_H - 2, thMap(TFT_RED));
  tft.drawFastVLine(SONG_POS_X + pX, SONG_POS_Y + 1, SONG_POS_H - 2, thMap(TFT_GREEN));
}

void updateSongTimeline(bool followPlayhead) {
  songClampWindow(followPlayhead);
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    uint32_t k = songCalcRowKey(s);
    if (k != songRowKey[s]) {
      songRowKey[s] = k;
      drawSongRow(s);
    }
  }
  drawSongCursorDotAndRuler();
  drawSongOverviewBar();
}

void updateSongInfo() {
  char b[64];
  char tb1[16];
  char tb2[16];

  drawHeaderPatch(false);

  drawField(F_TITLE, 5, 24, 86, 25, 4, TFT_YELLOW, "SONG");
  snprintf(b, sizeof(b), "Pat: %02u", (unsigned)(songPrePat + 1));
  drawField(F_SONG_MODE, 5, 51, 86, 16, 2, TFT_CYAN, b);

  int8_t cIdx = songFindClipAt32(songSelSeq, songCursor32);
  bool hasClip = (cIdx >= 0);
  bool isMuted = hasClip && ((songClips[songSelSeq][cIdx].flags & 1) != 0);

  snprintf(b, sizeof(b), "S%u %s", (unsigned)(songSelSeq + 1), (songLoopMode == 1) ? "Loop" : "Play");
  drawField(F_SONG_GRID, 94, 24, 92, 16, 2, TFT_CYAN, b);

  if (hasClip) {
    const SongClip& cl = songClips[songSelSeq][cIdx];
    uint8_t lm = (cl.flags >> 1) & 0x07;
    if (lm > 4) {
      lm = 0;
    }
    snprintf(b, sizeof(b), "P%02u %s%s",
             (unsigned)(cl.pat + 1), NAMES_SONG_LEN[lm], isMuted ? " M" : "");
    drawField(F_POS, 190, 24, 126, 16, 2, isMuted ? TFT_RED : TFT_GREEN, b);
  } else {
    drawField(F_POS, 190, 24, 126, 16, 2, TFT_DARKGREY, "Empty");
  }

  songFormatPos(tb1, sizeof(tb1), (uint32_t)songCursor32 * 12UL);
  songFormatPos(tb2, sizeof(tb2), songPlayTick);
  snprintf(b, sizeof(b), "Cur:%s Pos:%s", tb1, tb2);
  drawField(F_SONG_TIME, 94, 39, 222, 15, 2, TFT_YELLOW, b);

  snprintf(b, sizeof(b), "Cur:%s | Pre:P%02u %s | Ch:%s",
           tb1, (unsigned)(songPrePat + 1), NAMES_SONG_LEN[songPreLen], NAMES_IN_CH[songInCh]);
  drawField(F_PIANO_STAT, 5, 184, 310, 9, 1, TFT_YELLOW, b);

  snprintf(b, sizeof(b), "Seq: %02u", (unsigned)(songSelSeq + 1));
  drawGridCell(0, 0, TFT_YELLOW, b);
  snprintf(b, sizeof(b), "Grd:%s", NAMES_SONG_GRID[songGridIdx]);
  drawGridCell(0, 1, TFT_YELLOW, b);
  snprintf(b, sizeof(b), "Len:%s", NAMES_SONG_LEN[songPreLen]);
  drawGridCell(0, 2, TFT_YELLOW, b);
  if (syncSource == SYNC_INTERN) {
    snprintf(b, sizeof(b), "BPM:%03u", (unsigned)internalBPM);
    drawGridCell(0, 3, TFT_YELLOW, b);
  } else {
    drawGridCell(0, 3, TFT_DARKGREY, "BPM:EXT");
  }

  drawGridCell(1, 0, hasClip ? TFT_RED : TFT_CYAN, hasClip ? "Del" : "Add");
  drawGridCell(1, 1, TFT_CYAN, "Multi");
  drawGridCell(1, 2, isMuted ? TFT_RED : TFT_CYAN, isMuted ? "Unmute" : "Mute");
  drawGridCell(1, 3, TFT_CYAN, (songTimeMode == 0) ? "Tm:Beat" : "Tm:Time");
}

// ==================== SONG SCREEN INIT & HANDLER ====================

void initSongScreen() {
  songDelConfirm = false;
  songMultiOpen = false;
  if (songSubPage == 1) {
    initSongSetScreen();
    return;
  }

  bool fresh = prepareScreen(DK_SONG);
  drawHeaderPatch(fresh);
  if (fresh) {
    tft.drawRect(SONG_FRAME_X, SONG_FRAME_Y, SONG_FRAME_W, SONG_FRAME_H, thMap(TFT_BLUE));
    tft.drawFastVLine(SONG_GRID_X - 1, SONG_FRAME_Y + 1, SONG_FRAME_H - 2, thMap(TFT_BLUE));
    tft.drawFastHLine(SONG_FRAME_X + 1, SONG_RULER_Y - 1, SONG_FRAME_W - 2, thMap(TFT_BLUE));
    drawGridFrame();
  }

  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    songRowKey[s] = 0xFFFFFFFFUL;
  }
  songRulerKey = 0xFFFFFFFFUL;
  songOverviewKey = 0xFFFFFFFFUL;
  songLastPoll = 0;
  songLoadEncoders();
  updateSongTimeline(false);
  updateSongInfo();
}

void handleSongScreen() {
  if (!songDelConfirm && !songMultiOpen && trigger_flag[BTN_SEQ_SET]) {
    trigger_flag[BTN_SEQ_SET] = 0;
    songSubPage = (songSubPage + 1) % 2;
    initSongScreen();
    return;
  }

  if (songSubPage == 1) {
    handleSongSetScreen();
    return;
  }

  if (songDelConfirm) {
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        songDelConfirm = false;
        songClearAll();
        songCursor32 = 0;
        songViewStart32 = 0;
        songPlayTick = 0;
        songLoadEncoders();
        showFeedback("Song Mode", "Song Cleared!", TFT_GREEN);
      }
      return;
    }
    for (int b = 0; b < 16; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < 16; k++) {
          trigger_flag[k] = 0;
        }
        songDelConfirm = false;
        showFeedback("Song Mode", "Cancelled", TFT_RED);
        return;
      }
    }
    return;
  }

  if (songMultiOpen) {
    if (encValueChangeFlag[4]) {
      encValueChangeFlag[4] = false;
      songMultiCount = (uint8_t)enc_currentValue[4];
      drawSongMultiWindow();
    }
    if (trigger_flag[BTN_CONFIRM]) {
      trigger_flag[BTN_CONFIRM] = 0;
      if ((int32_t)(millis() - confirmWaitUntil) >= 0) {
        uint16_t clipLen = songCalcClipLen32(songSelSeq, songPrePat, songPreLen);
        uint16_t pos = songCursor32;
        for (uint8_t n = 0; n < songMultiCount; n++) {
          if (pos >= SONG_MAX_32) {
            break;
          }
          if (!songInsertClip(songSelSeq, pos, clipLen, songPrePat, songPreLen, false)) {
            break;
          }
          pos = (uint16_t)(pos + clipLen);
        }
        songCursor32 = (pos < SONG_MAX_32) ? pos : (uint16_t)(SONG_MAX_32 - songGridStep32());
        songMultiOpen = false;
        drawnKind = DK_NONE;
        initSongScreen();
      }
      return;
    }
    for (int b = 0; b < 16; b++) {
      if (b != BTN_CONFIRM && trigger_flag[b]) {
        for (int k = 0; k < 16; k++) {
          trigger_flag[k] = 0;
        }
        songMultiOpen = false;
        drawnKind = DK_NONE;
        initSongScreen();
        return;
      }
    }
    return;
  }

  bool dirty = false;
  bool followPlay = false;

  if (trigger_flag[BTN_SEQ_CLEAR]) {
    trigger_flag[BTN_SEQ_CLEAR] = 0;
    for (int i = 0; i < 16; i++) {
      trigger_flag[i] = 0;
    }
    songDelConfirm = true;
    confirmWaitUntil = millis() + 500;
    drawSongClearWindow();
    return;
  }

  if (trigger_flag[BTN_SEQ_REC]) {
    trigger_flag[BTN_SEQ_REC] = 0;
    if (songRecMode) {
      songStopRecording();
    } else {
      songRecMode = true;
    }
    dirty = true;
  }

  if (trigger_flag[8]) {
    trigger_flag[8] = 0;
    if (songFindClipAt32(songSelSeq, songCursor32) >= 0) {
      songDeleteClipAt(songSelSeq, songCursor32);
    } else {
      uint16_t clipLen = songCalcClipLen32(songSelSeq, songPrePat, songPreLen);
      if (songInsertClip(songSelSeq, songCursor32, clipLen, songPrePat, songPreLen, false)) {
        uint32_t nextPos = (uint32_t)songCursor32 + clipLen;
        songCursor32 = (nextPos < SONG_MAX_32) ? (uint16_t)nextPos : (uint16_t)(SONG_MAX_32 - songGridStep32());
        songLoadEncoders();
      }
    }
    dirty = true;
  }

  if (trigger_flag[9]) {
    trigger_flag[9] = 0;
    startSongMultiPopup();
    return;
  }

  if (trigger_flag[10]) {
    trigger_flag[10] = 0;
    songToggleMuteAt(songSelSeq, songCursor32);
    dirty = true;
  }

  if (trigger_flag[11]) {
    trigger_flag[11] = 0;
    songTimeMode = !songTimeMode;
    songRulerKey = 0xFFFFFFFFUL;
    dirty = true;
  }

  if (trigger_flag[13]) {
    trigger_flag[13] = 0;
    songPrePat = (uint8_t)((songPrePat + SEQ_PATTERNS - 1) % SEQ_PATTERNS);
    dirty = true;
  }

  if (trigger_flag[14]) {
    trigger_flag[14] = 0;
    songPrePat = (uint8_t)((songPrePat + 1) % SEQ_PATTERNS);
    dirty = true;
  }

  if (encValueChangeFlag[0]) {
    encValueChangeFlag[0] = false;
    songSelSeq = (uint8_t)enc_currentValue[0];
    dirty = true;
  }

  if (encValueChangeFlag[1]) {
    encValueChangeFlag[1] = false;
    songGridIdx = (uint8_t)enc_currentValue[1];
    songOverviewKey = 0xFFFFFFFFUL;
    songLoadEncoders();
    dirty = true;
  }

  if (encValueChangeFlag[2]) {
    encValueChangeFlag[2] = false;
    songPreLen = (uint8_t)enc_currentValue[2];
    dirty = true;
  }

  if (encValueChangeFlag[3]) {
    encValueChangeFlag[3] = false;
    if (syncSource == SYNC_INTERN) {
      internalBPM = (uint16_t)enc_currentValue[3];
      dirty = true;
    }
  }

  if (encValueChangeFlag[4]) {
    encValueChangeFlag[4] = false;
    songCursor32 = (uint16_t)((uint32_t)enc_currentValue[4] * songGridStep32());
    dirty = true;
  }

  if (dirty) {
    updateSongTimeline(false);
    updateSongInfo();
  }

  uint32_t now = millis();
  if (now - songLastPoll >= 50) {
    songLastPoll = now;
    followPlay = seqIsClockActive();
    updateSongTimeline(followPlay);
    updateSongInfo();
  }
}