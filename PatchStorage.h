#pragma once

// ==================== PATCH, DRUMMAP, DRUMPATTERN & GLOBAL STORAGE (nur Core 0) ====================

// Schnelle 256-Einträge CRC32-Tabelle (unterstützt auch Streaming-Chunks)
uint32_t updateCRC32(uint32_t crc, const uint8_t* data, size_t len) {
  const int TSIZE = 256;
  static uint32_t table[TSIZE];
  static bool tableInit = false;
  if (!tableInit) {
    for (uint32_t i = 0; i < TSIZE; i++) {
      uint32_t c = i;
      for (uint8_t k = 0; k < 8; k++) {
        c = (c & 1) ? (0xEDB88320UL ^ (c >> 1)) : (c >> 1);
      }
      table[i] = c;
    }
    tableInit = true;
  }
  for (size_t i = 0; i < len; i++) {
    crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
  }
  return crc;
}

uint32_t calcCRC32(const uint8_t* data, size_t len) {
  return ~updateCRC32(0xFFFFFFFFUL, data, len);
}


// ---- Drummaps (19 User Maps, global) ----

void resetDrumMapsToDefault() {
  drumStore.magic = DRUMMAP_MAGIC;
  for (uint8_t m = 0; m < DRUMMAP_USER_COUNT; m++) {
    snprintf(drumStore.maps[m].name, DRUMMAP_NAME_LEN + 1, "User %02u", (unsigned)(m + 1));
    for (uint16_t n = 0; n < DRUMMAP_NOTES; n++) {
      drumStore.maps[m].notes[n][0] = 0;
    }
  }
  drumStore.crc = calcCRC32((const uint8_t*)&drumStore, sizeof(DrumMapStore) - sizeof(uint32_t));
}

bool saveDrumMaps() {
  if (!fsReady) {
    return false;
  }
  drumStore.magic = DRUMMAP_MAGIC;
  drumStore.crc = calcCRC32((const uint8_t*)&drumStore, sizeof(DrumMapStore) - sizeof(uint32_t));

  File f = LittleFS.open("/drummaps.bin.tmp", "w");
  if (!f) {
    return false;
  }
  size_t w = f.write((const uint8_t*)&drumStore, sizeof(DrumMapStore));
  f.close();
  if (w != sizeof(DrumMapStore)) {
    LittleFS.remove("/drummaps.bin.tmp");
    return false;
  }
  if (!LittleFS.rename("/drummaps.bin.tmp", "/drummaps.bin")) {
    LittleFS.remove("/drummaps.bin");
    if (!LittleFS.rename("/drummaps.bin.tmp", "/drummaps.bin")) {
      return false;
    }
  }
  return true;
}

void loadDrumMaps() {
  resetDrumMapsToDefault();
  if (!fsReady || !LittleFS.exists("/drummaps.bin")) {
    return;
  }
  File f = LittleFS.open("/drummaps.bin", "r");
  if (!f) {
    return;
  }
  size_t r = f.read((uint8_t*)&drumStore, sizeof(DrumMapStore));
  f.close();

  uint32_t crc = calcCRC32((const uint8_t*)&drumStore, sizeof(DrumMapStore) - sizeof(uint32_t));
  if (r != sizeof(DrumMapStore) || drumStore.magic != DRUMMAP_MAGIC || drumStore.crc != crc) {
    resetDrumMapsToDefault();
    return;
  }
  for (uint8_t m = 0; m < DRUMMAP_USER_COUNT; m++) {
    drumStore.maps[m].name[DRUMMAP_NAME_LEN] = 0;
    for (uint16_t n = 0; n < DRUMMAP_NOTES; n++) {
      drumStore.maps[m].notes[n][DRUMMAP_NOTE_LEN] = 0;
    }
  }
}

// ---- Drumpattern Bank B (128 User Presets, global) ----

void clearDrumPatIndexData() {
  drumPatIdx.magic = DRUMPAT_IDX_MAGIC;
  for (uint8_t w = 0; w < 4; w++) {
    drumPatIdx.validBits[w] = 0;
  }
  for (uint8_t p = 0; p < DRUMPAT_PER_BANK; p++) {
    snprintf(drumPatIdx.names[p], DRUMPAT_NAME_LEN + 1, "User %03u", (unsigned)(p + 1));
  }
}

bool isDrumPatValid(uint8_t p) {
  if (p >= DRUMPAT_PER_BANK) {
    return false;
  }
  return (drumPatIdx.validBits[p >> 5] & (1UL << (p & 31))) != 0;
}

void setDrumPatValid(uint8_t p, bool v) {
  if (p >= DRUMPAT_PER_BANK) {
    return;
  }
  if (v) {
    drumPatIdx.validBits[p >> 5] |= (1UL << (p & 31));
  } else {
    drumPatIdx.validBits[p >> 5] &= ~(1UL << (p & 31));
  }
}

void makeDrumPatPath(char* out, size_t n, uint8_t p) {
  snprintf(out, n, "/dp_B/%03u.dpat", (unsigned)p);
}

bool saveDrumPatIndex() {
  if (!fsReady) {
    return false;
  }
  drumPatIdx.magic = DRUMPAT_IDX_MAGIC;
  File f = LittleFS.open("/dp_idx.bin.tmp", "w");
  if (!f) {
    return false;
  }
  size_t w = f.write((const uint8_t*)&drumPatIdx, sizeof(DrumPatBankIndex));
  f.close();
  if (w != sizeof(DrumPatBankIndex)) {
    LittleFS.remove("/dp_idx.bin.tmp");
    return false;
  }
  if (!LittleFS.rename("/dp_idx.bin.tmp", "/dp_idx.bin")) {
    LittleFS.remove("/dp_idx.bin");
    if (!LittleFS.rename("/dp_idx.bin.tmp", "/dp_idx.bin")) {
      return false;
    }
  }
  return true;
}

