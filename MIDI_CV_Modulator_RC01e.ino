/*
 MIDI CV Modulator - RC01e
 (Song Mode mit Timeline, Multi-Insert, Mute, MIDI-Record C2-F2, Song Settings, Tempo & Violet-LED)

 Wichtig:
 In der TFT_eSPI in Datei User_Setup_Select.h
  #include <User_Setups/Setup_ILI9341_SPI2_MD.h>
  aktivieren!
 Flash Size Einstellung (Arduino Pico Core):
  z. B. 16MB (Sketch: 8MB, FS: 8MB)
*/

#include "MIDIUSB.h"
#include <USB.h>
#include <CoreMutex.h>
#include <Wire.h>
#include <LittleFS.h>
#include "MD_MCP23017.h"
#include "MD_MCP_DAC.h"
#include <TFT_eSPI.h>
#include "MD_EEncoder.h"
#include <hardware/timer.h>
#include <hardware/pio.h>
#include <hardware/clocks.h>

#include "AppConfig.h"
#include "pattern.h"
#include "Engine.h"
#include "PatchStorage.h"
#include "UI_Menus.h"
#include "UI_Home.h"
#include "UI_Screens.h"
#include "UI_Song.h"

// ==================== NAVIGATION ====================

void pressScreenButton(ScreenState s) {
  uint8_t page = 0;
  uint8_t maxPages = (s == SCREEN_STEPSEQ) ? SEQ_COUNT : 4;
  if (s == SCREEN_SYSTEM || s == SCREEN_SONG) {
    page = 0;
  } else {
    if (currentScreen == s) {
      page = (currentPage + 1) % maxPages;
    } else {
#if SCREEN_ENTER_REMEMBER_PAGE
      page = screenPage[s];
#else
      page = 0;
#endif
    }
  }
  currentScreen = s;
  currentPage = page;
  if (s < 4) {
    screenPage[s] = page;
  }
  lfoSubPage = false;
  adsrSubPage = false;
  seqSubPage = 0;
  songSubPage = 0;
  initCurrentScreen();
}

void handleButton4Toggle() {
  if (currentScreen == SCREEN_SONG) {
    songStopRecording();
    songModeActive = false;
    seqReset();
    pressScreenButton(SCREEN_SYSTEM);
  } else if (currentScreen == SCREEN_SYSTEM) {
    songModeActive = true;
    songPlayTick = (uint32_t)songCursor32 * 12UL;
    seqReset();
    pressScreenButton(SCREEN_SONG);
  } else {
    if (songModeActive) {
      pressScreenButton(SCREEN_SONG);
    } else {
      pressScreenButton(SCREEN_SYSTEM);
    }
  }
}

void handleNavigation() {
  bool onHomePopup = (currentScreen == SCREEN_SYSTEM && currentPage == 0)
                  && (loadConfirmMode || saveMenuMode || nameMode || initMenuMode || fsPending);
  bool onGlobalConfirm = (currentScreen == SCREEN_SYSTEM && currentPage == 3 && globalSaveConfirm);
  bool onSeqModal = (currentScreen == SCREEN_STEPSEQ)
                  && (seqDelConfirm || seqCopyMode || seqShiftMode || seqInitConfirm || seqTranspMode ||
                      drumBtn9Open || drumTrnspOpen || drumTrnspPatOpen || drumNameOpen ||
                      drumHubOpen || drumMapMenuOpen || drumMapEditOpen ||
                      drumPatMenuOpen || fsPending);
  bool onSongModal = (currentScreen == SCREEN_SONG)
                  && (songDelConfirm || songMultiOpen);
  if (onHomePopup || onGlobalConfirm || onSeqModal || onSongModal) {
    return;
  }

  if (trigger_flag[4]) {
    trigger_flag[4] = 0;
    handleButton4Toggle();
    return;
  }
  if (trigger_flag[5]) {
    trigger_flag[5] = 0;
    pressScreenButton(SCREEN_LFO);
  }
  if (trigger_flag[6]) {
    trigger_flag[6] = 0;
    pressScreenButton(SCREEN_ADSR);
  }
  if (trigger_flag[7]) {
    trigger_flag[7] = 0;
    pressScreenButton(SCREEN_STEPSEQ);
  }

  if (currentScreen == SCREEN_SYSTEM && trigger_flag[15]) {
    trigger_flag[15] = 0;
    currentPage = (currentPage + 1) % 4;
    screenPage[SCREEN_SYSTEM] = currentPage;
    initCurrentScreen();
    return;
  }

  if (syncSource == SYNC_INTERN) {
    if (trigger_flag[1]) {
      trigger_flag[1] = 0;
      if (songModeActive) {
        if (internalRunning) {
          songTransportStop(false);
        } else {
          songTransportStop(true);
        }
      } else {
        globalTransportStop();
      }
    }
    if (trigger_flag[3]) {
      trigger_flag[3] = 0;
      if (songModeActive) {
        songTransportStart();
      } else {
        globalTransportStart();
      }
    }
  } else {
    trigger_flag[1] = 0;
    trigger_flag[3] = 0;
  }
}