void loadDrumPatIndex() {
  clearDrumPatIndexData();
  if (!fsReady || !LittleFS.exists("/dp_idx.bin")) {
    return;
  }
  File f = LittleFS.open("/dp_idx.bin", "r");
  if (!f) {
    return;
  }
  size_t r = f.read((uint8_t*)&drumPatIdx, sizeof(DrumPatBankIndex));
  f.close();

  if (r != sizeof(DrumPatBankIndex) || drumPatIdx.magic != DRUMPAT_IDX_MAGIC) {
    clearDrumPatIndexData();
    return;
  }
  for (uint8_t p = 0; p < DRUMPAT_PER_BANK; p++) {
    drumPatIdx.names[p][DRUMPAT_NAME_LEN] = 0;
    if (drumPatIdx.names[p][0] == 0) {
      snprintf(drumPatIdx.names[p], DRUMPAT_NAME_LEN + 1, "User %03u", (unsigned)(p + 1));
    }
  }
}

bool fsSaveDrumPat(uint8_t seqIdx, uint8_t slot) {
  if (!fsReady || seqIdx >= SEQ_COUNT || slot >= DRUMPAT_PER_BANK) {
    return false;
  }
  if (!LittleFS.exists("/dp_B")) {
    LittleFS.mkdir("/dp_B");
  }

  const SeqPattern& src = seqPat[seqIdx][activePat[seqIdx]];
  ioDrumPat.magic = DRUMPAT_MAGIC;
  strncpy(ioDrumPat.name, drumPatIdx.names[slot], DRUMPAT_NAME_LEN);
  ioDrumPat.name[DRUMPAT_NAME_LEN] = 0;
  ioDrumPat.stepsIdx = src.stepsIdx;
  ioDrumPat.base = src.base;
  ioDrumPat.baseMod = src.baseMod;
  ioDrumPat.dir = src.dir;
  ioDrumPat.ratLenIdx = src.ratLenIdx;

  for (int i = 0; i < SEQ_MAX_STEPS; i++) {
    for (int v = 0; v < SEQ_POLY_VOICES; v++) {
      int off = (i * SEQ_POLY_VOICES + v) * 3;
      ioDrumPat.polyData[off + 0] = src.polyNote[i][v] & 0x7F;
      ioDrumPat.polyData[off + 1] = src.polyVel[i][v] & 0x7F;
      ioDrumPat.polyData[off + 2] = src.polyAttr[i][v];
    }
  }
  ioDrumPat.crc = calcCRC32((const uint8_t*)&ioDrumPat, sizeof(DrumPatData) - sizeof(uint32_t));

  char path[24];
  char tmpPath[32];
  makeDrumPatPath(path, sizeof(path), slot);
  snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);

  File f = LittleFS.open(tmpPath, "w");
  if (!f) {
    return false;
  }
  size_t w = f.write((const uint8_t*)&ioDrumPat, sizeof(DrumPatData));
  f.close();
  if (w != sizeof(DrumPatData)) {
    LittleFS.remove(tmpPath);
    return false;
  }
  if (!LittleFS.rename(tmpPath, path)) {
    LittleFS.remove(path);
    if (!LittleFS.rename(tmpPath, path)) {
      return false;
    }
  }

  setDrumPatValid(slot, true);
  return saveDrumPatIndex();
}

bool fsLoadDrumPat(uint8_t seqIdx, uint8_t slot) {
  if (seqIdx >= SEQ_COUNT || slot >= DRUMPAT_PER_BANK) {
    return false;
  }
  uint8_t p = activePat[seqIdx];
  seqFlush(seqIdx);
  seqClearRecState(seqIdx);
  SeqPattern& dst = seqPat[seqIdx][p];

  if (!isDrumPatValid(slot) || !fsReady) {
    seqDeleteNotes(seqIdx, p);
    return true;
  }

  char path[24];
  makeDrumPatPath(path, sizeof(path), slot);
  File f = LittleFS.open(path, "r");
  if (!f) {
    return false;
  }
  size_t r = f.read((uint8_t*)&ioDrumPat, sizeof(DrumPatData));
  f.close();

  uint32_t crc = calcCRC32((const uint8_t*)&ioDrumPat, sizeof(DrumPatData) - sizeof(uint32_t));
  if (r != sizeof(DrumPatData) || ioDrumPat.magic != DRUMPAT_MAGIC || ioDrumPat.crc != crc) {
    return false;
  }

  dst.stepsIdx = (ioDrumPat.stepsIdx <= 3) ? ioDrumPat.stepsIdx : 2;
  dst.base = (ioDrumPat.base <= 5) ? ioDrumPat.base : 4;
  dst.baseMod = (ioDrumPat.baseMod <= 2) ? ioDrumPat.baseMod : 0;
  dst.dir = (ioDrumPat.dir <= 3) ? ioDrumPat.dir : 0;
  dst.ratLenIdx = (ioDrumPat.ratLenIdx <= 4) ? ioDrumPat.ratLenIdx : 3;

  for (int i = 0; i < SEQ_MAX_STEPS; i++) {
    for (int v = 0; v < SEQ_POLY_VOICES; v++) {
      int off = (i * SEQ_POLY_VOICES + v) * 3;
      dst.polyNote[i][v] = ioDrumPat.polyData[off + 0] & 0x7F;
      if (dst.polyNote[i][v] > PIANO_MAX_NOTE) {
        dst.polyNote[i][v] = PIANO_MAX_NOTE;
      }
      dst.polyVel[i][v] = ioDrumPat.polyData[off + 1] & 0x7F;
      dst.polyAttr[i][v] = polyPackAttr(1, 0, polyGetRatN(ioDrumPat.polyData[off + 2]));
    }
  }
  return true;
}

bool fsRenameDrumPat(uint8_t slot) {
  if (!fsReady || slot >= DRUMPAT_PER_BANK) {
    return false;
  }
  return saveDrumPatIndex();
}

// ---- SeqPattern Pack / Unpack ----