void initCurrentScreen() {
  for (int i = 0; i < 16; i++) {
    if (i < 4 || i > 7) {
      trigger_flag[i] = 0;
    }
    release_flag[i] = 0;
  }
  encLock();
  for (int i = 0; i < ENCODER_Count; i++) {
    encValueChangeFlag[i] = false;
    enc_stepOnly[i] = false;
  }
  encUnlock();

  loadConfirmMode = false;
  saveMenuMode = false;
  nameMode = false;
  nameConfirm = false;
  initMenuMode = false;
  initMenuConfirm = false;
  globalSaveConfirm = false;
  seqDelConfirm = false;
  seqCopyMode = false;
  seqShiftMode = false;
  seqInitConfirm = false;
  seqTranspMode = false;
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
  drumPatPostAction = 0;
  songDelConfirm = false;
  songMultiOpen = false;

  switch (currentScreen) {
    case SCREEN_SYSTEM:
      initSystemScreen();
      break;
    case SCREEN_LFO:
      activeLFO = currentPage;
      initLFOScreen();
      break;
    case SCREEN_ADSR:
      activeADSR = currentPage;
      initADSRScreen();
      break;
     case SCREEN_STEPSEQ:
      activeSeq = currentPage;
      for (uint8_t k = 0; k < SEQ_COUNT; k++) {
        if (k != activeSeq && seqRecMode[k] == 1) {
          const OutRoute& r = seqRoute[k];
          if (r.target == TGT_USB || r.target == TGT_HW) {
            uint8_t m = seqRoute[k].mode;
            if (recActive[k]) {
              uint8_t outNote = (m == SEQ_MODE_DRUM) ? recNote[k] : quantizeScaleDown(recNote[k]);
              seqSendNote(r.target, r.ch, outNote, 0, false);
            }
            for (uint8_t rv = 0; rv < SEQ_POLY_VOICES; rv++) {
              if (polyRec[k][rv].active) {
                uint8_t outNote = (m == SEQ_MODE_DRUM) ? polyRec[k][rv].note : quantizeScaleDown(polyRec[k][rv].note);
                seqSendNote(r.target, r.ch, outNote, 0, false);
              }
            }
          }
          seqRecMode[k] = 0;
          seqClearRecState(k);
        }
      }
      initStepSeqScreen();
      break;
    case SCREEN_SONG:
      initSongScreen();
      break;
    default:
      break;
  }
}

// ==================== SETUP / LOOPS ====================

void setup() {
  // Muss vor dem ersten USB-MIDI-Zugriff stehen: begin() sperrt USB.mutex selbst und
  // wuerde aus usbMidiRead()/usbMidiWrite() heraus haengen bleiben.
  MidiUSB.begin();
  Wire.begin();
  Wire.setClock(400000);
  Wire.setTimeout(10, true);
  SPI.begin();
  MCP.begin(DAC_SSpin);
  MCP.setSPIspeed(20000000);
  MCP.setExclusiveSPI(true);
  initRgbLed();

  Serial1.setFIFOSize(256);
  Serial1.begin(31250);
  hwQInit();

  for (int i = 0; i < LFO_COUNT + ENV_COUNT + SEQ_COUNT; i++) {
    modLast[i] = -1;
  }

  setGlobalDefaults();
  resetAllToPatchDefaults();
  initPatchStorage();
  fsLoadPatch(0, 0);
  buildMenus();

  initMCP23017();
  pinMode(MCP23017_INT_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(MCP23017_INT_PIN), MCP23017_IRQ, FALLING);

  for (int i = 0; i < ENCODER_Count; i++) {
    encoders[i]->setEncoderHandler(encoderHandlers[i]);
    encoders[i]->setAcceleration(false);
    encoders[i]->setDebounceInterval(5);
    enc_currentValue[i] = 0;
    enc_lastValue[i] = 0;
    enc_minValue[i] = 0;
    enc_maxValue[i] = 4095;
    enc_stepOnly[i] = false;
    encLastTickMs[i] = 0;
    encFastSteps[i] = 0;
    encLastDir[i] = 0;
  }
  add_repeating_timer_us(-1000, encoderTimerCallback, NULL, &encoderTimer);

  coreReady = true;
  lastCore1BeatMs = millis();
  rp2040.wdt_begin(8000);
}