void packSeqPattern(const SeqPattern& src, PackedSeqPat& dst) {
  for (int i = 0; i < SEQ_MAX_STEPS; i++) {
    uint8_t b0 = (src.val[i] & 0x7F) | ((src.mute[i] & 1) << 7);
    uint8_t b1 = (src.vel[i] & 0x7F) | ((src.gate[i] & 1) << 7);
    uint8_t rn = (src.ratN[i] >= 1 && src.ratN[i] <= 8) ? (src.ratN[i] - 1) : 0;
    uint8_t b2 = ((src.gate[i] >> 1) & 0x03) | ((src.gateMod[i] & 0x03) << 2) | ((rn & 0x07) << 4);
    dst.stepData[i * 3 + 0] = b0;
    dst.stepData[i * 3 + 1] = b1;
    dst.stepData[i * 3 + 2] = b2;

    for (int v = 0; v < SEQ_POLY_VOICES; v++) {
      int off = (i * SEQ_POLY_VOICES + v) * 3;
      dst.polyData[off + 0] = src.polyNote[i][v] & 0x7F;
      dst.polyData[off + 1] = src.polyVel[i][v] & 0x7F;
      dst.polyData[off + 2] = src.polyAttr[i][v];
    }
  }
  dst.stepsIdx = src.stepsIdx;
  dst.base = src.base;
  dst.baseMod = src.baseMod;
  dst.dir = src.dir;
  dst.ratLenIdx = src.ratLenIdx;
}

void unpackSeqPattern(const PackedSeqPat& src, SeqPattern& dst) {
  for (int i = 0; i < SEQ_MAX_STEPS; i++) {
    uint8_t b0 = src.stepData[i * 3 + 0];
    uint8_t b1 = src.stepData[i * 3 + 1];
    uint8_t b2 = src.stepData[i * 3 + 2];
    dst.val[i] = b0 & 0x7F;
    dst.mute[i] = (b0 >> 7) & 1;
    dst.vel[i] = b1 & 0x7F;
    if (dst.vel[i] < 1) {
      dst.vel[i] = 1;
    }
    dst.gate[i] = ((b1 >> 7) & 1) | ((b2 & 0x03) << 1);
    if (dst.gate[i] > 5) {
      dst.gate[i] = 0;
    }
    dst.gateMod[i] = (b2 >> 2) & 0x03;
    if (dst.gateMod[i] > 2) {
      dst.gateMod[i] = 0;
    }
    dst.ratN[i] = ((b2 >> 4) & 0x07) + 1;

    for (int v = 0; v < SEQ_POLY_VOICES; v++) {
      int off = (i * SEQ_POLY_VOICES + v) * 3;
      uint8_t pb2 = src.polyData[off + 2];
      dst.polyNote[i][v] = src.polyData[off + 0] & 0x7F;
      if (dst.polyNote[i][v] > PIANO_MAX_NOTE) {
        dst.polyNote[i][v] = PIANO_MAX_NOTE;
      }
      dst.polyVel[i][v] = src.polyData[off + 1] & 0x7F;
      dst.polyAttr[i][v] = polyPackAttr(pb2 & 0x07, (pb2 >> 3) & 0x03, ((pb2 >> 5) & 0x07) + 1);
    }
  }
  dst.stepsIdx = (src.stepsIdx <= 3) ? src.stepsIdx : 2;
  dst.base = (src.base <= 5) ? src.base : 4;
  dst.baseMod = (src.baseMod <= 2) ? src.baseMod : 0;
  dst.dir = (src.dir <= 3) ? src.dir : 0;
  dst.ratLenIdx = (src.ratLenIdx <= 4) ? src.ratLenIdx : 3;
}

static PackedSeqPat streamPatBuf;

bool verifyPatchFileCRC(File& f, uint32_t& outMagic) {
  const size_t BSIZE = 256;
  size_t sz = f.size();
  if (sz < 8) return false;
  f.seek(0);
  if (f.read((uint8_t*)&outMagic, 4) != 4) return false;
  if (outMagic != PATCH_MAGIC && outMagic != PATCH_MAGIC_PAT5 && outMagic != PATCH_MAGIC_PAT4) return false;
  f.seek(0);
  uint32_t crc = 0xFFFFFFFFUL;
  size_t rem = sz - 4;
  uint8_t buf[BSIZE];
  while (rem > 0) {
    size_t n = (rem > BSIZE) ? BSIZE : rem;
    if (f.read(buf, n) != n) return false;
    crc = updateCRC32(crc, buf, n);
    rem -= n;
  }
  uint32_t fileCrc = 0;
  if (f.read((uint8_t*)&fileCrc, 4) != 4) return false;
  f.seek(0);
  return (~crc) == fileCrc;
}

void sanitizeLoadedRuntimeState(bool hasSongData) {
  if (curPatchName[0] == 0) strcpy(curPatchName, "init");
  if (internalBPM < 30 || internalBPM > 200) internalBPM = 120;
  if (scaleBase >= 12) scaleBase = 0;
  if (scaleType >= 13) scaleType = 0;
  for (int i = 0; i < LFO_COUNT; i++) {
    if (LFO_Div[i] > 14) LFO_Div[i] = 8;
    if (LFO_DivExt[i] > 2) LFO_DivExt[i] = 0;
    if (LFO_PhaseStart[i] > 4095) LFO_PhaseStart[i] = 0;
    if (LFO_Wave[i] > 5) LFO_Wave[i] = 2;
    if (LFO_Amp[i] > 4095) LFO_Amp[i] = 4095;
    if (LFO_Offset[i] > 4095) LFO_Offset[i] = 0;
    if (LFO_Retrigger[i] >= (4 + SEQ_COUNT)) LFO_Retrigger[i] = 3;
    phase[i] = (uint32_t)LFO_PhaseStart[i] << 20;
    lfoLastSeqCnt[i] = 0;
  }
  for (int i = 0; i < ENV_COUNT; i++) {
    for (int k = 0; k < 4; k++) {
      adsrHeld[i][k] = 0;
      if (adsrP[i][k] > 127) adsrP[i][k] = 40;
    }
    adsrGate[i] = false;
    adsrPrevGate[i] = false;
    adsrStage[i] = ENV_IDLE;
    adsrLevel[i] = 0;
    adsrOut[i] = 0;
    adsrLastSeqCnt[i] = 0;
    if (adsrIn[i].source > (2 + SEQ_COUNT)) adsrIn[i].source = 0;
    adsrRecalc(i);
  }
  for (int s = 0; s < SEQ_COUNT; s++) {
    seqFlush(s);
    if (seqRoute[s].mode > SEQ_MODE_DRUM) seqRoute[s].mode = SEQ_MODE_MONO;
    if (activePat[s] >= SEQ_PATTERNS) activePat[s] = 0;
    pendingPat[s] = -1;
    seqOSPlaying[s] = false;
    if (seqInSrc[s] > 3) seqInSrc[s] = 3;
    if (seqInCh[s] > 16) seqInCh[s] = 0;
    if (seqDrumMap[s] >= DRUMMAP_COUNT) seqDrumMap[s] = 0;
    seqRecMode[s] = 0;
    seqClearRecState(s);
    seqTranspose[s] = 0;
    seqSel[s] = 0;
    seqTgt12[s] = 0;
    seqOut12[s] = 0;
    seqNoteOnSeq[s] = 0;
    pianoDefGate[s] = 1;
    pianoDefGateMod[s] = 0;
    pianoDefVel[s] = 100;
    pianoDefRat[s] = 1;
    uint8_t defNote = (seqRoute[s].mode == SEQ_MODE_DRUM) ? 36 : 60;
    pianoKeyIdx[s] = seqNoteToKeyIdx(s, defNote);
    pianoViewBottom[s] = (pianoKeyIdx[s] >= 5) ? (pianoKeyIdx[s] - 5) : 0;
    seqClampView(s);
  }
  if (hasSongData) {
    for (int s = 0; s < SEQ_COUNT; s++) {
      for (int c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
        SongClip sc = songClips[s][c];
        if (sc.len32 == 0 || sc.start32 >= SONG_MAX_32) {
          songClips[s][c] = { 0, 0, 0, 0 };
        } else {
          if ((uint32_t)sc.start32 + sc.len32 > SONG_MAX_32) sc.len32 = (uint16_t)(SONG_MAX_32 - sc.start32);
          if (sc.pat >= SEQ_PATTERNS) sc.pat = 0;
          songClips[s][c] = sc;
        }
      }
    }
    if (songGridIdx >= SONG_GRID_COUNT) songGridIdx = 1;
    if (songInSrc > 3) songInSrc = 3;
    if (songInCh > 16) songInCh = 0;
    if (songTimeMode > 1) songTimeMode = 0;
    if (songLoopMode > 1) songLoopMode = 0;
  } else {
    setSongDefaults();
  }
  songRecMode = false;
  for (uint8_t s = 0; s < SEQ_COUNT; s++) songRecActive[s] = false;
  songCursor32 = 0;
  songViewStart32 = 0;
  songPlayTick = 0;
  for (int i = 0; i < LFO_COUNT + ENV_COUNT + SEQ_COUNT; i++) modLast[i] = -1;
  seqReset();
  updatePatchBanner();
}

bool streamLoadVerifiedPatch(File& f, uint32_t magic) {
  resetAllToPatchDefaults();
  uint8_t fileSeqCnt = (magic == PATCH_MAGIC) ? SEQ_COUNT : 4;
  uint32_t m = 0;
  f.read((uint8_t*)&m, 4);
  f.read((uint8_t*)curPatchName, PATCH_NAME_LEN + 1);
  curPatchName[PATCH_NAME_LEN] = 0;
  f.read((uint8_t*)&internalBPM, 2);
  f.read((uint8_t*)&scaleBase, 1);
  f.read((uint8_t*)&scaleType, 1);

  f.read((uint8_t*)lfoRoute, sizeof(OutRoute) * LFO_COUNT);
  f.read((uint8_t*)adsrRoute, sizeof(OutRoute) * ENV_COUNT);
  f.read((uint8_t*)seqRoute, sizeof(OutRoute) * fileSeqCnt);
  f.read((uint8_t*)adsrIn, sizeof(InRoute) * ENV_COUNT);

  for (int i = 0; i < LFO_COUNT; i++) { uint8_t v = 0; f.read(&v, 1); LFO_Sync[i] = (v != 0); }
  f.read((uint8_t*)LFO_Freq, sizeof(float) * LFO_COUNT);
  f.read((uint8_t*)LFO_Div, LFO_COUNT);
  f.read((uint8_t*)LFO_DivExt, LFO_COUNT);
  f.read((uint8_t*)LFO_PhaseStart, sizeof(uint16_t) * LFO_COUNT);
  f.read((uint8_t*)LFO_Wave, LFO_COUNT);
  f.read((uint8_t*)LFO_Amp, sizeof(uint16_t) * LFO_COUNT);
  f.read((uint8_t*)LFO_Offset, sizeof(uint16_t) * LFO_COUNT);
  f.read((uint8_t*)LFO_Retrigger, LFO_COUNT);

  f.read((uint8_t*)adsrP, ENV_COUNT * 4);
  f.read((uint8_t*)adsrCurve, ENV_COUNT);
  f.read((uint8_t*)adsrSpeed, ENV_COUNT);

  f.read((uint8_t*)activePat, fileSeqCnt);
  for (uint8_t s = 0; s < fileSeqCnt; s++) {
    uint8_t v = 0; f.read(&v, 1);
    seqRestartTrig[s] = v & 1; seqOneShot[s] = (v >> 1) & 1;
  }
  f.read((uint8_t*)seqInSrc, fileSeqCnt);
  f.read((uint8_t*)seqInCh, fileSeqCnt);
  f.read((uint8_t*)seqDrumMap, fileSeqCnt);

  for (uint8_t s = 0; s < fileSeqCnt; s++) {
    for (uint8_t pat = 0; pat < SEQ_PATTERNS; pat++) {
      if (f.read((uint8_t*)&streamPatBuf, sizeof(PackedSeqPat)) != sizeof(PackedSeqPat)) return false;
      unpackSeqPattern(streamPatBuf, seqPat[s][pat]);
    }
  }
  for (uint8_t s = 0; s < fileSeqCnt; s++) {
    if (f.read((uint8_t*)songClips[s], sizeof(SongClip) * SONG_CLIPS_PER_SEQ) != sizeof(SongClip) * SONG_CLIPS_PER_SEQ) return false;
  }
  f.read((uint8_t*)&songGridIdx, 1);
  f.read((uint8_t*)&songInSrc, 1);
  f.read((uint8_t*)&songInCh, 1);
  f.read((uint8_t*)&songTimeMode, 1);
  f.read((uint8_t*)&songLoopMode, 1);

  sanitizeLoadedRuntimeState(magic == PATCH_MAGIC || magic == PATCH_MAGIC_PAT5);
  return true;
}