void setup1() {
  initSineTable();
  while (!coreReady) {
    delay(1);
  }
  add_repeating_timer_us(100, lfoCallback, NULL, &lfoTimer);

  tft.init();
  tft.setRotation(3);
  tft.fillScreen(thBg());
  tft.setTextColor(thMap(TFT_YELLOW), thBg());
  tft.setTextFont(4);
  tft.setCursor(10, 100);
  tft.print("Diro CV-Modulator");
  delay(1000);
  drawnKind = DK_NONE;

#if DEBUGMODE
  if (mcp_lastState & (1 << 8)) {
    currentScreen = SCREEN_DEBUG;
    initDebugScreen();
    return;
  }
#endif

  currentScreen = SCREEN_SYSTEM;
  currentPage = 0;
  initCurrentScreen();
}

void loop() {
  if (pendingLoadActive && !seqIsClockActive() && fsCmd == FS_NONE) {
    pendingLoadActive = false;
    fsArgBank = pendingLoadBank;
    fsArgPatch = pendingLoadPatch;
    fsDone = false;
    __dmb();
    fsCmd = FS_LOAD;
  }

  handleFsRequests();
  pollUsbMidi();
  pollHwMidi();
 
  static uint32_t lastFreqUpdate = 0;
  uint32_t nowUs = micros();
  if (nowUs - lastFreqUpdate >= 2000) {
    lastFreqUpdate = nowUs;
    updateFrequencies();
  }

  handleMCP();
  sendModulationMidi();

  uint32_t nowMs = millis();

  static uint8_t lastSyncSrc = 255;
  static uint8_t lastClockRes = 255;
  if (syncSource != lastSyncSrc || clockResIdx != lastClockRes) {
    lastSyncSrc = syncSource;
    lastClockRes = clockResIdx;
    onSyncConfigChanged();
  }

  if (syncSource == SYNC_INTERN) {
    static uint16_t lastBpmForQ = 0;
    if (internalBPM != lastBpmForQ) {
      lastBpmForQ = internalBPM;
      quarterNoteTime = 60.0f / (float)internalBPM;
    }
  }
  seqClockUpdate();
  hwTxPump();

  if (usbDirty) {
    lastUsbFlushMs = nowMs;
   usbMidiFlush();
  }
  updateRgbLed();

  uint32_t beat = core1Heartbeat;
  if (beat != lastCore1BeatSeen) {
    lastCore1BeatSeen = beat;
    lastCore1BeatMs = nowMs;
    rp2040.wdt_reset();
  } else if ((fsPending && (uint32_t)(nowMs - lastCore1BeatMs) < 15000)
             || (uint32_t)(nowMs - lastCore1BeatMs) < 3000) {
    rp2040.wdt_reset();
  }
}

void loop1() {
  core1Heartbeat++;

#if DEBUGMODE
  if (currentScreen == SCREEN_DEBUG) {
    handleDebugScreen();
    return;
  }
#endif

  if (feedbackActive) {
    bool anyBtn = false;
    for (int i = 0; i < 16; i++) {
      if (trigger_flag[i]) {
        anyBtn = true;
        break;
      }
    }
    if (anyBtn || (int32_t)(millis() - feedbackUntil) >= 0) {
      feedbackActive = false;
      drawnKind = DK_NONE;
      initCurrentScreen();
    } else {
      return;
    }
  }

  if (uiReloadFlag) {
    uiReloadFlag = false;
    if (!(currentScreen == SCREEN_SYSTEM && currentPage == 0)) {
      fsDone = false;
      drawnKind = DK_NONE;
      initCurrentScreen();
    }
  }

  handleNavigation();

  switch (currentScreen) {
    case SCREEN_SYSTEM:
      handleSystemScreen();
      break;
    case SCREEN_LFO:
      handleLFOScreen();
      break;
    case SCREEN_ADSR:
      handleADSRScreen();
      break;
    case SCREEN_STEPSEQ:
      handleSeqScreen();
      break;
    case SCREEN_SONG:
      handleSongScreen();
      break;
    default:
      break;
  }
}