bool streamWritePatch(File& f) {
  uint32_t crc = 0xFFFFFFFFUL;
  auto wr = [&](const void* ptr, size_t len) -> bool {
    if (f.write((const uint8_t*)ptr, len) != len) return false;
    crc = updateCRC32(crc, (const uint8_t*)ptr, len);
    return true;
  };

  uint32_t magic = PATCH_MAGIC;
  char nameBuf[PATCH_NAME_LEN + 1];
  memset(nameBuf, 0, sizeof(nameBuf));
  strncpy(nameBuf, curPatchName, PATCH_NAME_LEN);
  uint16_t bpm = internalBPM;
  uint8_t sb = scaleBase;
  uint8_t st = scaleType;

  if (!wr(&magic, 4) || !wr(nameBuf, sizeof(nameBuf)) || !wr(&bpm, 2) || !wr(&sb, 1) || !wr(&st, 1)) return false;
  if (!wr(lfoRoute, sizeof(OutRoute) * LFO_COUNT)) return false;
  if (!wr(adsrRoute, sizeof(OutRoute) * ENV_COUNT)) return false;
  if (!wr(seqRoute, sizeof(OutRoute) * SEQ_COUNT)) return false;
  if (!wr(adsrIn, sizeof(InRoute) * ENV_COUNT)) return false;

  for (int i = 0; i < LFO_COUNT; i++) { uint8_t v = LFO_Sync[i] ? 1 : 0; if (!wr(&v, 1)) return false; }
  if (!wr(LFO_Freq, sizeof(float) * LFO_COUNT)) return false;
  if (!wr(LFO_Div, LFO_COUNT) || !wr(LFO_DivExt, LFO_COUNT)) return false;
  if (!wr(LFO_PhaseStart, sizeof(uint16_t) * LFO_COUNT)) return false;
  if (!wr(LFO_Wave, LFO_COUNT)) return false;
  if (!wr(LFO_Amp, sizeof(uint16_t) * LFO_COUNT)) return false;
  if (!wr(LFO_Offset, sizeof(uint16_t) * LFO_COUNT)) return false;
  if (!wr(LFO_Retrigger, LFO_COUNT)) return false;

  if (!wr(adsrP, ENV_COUNT * 4) || !wr(adsrCurve, ENV_COUNT) || !wr(adsrSpeed, ENV_COUNT)) return false;

  for (uint8_t s = 0; s < SEQ_COUNT; s++) { uint8_t v = activePat[s]; if (!wr(&v, 1)) return false; }
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    uint8_t v = (seqRestartTrig[s] & 1) | ((seqOneShot[s] & 1) << 1);
    if (!wr(&v, 1)) return false;
  }
  if (!wr(seqInSrc, SEQ_COUNT) || !wr(seqInCh, SEQ_COUNT) || !wr(seqDrumMap, SEQ_COUNT)) return false;

  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    for (uint8_t pat = 0; pat < SEQ_PATTERNS; pat++) {
      packSeqPattern(seqPat[s][pat], streamPatBuf);
      if (!wr(&streamPatBuf, sizeof(PackedSeqPat))) return false;
    }
  }
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    if (!wr(songClips[s], sizeof(SongClip) * SONG_CLIPS_PER_SEQ)) return false;
  }
  if (!wr(&songGridIdx, 1) || !wr(&songInSrc, 1) || !wr(&songInCh, 1) || !wr(&songTimeMode, 1) || !wr(&songLoopMode, 1)) return false;

  uint32_t finalCrc = ~crc;
  return f.write((const uint8_t*)&finalCrc, 4) == 4;
}

void applyPatchToCurrent(const PatchData& p) {
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    seqFlush(s);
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

  strncpy(curPatchName, p.name, PATCH_NAME_LEN);
  curPatchName[PATCH_NAME_LEN] = 0;
  if (curPatchName[0] == 0) {
    strcpy(curPatchName, "init");
  }

  internalBPM = (p.internalBPM >= 30 && p.internalBPM <= 200) ? p.internalBPM : 120;
  scaleBase = (p.scaleBase < 12) ? p.scaleBase : 0;
  scaleType = (p.scaleType < 13) ? p.scaleType : 0;

  for (int i = 0; i < LFO_COUNT; i++) {
    lfoRoute[i] = p.lfoRoute[i];
    LFO_Sync[i] = p.lfoSync[i] != 0;
    LFO_Freq[i] = p.lfoFreq[i];
    LFO_Div[i] = (p.lfoDiv[i] <= 14) ? p.lfoDiv[i] : 8;
    LFO_DivExt[i] = (p.lfoDivExt[i] <= 2) ? p.lfoDivExt[i] : 0;
    LFO_PhaseStart[i] = (p.lfoPhaseStart[i] <= 4095) ? p.lfoPhaseStart[i] : 0;
    LFO_Wave[i] = (p.lfoWave[i] <= 5) ? p.lfoWave[i] : 2;
    LFO_Amp[i] = (p.lfoAmp[i] <= 4095) ? p.lfoAmp[i] : 4095;
    LFO_Offset[i] = (p.lfoOffset[i] <= 4095) ? p.lfoOffset[i] : 0;
    LFO_Retrigger[i] = (p.lfoRetrigger[i] < (4 + SEQ_COUNT)) ? p.lfoRetrigger[i] : 3;
    phase[i] = (uint32_t)LFO_PhaseStart[i] << 20;
    lfoLastSeqCnt[i] = 0;
  }
  for (int i = 0; i < ENV_COUNT; i++) {
    adsrRoute[i] = p.adsrRoute[i];
    adsrIn[i] = p.adsrIn[i];
    if (adsrIn[i].source > (2 + SEQ_COUNT)) {
      adsrIn[i].source = 0;
    }
    for (int k = 0; k < 4; k++) {
      adsrP[i][k] = (p.adsrP[i][k] <= 127) ? p.adsrP[i][k] : 40;
    }
    adsrCurve[i] = p.adsrCurve[i] ? 1 : 0;
    adsrSpeed[i] = p.adsrSpeed[i] ? 1 : 0;
    adsrRecalc(i);
  }
  for (int s = 0; s < SEQ_COUNT; s++) {
    seqRoute[s] = p.seqRoute[s];
    if (seqRoute[s].mode > SEQ_MODE_DRUM) {
      seqRoute[s].mode = SEQ_MODE_MONO;
    }
    activePat[s] = (p.activePat[s] < SEQ_PATTERNS) ? p.activePat[s] : 0;
    pendingPat[s] = -1;
    seqRestartTrig[s] = p.seqRestartTrig[s] & 1;
    seqOneShot[s] = (p.seqRestartTrig[s] >> 1) & 1;
    seqOSPlaying[s] = false;
    seqInSrc[s] = (p.seqInSrc[s] <= 3) ? p.seqInSrc[s] : 3;
    seqInCh[s] = (p.seqInCh[s] <= 16) ? p.seqInCh[s] : 0;
    seqDrumMap[s] = (p.seqDrumMap[s] < DRUMMAP_COUNT) ? p.seqDrumMap[s] : 0;
    for (int pat = 0; pat < SEQ_PATTERNS; pat++) {
      unpackSeqPattern(p.seqPat[s][pat], seqPat[s][pat]);
    }
    seqRecMode[s] = 0;
    seqClearRecState(s);
    seqTranspose[s] = 0;
    seqSel[s] = 0;
    seqTgt12[s] = 0;
    seqOut12[s] = 0;
    seqNoteOnSeq[s] = 0;
    pianoDefGate[s] = 1;
    pianoDefGateMod[s] = 0;
    pianoDefVel[s] = 100;
    pianoDefRat[s] = 1;
    uint8_t defNote = (seqRoute[s].mode == SEQ_MODE_DRUM) ? 36 : 60;
    pianoKeyIdx[s] = seqNoteToKeyIdx(s, defNote);
    pianoViewBottom[s] = (pianoKeyIdx[s] >= 5) ? (pianoKeyIdx[s] - 5) : 0;
    seqClampView(s);
  }

  if (p.magic == PATCH_MAGIC) {
    for (int s = 0; s < SEQ_COUNT; s++) {
      for (int c = 0; c < SONG_CLIPS_PER_SEQ; c++) {
        SongClip sc = p.songClips[s][c];
        if (sc.len32 == 0 || sc.start32 >= SONG_MAX_32) {
          songClips[s][c] = { 0, 0, 0, 0 };
        } else {
          if ((uint32_t)sc.start32 + sc.len32 > SONG_MAX_32) {
            sc.len32 = (uint16_t)(SONG_MAX_32 - sc.start32);
          }
          if (sc.pat >= SEQ_PATTERNS) {
            sc.pat = 0;
          }
          songClips[s][c] = sc;
        }
      }
    }
    songGridIdx = (p.songGridIdx < SONG_GRID_COUNT) ? p.songGridIdx : 1;
    songInSrc = (p.songInSrc <= 3) ? p.songInSrc : 3;
    songInCh = (p.songInCh <= 16) ? p.songInCh : 0;
    songTimeMode = (p.songTimeMode <= 1) ? p.songTimeMode : 0;
    songLoopMode = (p.songLoopMode <= 1) ? p.songLoopMode : 0;
  } else {
    setSongDefaults();
  }

  songRecMode = false;
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    songRecActive[s] = false;
  }
  songCursor32 = 0;
  songViewStart32 = 0;
  songPlayTick = 0;

  for (int i = 0; i < LFO_COUNT + ENV_COUNT + SEQ_COUNT; i++) {
    modLast[i] = -1;
  }
  seqReset();
  updatePatchBanner();
}

void clearBankIndexData(uint8_t b) {
  bankIdx[b].magic = BANK_IDX_MAGIC;
  for (uint8_t w = 0; w < 4; w++) {
    bankIdx[b].validBits[w] = 0;
  }
  for (uint8_t p = 0; p < PATCH_PER_BANK; p++) {
    strcpy(bankIdx[b].names[p], "init");
  }
}

bool isPatchValid(uint8_t b, uint8_t p) {
  return (bankIdx[b].validBits[p >> 5] & (1UL << (p & 31))) != 0;
}

void setPatchValid(uint8_t b, uint8_t p, bool v) {
  if (v) {
    bankIdx[b].validBits[p >> 5] |= (1UL << (p & 31));
  } else {
    bankIdx[b].validBits[p >> 5] &= ~(1UL << (p & 31));
  }
}

void makePatchPath(char* out, size_t n, uint8_t b, uint8_t p) {
  snprintf(out, n, "/%c/%03u.pat", 'A' + b, (unsigned)p);
}

void makeBankIdxPath(char* out, size_t n, uint8_t b) {
  snprintf(out, n, "/idx_%c.bin", 'A' + b);
}

bool saveBankIndex(uint8_t b) {
  if (!fsReady || b >= PATCH_BANKS) {
    return false;
  }
  char path[16];
  makeBankIdxPath(path, sizeof(path), b);
  File f = LittleFS.open(path, "w");
  if (!f) {
    return false;
  }
  size_t w = f.write((const uint8_t*)&bankIdx[b], sizeof(BankIndex));
  f.close();
  return w == sizeof(BankIndex);
}

bool loadBankIndex(uint8_t b) {
  if (!fsReady || b >= PATCH_BANKS) {
    return false;
  }
  char path[16];
  makeBankIdxPath(path, sizeof(path), b);
  if (!LittleFS.exists(path)) {
    return false;
  }
  File f = LittleFS.open(path, "r");
  if (!f) {
    return false;
  }
  size_t r = f.read((uint8_t*)&bankIdx[b], sizeof(BankIndex));
  f.close();
  return (r == sizeof(BankIndex)) && (bankIdx[b].magic == BANK_IDX_MAGIC);
}

bool saveSysConfig() {
  if (!fsReady) {
    return false;
  }
  SysConfig cfg;
  cfg.magic = SYS_CFG_MAGIC;
  cfg.syncSource = syncSource;
  cfg.clockResIdx = clockResIdx;
  cfg.thruSource = thruSource;
  cfg.thruTarget = thruTarget;
  cfg.midiInSel = midiInSel;
  for (int i = 0; i < DAC_COUNT; i++) {
    cfg.directCV[i] = directCV[i];
  }
  cfg.rgbBrightness = rgbBrightness;
  cfg.uiTheme = uiTheme;
  cfg.crc = calcCRC32((const uint8_t*)&cfg, sizeof(SysConfig) - sizeof(uint32_t));

  File f = LittleFS.open("/sys.bin", "w");
  if (!f) {
    return false;
  }
  size_t w = f.write((const uint8_t*)&cfg, sizeof(SysConfig));
  f.close();
  return w == sizeof(SysConfig);
}

void loadSysConfig() {
  if (!fsReady || !LittleFS.exists("/sys.bin")) {
    return;
  }
  SysConfig cfg;
  File f = LittleFS.open("/sys.bin", "r");
  if (!f) {
    return;
  }
  size_t r = f.read((uint8_t*)&cfg, sizeof(SysConfig));
  f.close();

  uint32_t crc = calcCRC32((const uint8_t*)&cfg, sizeof(SysConfig) - sizeof(uint32_t));
  if (r == sizeof(SysConfig) && cfg.magic == SYS_CFG_MAGIC && cfg.crc == crc) {
    if (cfg.syncSource <= 2) {
      syncSource = cfg.syncSource;
    }
    if (cfg.clockResIdx <= 2) {
      clockResIdx = cfg.clockResIdx;
    }
    if (cfg.thruSource <= 2) {
      thruSource = cfg.thruSource;
    }
    if (cfg.thruTarget <= 2) {
      thruTarget = cfg.thruTarget;
    }
    if (cfg.midiInSel <= 3) {
      midiInSel = cfg.midiInSel;
    }
    for (int i = 0; i < DAC_COUNT; i++) {
      if (cfg.directCV[i].source <= 2) {
        directCV[i].source = cfg.directCV[i].source;
      }
      if (cfg.directCV[i].cc <= 127) {
        directCV[i].cc = cfg.directCV[i].cc;
      }
      if (cfg.directCV[i].ch >= 1 && cfg.directCV[i].ch <= 16) {
        directCV[i].ch = cfg.directCV[i].ch;
      }
    }
    if (cfg.rgbBrightness <= 127) {
      rgbBrightness = cfg.rgbBrightness;
    }
    if (cfg.uiTheme <= 1) {
      uiTheme = cfg.uiTheme;
    }
  }
}

void initPatchStorage() {
  fsReady = LittleFS.begin();
  if (!fsReady) {
    LittleFS.format();
    fsReady = LittleFS.begin();
  }
  for (uint8_t b = 0; b < PATCH_BANKS; b++) {
    if (!loadBankIndex(b)) {
      clearBankIndexData(b);
      if (fsReady) {
        saveBankIndex(b);
      }
    }
  }
  loadSysConfig();
  loadDrumMaps();
  loadDrumPatIndex();
}

bool fsSavePatch(uint8_t b, uint8_t p) {
  if (!fsReady) {
    return false;
  }
  char dirPath[4];
  snprintf(dirPath, sizeof(dirPath), "/%c", 'A' + b);
  if (!LittleFS.exists(dirPath)) {
    LittleFS.mkdir(dirPath);
  }

  const int PLEN = 20;
  const int TPLEN = 28;
  char path[PLEN];
  makePatchPath(path, sizeof(path), b, p);

  char tmpPath[TPLEN];
  snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);
  File f = LittleFS.open(tmpPath, "w");
  if (!f) {
    return false;
  }
  bool ok = streamWritePatch(f);
  f.close();
  if (!ok) {
    LittleFS.remove(tmpPath);
    return false;
  }
  if (!LittleFS.rename(tmpPath, path)) {
    LittleFS.remove(path);
    if (!LittleFS.rename(tmpPath, path)) {
      return false;
    }
  }

  strncpy(bankIdx[b].names[p], curPatchName, PATCH_NAME_LEN);
  bankIdx[b].names[p][PATCH_NAME_LEN] = 0;
  setPatchValid(b, p, true);
  saveBankIndex(b);

  curBank = b;
  curPatch = p;
  selBank = b;
  selPatch = p;
  updatePatchBanner();
  return true;
}

bool fsLoadPatch(uint8_t b, uint8_t p) {
  if (!isPatchValid(b, p) || !fsReady) {
    resetAllToPatchDefaults();
    curBank = b;
    curPatch = p;
    updatePatchBanner();
    return true;
  }

  const int PLEN = 20;
  char path[PLEN];
  makePatchPath(path, sizeof(path), b, p);
  File f = LittleFS.open(path, "r");
  if (!f) {
    resetAllToPatchDefaults();
    curBank = b;
    curPatch = p;
    updatePatchBanner();
    return false;
  }
  uint32_t magic = 0;
  bool ok = verifyPatchFileCRC(f, magic) && streamLoadVerifiedPatch(f, magic);
  f.close();
  if (!ok) {
    resetAllToPatchDefaults();
    curBank = b;
    curPatch = p;
    updatePatchBanner();
    return false;
  }
  curBank = b;
  curPatch = p;
  updatePatchBanner();
  return true;
}

bool fsInitBank(uint8_t b) {
  if (!fsReady || b >= PATCH_BANKS) {
    return false;
  }
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    seqFlush(s);
  }

  char path[20];
  for (uint8_t p = 0; p < PATCH_PER_BANK; p++) {
    if (isPatchValid(b, p)) {
      makePatchPath(path, sizeof(path), b, p);
      if (LittleFS.exists(path)) {
        LittleFS.remove(path);
      }
      setPatchValid(b, p, false);
    }
    strcpy(bankIdx[b].names[p], "init");
    rp2040.wdt_reset();
  }
  bool ok = saveBankIndex(b);
  if (curBank == b) {
    resetAllToPatchDefaults();
  }
  return ok;
}

bool fsInitAll() {
  for (uint8_t s = 0; s < SEQ_COUNT; s++) {
    seqFlush(s);
  }
  rp2040.wdt_reset();
  if (fsReady) {
    LittleFS.format();
    fsReady = LittleFS.begin();
  }
  rp2040.wdt_reset();
  for (uint8_t b = 0; b < PATCH_BANKS; b++) {
    clearBankIndexData(b);
    if (fsReady) {
      saveBankIndex(b);
    }
    rp2040.wdt_reset();
  }
  resetDrumMapsToDefault();
  clearDrumPatIndexData();
  if (fsReady) {
    saveSysConfig();
    saveDrumMaps();
    saveDrumPatIndex();
  }
  resetAllToPatchDefaults();
  curBank = 0;
  curPatch = 0;
  selBank = 0;
  selPatch = 0;
  updatePatchBanner();
  return fsReady;
}

// ==================== ASYNC CHUNKED PATCH LOAD (Jitter-frei) ====================

enum AsyncLoadState : uint8_t {
  ALOAD_IDLE = 0,
  ALOAD_READING,
  ALOAD_APPLY
};

static AsyncLoadState aLoadState = ALOAD_IDLE;
static File aLoadFile;
static size_t aLoadOffset = 0;
static size_t aLoadTotal = 0;
static uint32_t aLoadCrc = 0xFFFFFFFFUL;
static uint32_t aLoadMagic = 0;
static uint8_t aLoadBank = 0;
static uint8_t aLoadPatch = 0;

void finishAsyncLoad(bool success) {
  if (aLoadFile) {
    aLoadFile.close();
  }
  aLoadState = ALOAD_IDLE;
  if (!success) {
    resetAllToPatchDefaults();
    curBank = aLoadBank;
    curPatch = aLoadPatch;
    updatePatchBanner();
  }
  uiReloadFlag = true;
  fsLastDoneCmd = FS_LOAD;
  fsResult = success ? 1 : -1;
  fsCmd = FS_NONE;
  __dmb();
  fsDone = true;
}

void stepAsyncPatchLoad() {
  if (aLoadState == ALOAD_IDLE) {
    aLoadBank = fsArgBank;
    aLoadPatch = fsArgPatch;

    if (!isPatchValid(aLoadBank, aLoadPatch) || !fsReady) {
      finishAsyncLoad(true);
      return;
    }

    const int PLEN = 20;
    char path[PLEN];
    makePatchPath(path, sizeof(path), aLoadBank, aLoadPatch);
    aLoadFile = LittleFS.open(path, "r");
    if (!aLoadFile || aLoadFile.size() < 8) {
      finishAsyncLoad(false);
      return;
    }
    if (aLoadFile.read((uint8_t*)&aLoadMagic, 4) != 4) {
      finishAsyncLoad(false);
      return;
    }
    if (aLoadMagic != PATCH_MAGIC && aLoadMagic != PATCH_MAGIC_PAT5 && aLoadMagic != PATCH_MAGIC_PAT4) {
      finishAsyncLoad(false);
      return;
    }
    aLoadFile.seek(0);
    aLoadTotal = aLoadFile.size() - 4;
    aLoadOffset = 0;
    aLoadCrc = 0xFFFFFFFFUL;
    aLoadState = ALOAD_READING;
    return;
  }

  if (aLoadState == ALOAD_READING) {
    const size_t CHUNK_SIZE = 256;
    uint8_t chunk[CHUNK_SIZE];
    size_t rem = aLoadTotal - aLoadOffset;
    size_t toRead = (rem > CHUNK_SIZE) ? CHUNK_SIZE : rem;

    if (aLoadFile.read(chunk, toRead) != toRead) {
      finishAsyncLoad(false);
      return;
    }
    aLoadCrc = updateCRC32(aLoadCrc, chunk, toRead);
    aLoadOffset += toRead;

    if (aLoadOffset >= aLoadTotal) {
      uint32_t fileCrc = 0;
      if (aLoadFile.read((uint8_t*)&fileCrc, 4) != 4 || (~aLoadCrc) != fileCrc) {
        finishAsyncLoad(false);
        return;
      }
      aLoadFile.seek(0);
      aLoadState = ALOAD_APPLY;
    }
    return;
  }

  if (aLoadState == ALOAD_APPLY) {
    bool ok = streamLoadVerifiedPatch(aLoadFile, aLoadMagic);
    aLoadFile.close();
    if (!ok) {
      finishAsyncLoad(false);
      return;
    }
    curBank = aLoadBank;
    curPatch = aLoadPatch;
    updatePatchBanner();
    finishAsyncLoad(true);
  }
}

void handleFsRequests() {
  uint8_t cmd = fsCmd;
  if (cmd == FS_NONE) {
    return;
  }

  // Schreib- und Löschbefehle im Flash halten auf dem RP2040 beide Cores an -> Nur im Stop erlauben!
  bool isWriteCmd = (cmd == FS_SAVE || cmd == FS_INIT_BANK || cmd == FS_INIT_ALL ||
                     cmd == FS_SAVE_SYS || cmd == FS_SAVE_DRUMMAPS ||
                     cmd == FS_SAVE_DRUMPAT || cmd == FS_RENAME_DRUMPAT);

  if (isWriteCmd && seqIsClockActive()) {
    fsLastDoneCmd = cmd;
    fsResult = -2; // Code -2 = "Nur im Stop!"
    fsCmd = FS_NONE;
    __dmb();
    fsDone = true;
    return;
  }

  // FS_LOAD läuft nicht-blockierend in kleinen Chunks
  if (cmd == FS_LOAD) {
    stepAsyncPatchLoad();
    return;
  }

  bool ok = false;
  if (cmd == FS_SAVE) {
    ok = fsSavePatch(fsArgBank, fsArgPatch);
  } else if (cmd == FS_INIT_PATCH) {
    resetAllToPatchDefaults();
    ok = true;
  } else if (cmd == FS_INIT_BANK) {
    ok = fsInitBank(fsArgBank);
  } else if (cmd == FS_INIT_ALL) {
    ok = fsInitAll();
  } else if (cmd == FS_SAVE_SYS) {
    ok = saveSysConfig() && saveDrumMaps() && saveDrumPatIndex();
  } else if (cmd == FS_SAVE_DRUMMAPS) {
    ok = saveDrumMaps();
  } else if (cmd == FS_LOAD_DRUMPAT) {
    ok = fsLoadDrumPat(fsArgBank, fsArgPatch);
    if (ok) {
      seqResync(fsArgBank);
    }
  } else if (cmd == FS_SAVE_DRUMPAT) {
    ok = fsSaveDrumPat(fsArgBank, fsArgPatch);
  } else if (cmd == FS_RENAME_DRUMPAT) {
    ok = fsRenameDrumPat(fsArgPatch);
  }

  fsLastDoneCmd = cmd;
  fsResult = ok ? 1 : -1;
  fsCmd = FS_NONE;
  __dmb();
  fsDone = true;
}
