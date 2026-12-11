#pragma once

// ==================== KONFIGURATION & HARDWARE ====================
#define DEBUGMODE 1
#define SCREEN_ENTER_REMEMBER_PAGE 0

#define MCP23017_ADDR 0x20
#define MCP23017_INT_PIN 28
#define DAC_SSpin 17
#define WS2812_PIN 23
#define SCREENWIDTH 320
#define SCREENHEIGHT 240

#define ENCODER_Count 5
#define ENCODER_0__PIN_A 2
#define ENCODER_0__PIN_B 3
#define ENCODER_1__PIN_A 6
#define ENCODER_1__PIN_B 7
#define ENCODER_2__PIN_A 8
#define ENCODER_2__PIN_B 9
#define ENCODER_3__PIN_A 21
#define ENCODER_3__PIN_B 20
#define ENCODER_4__PIN_A 27
#define ENCODER_4__PIN_B 26

#define SAMPLE_RATE 10000
#define TABLE_SIZE 256
#define INDEX_SHIFT 24

#define DAC_COUNT 2
#define LFO_COUNT 4
#define ENV_COUNT 4
#define SEQ_COUNT 6
#define SEQ_PATTERNS 8
#define SEQ_MAX_STEPS 64
#define SEQ_POLY_VOICES 6

#define BTN_CONFIRM   12
#define BTN_HOME_LOAD 8
#define BTN_HOME_SAVE 9
#define BTN_HOME_NAME 10
#define BTN_HOME_INIT 11

#define BTN_SEQ_CLEAR   0
#define BTN_SEQ_REC     2
#define BTN_SEQ_MUTE    8
#define BTN_SEQ_GATEMOD 9
#define BTN_SEQ_STEPS   10
#define BTN_SEQ_DIR     11
#define BTN_SEQ_PAT_PRV 13
#define BTN_SEQ_PAT_NXT 14
#define BTN_SEQ_SET     15

#define MAX_CLK_HIST 48
#define LFO_MENU_COUNT 2
#define ADSR_MAX 0x00FFFFFFUL

#define SEQ_PPQN 96
#define SEQ_PAGE_STEPS 16
#define PIANO_PAGE_STEPS 8
#define DRUM_PAGE_STEPS 16
#define SEQ_EV_MAX 192
#define TRANSPOSE_REF_NOTE 48
#define PIANO_MIN_NOTE 0
#define PIANO_MAX_NOTE 108
#define PIANO_VIS_ROWS 11

#define DRUMMAP_COUNT 20
#define DRUMMAP_USER_COUNT 19
#define DRUMMAP_NAME_LEN 12
#define DRUMMAP_NOTE_LEN 6
#define DRUMMAP_NOTES 128

#define DRUMPAT_PER_BANK 128
#define DRUMPAT_NAME_LEN 12
#define DRUMPAT_MAGIC 0x44504131UL
#define DRUMPAT_IDX_MAGIC 0x44504931UL

#define SONG_CLIPS_PER_SEQ 64
#define SONG_MAX_BARS 1024
#define SONG_MAX_32 (SONG_MAX_BARS * 32)
#define SONG_VIS_COLS 16
#define SONG_GRID_COUNT 12

#define SEQ_FRAME_X 4
#define SEQ_FRAME_Y 72
#define SEQ_FRAME_W 312
#define SEQ_FRAME_H 97
#define SEQ_BAR_Y 76
#define SEQ_BAR_H 72

#define GRID_Y0 194
#define GRID_ROW_H 23
#define GRID_COL_W 80

#define PATCH_BANKS 8
#define PATCH_PER_BANK 128
#define PATCH_NAME_LEN 16
#define PATCH_MAGIC_PAT4 0x50415434UL
#define PATCH_MAGIC_PAT5 0x50415435UL
#define PATCH_MAGIC 0x50415436UL
#define BANK_IDX_MAGIC 0x42494432UL
#define SYS_CFG_MAGIC 0x53595334UL
#define DRUMMAP_MAGIC 0x44524D31UL

// ==================== ENUMS & STRUCTS ====================

enum ScreenState {
  SCREEN_SYSTEM,
  SCREEN_LFO,
  SCREEN_ADSR,
  SCREEN_STEPSEQ,
  SCREEN_SONG,
  SCREEN_DEBUG
};

enum DrawKind {
  DK_NONE, DK_SYS_HOME, DK_MENU,
  DK_LFO, DK_LFO_ROUTE,
  DK_ADSR, DK_ADSR_ROUTE,
  DK_SEQ, DK_SEQ_PIANO, DK_SEQ_DRUM, DK_SEQ_SET, DK_SEQ_ROUTE,
  DK_DRUM_HUB, DK_DRUMMAP_MENU, DK_DRUMMAP_EDIT, DK_DRUMPAT_MENU,
  DK_SONG, DK_SONG_SET,
  DK_DEBUG
};

enum SyncSource { SYNC_INTERN, SYNC_USB, SYNC_MIDI };
enum MidiPort { PORT_USB = 0, PORT_HW = 1 };
enum RouteTarget { TGT_OFF, TGT_USB, TGT_HW, TGT_CV0, TGT_CV1 };
enum SeqMode { SEQ_MODE_MONO = 0, SEQ_MODE_CC = 1, SEQ_MODE_POLY = 2, SEQ_MODE_DRUM = 3 };
enum FsCmd {
  FS_NONE = 0,
  FS_LOAD,
  FS_SAVE,
  FS_INIT_PATCH,
  FS_INIT_BANK,
  FS_INIT_ALL,
  FS_SAVE_SYS,
  FS_SAVE_DRUMMAPS,
  FS_LOAD_DRUMPAT,
  FS_SAVE_DRUMPAT,
  FS_RENAME_DRUMPAT
};
enum LFOSelection { SEL_SYNC, SEL_TRIGGER };
enum { ENV_IDLE, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };

enum FieldId {
  F_PATCH = 12, F_HDR_MODE, F_HDR_STAT,
  F_TITLE, F_POS, F_LBL1, F_LBL2, F_BPM, F_SYNC, F_HINT, F_MODE, F_STOPPED,
  F_HOME_SEL, F_HOME_STAT,
  F_G00, F_G01, F_G02, F_G03, F_G10, F_G11, F_G12, F_G13,
  F_SEQ_PAT, F_SEQ_STEPS, F_SEQ_OUT, F_SEQ_ST, F_SEQ_DIR, F_SEQ_BASE, F_SEQ_MUTE, F_PIANO_STAT,
  F_SONG_ST, F_SONG_TIME, F_SONG_GRID, F_SONG_MODE,
  F_I1, F_I2, F_I3, F_I4, F_WAVE,
  F_INL, F_INV, F_OUTL, F_OUTV, F_FIELD_END
};
#define MAX_FIELDS F_FIELD_END

struct OutRoute {
  uint8_t target;
  uint8_t cc;
  uint8_t ch;
  uint8_t mode;
};

struct InRoute {
  uint8_t source;
  uint8_t cc;
  uint8_t ch;
};

struct MenuItem {
  const char* label;
  uint8_t* var;
  uint8_t minV;
  uint8_t maxV;
  const char* const* names;
  uint8_t offVal;
};

struct MenuState {
  uint8_t sel;
  uint8_t top;
  bool edit;
};

struct SeqPattern {
  uint8_t val[SEQ_MAX_STEPS];
  uint8_t gate[SEQ_MAX_STEPS];
  uint8_t gateMod[SEQ_MAX_STEPS];
  uint8_t vel[SEQ_MAX_STEPS];
  uint8_t ratN[SEQ_MAX_STEPS];
  uint8_t mute[SEQ_MAX_STEPS];
  uint8_t polyNote[SEQ_MAX_STEPS][SEQ_POLY_VOICES];
  uint8_t polyVel[SEQ_MAX_STEPS][SEQ_POLY_VOICES];
  uint8_t polyAttr[SEQ_MAX_STEPS][SEQ_POLY_VOICES];
  uint8_t stepsIdx;
  uint8_t base;
  uint8_t baseMod;
  uint8_t dir;
  uint8_t ratLenIdx;
};

struct SongClip {
  uint16_t start32;
  uint16_t len32;
  uint8_t pat;
  uint8_t flags;  // Bit 0: mute, Bits 1..3: lenMode
};

struct SeqEvent {
  uint32_t at;
  uint16_t len;
  uint8_t type;
  uint8_t note;
  uint8_t vel;
  uint8_t tgt;
  uint8_t ch;
};

struct PolyRecVoice {
  bool active;
  int8_t idx;
  uint8_t slot;
  uint8_t pat;
  uint8_t note;
  uint32_t startTick;
};

struct PackedSeqPat {
  uint8_t stepData[SEQ_MAX_STEPS * 3];
  uint8_t polyData[SEQ_MAX_STEPS * SEQ_POLY_VOICES * 3];
  uint8_t stepsIdx;
  uint8_t base;
  uint8_t baseMod;
  uint8_t dir;
  uint8_t ratLenIdx;
};

struct PatchData {
  uint32_t magic;
  char name[PATCH_NAME_LEN + 1];
  uint16_t internalBPM;
  uint8_t scaleBase;
  uint8_t scaleType;
  OutRoute lfoRoute[LFO_COUNT];
  OutRoute adsrRoute[ENV_COUNT];
  OutRoute seqRoute[SEQ_COUNT];
  InRoute adsrIn[ENV_COUNT];
  uint8_t lfoSync[LFO_COUNT];
  float lfoFreq[LFO_COUNT];
  uint8_t lfoDiv[LFO_COUNT];
  uint8_t lfoDivExt[LFO_COUNT];
  uint16_t lfoPhaseStart[LFO_COUNT];
  uint8_t lfoWave[LFO_COUNT];
  uint16_t lfoAmp[LFO_COUNT];
  uint16_t lfoOffset[LFO_COUNT];
  uint8_t lfoRetrigger[LFO_COUNT];
  uint8_t adsrP[ENV_COUNT][4];
  uint8_t adsrCurve[ENV_COUNT];
  uint8_t adsrSpeed[ENV_COUNT];
  uint8_t activePat[SEQ_COUNT];
  uint8_t seqRestartTrig[SEQ_COUNT];
  uint8_t seqInSrc[SEQ_COUNT];
  uint8_t seqInCh[SEQ_COUNT];
  uint8_t seqDrumMap[SEQ_COUNT];
  PackedSeqPat seqPat[SEQ_COUNT][SEQ_PATTERNS];
  SongClip songClips[SEQ_COUNT][SONG_CLIPS_PER_SEQ];
  uint8_t songGridIdx;
  uint8_t songInSrc;
  uint8_t songInCh;
  uint8_t songTimeMode;
  uint8_t songLoopMode;
  uint8_t reserved[503];
  uint32_t crc;
};

struct BankIndex {
  uint32_t magic;
  uint32_t validBits[PATCH_PER_BANK / 32];
  char names[PATCH_PER_BANK][PATCH_NAME_LEN + 1];
};

struct SysConfig {
  uint32_t magic;
  uint8_t syncSource;
  uint8_t clockResIdx;
  uint8_t thruSource;
  uint8_t thruTarget;
  uint8_t midiInSel;
  InRoute directCV[DAC_COUNT];
  uint8_t rgbBrightness;
  uint8_t uiTheme;
  uint32_t crc;
};

struct DrumMap {
  char name[DRUMMAP_NAME_LEN + 1];
  char notes[DRUMMAP_NOTES][DRUMMAP_NOTE_LEN + 1];
};

struct DrumMapStore {
  uint32_t magic;
  DrumMap maps[DRUMMAP_USER_COUNT];
  uint32_t crc;
};

struct FixedDrumTrack {
  uint8_t note;
  uint8_t vel;
  uint32_t steps;
  uint32_t accent;
  uint32_t rat2;
};

struct FixedDrumPreset {
  char name[DRUMPAT_NAME_LEN + 1];
  uint8_t stepsIdx;
  uint8_t base;
  uint8_t baseMod;
  uint8_t trackCount;
  FixedDrumTrack trk[6];
};

struct DrumPatData {
  uint32_t magic;
  char name[DRUMPAT_NAME_LEN + 1];
  uint8_t stepsIdx;
  uint8_t base;
  uint8_t baseMod;
  uint8_t dir;
  uint8_t ratLenIdx;
  uint8_t polyData[SEQ_MAX_STEPS * SEQ_POLY_VOICES * 3];
  uint32_t crc;
};

struct DrumPatBankIndex {
  uint32_t magic;
  uint32_t validBits[DRUMPAT_PER_BANK / 32];
  char names[DRUMPAT_PER_BANK][DRUMPAT_NAME_LEN + 1];
};

// ==================== GLOBALE OBJEKTE & VARIABLEN ====================

MCP23017 mcp = MCP23017(MCP23017_ADDR);
MCP4922 MCP(&SPI);
TFT_eSPI tft = TFT_eSPI();

EEncoder encoder_0(ENCODER_0__PIN_A, ENCODER_0__PIN_B);
EEncoder encoder_1(ENCODER_1__PIN_A, ENCODER_1__PIN_B);
EEncoder encoder_2(ENCODER_2__PIN_A, ENCODER_2__PIN_B);
EEncoder encoder_3(ENCODER_3__PIN_A, ENCODER_3__PIN_B);
EEncoder encoder_4(ENCODER_4__PIN_A, ENCODER_4__PIN_B);
EEncoder* encoders[ENCODER_Count] = { &encoder_0, &encoder_1, &encoder_2, &encoder_3, &encoder_4 };

ScreenState currentScreen = SCREEN_SYSTEM;
uint8_t currentPage = 0;
uint8_t screenPage[4] = { 0, 0, 0, 0 };

volatile int enc_currentValue[ENCODER_Count];
volatile int enc_lastValue[ENCODER_Count];
int enc_minValue[ENCODER_Count];
int enc_maxValue[ENCODER_Count];
volatile bool encValueChangeFlag[ENCODER_Count];
bool enc_stepOnly[ENCODER_Count];
uint32_t encLastTickMs[ENCODER_Count];
uint8_t encFastSteps[ENCODER_Count];
int8_t encLastDir[ENCODER_Count];
volatile bool encUpdating = false;

repeating_timer_t lfoTimer;
repeating_timer_t encoderTimer;

volatile bool MCP23107_IRQ_Flag = false;
volatile uint16_t mcp_lastState = 0xFFFF;
volatile int8_t trigger_flag[16];
volatile int8_t release_flag[16];
volatile bool buttonDown[16];
volatile uint32_t button_press_time[16];
uint32_t lastBtnEdgeMs[16];
uint32_t lastMcpPollMs = 0;

volatile bool coreReady = false;
volatile uint32_t core1Heartbeat = 0;
uint32_t lastCore1BeatSeen = 0;
uint32_t lastCore1BeatMs = 0;

// Globale MIDI / System Settings
uint8_t syncSource = SYNC_USB;
uint8_t clockResIdx = 0;
const uint8_t CLOCK_PPQN[3] = { 24, 48, 12 };
uint8_t thruSource = 0;
uint8_t thruTarget = 0;
uint8_t midiInSel = 3;
InRoute directCV[DAC_COUNT];
volatile uint16_t dcvTarget[DAC_COUNT];
int32_t dcvCur[DAC_COUNT];
volatile uint8_t rgbBrightness = 64;
volatile uint8_t uiTheme = 0;

// Patch-Variablen
uint16_t internalBPM = 120;
volatile uint8_t scaleBase = 0;
volatile uint8_t scaleType = 0;
volatile bool internalRunning = false;

uint32_t clockHist[MAX_CLK_HIST];
uint8_t clockHistHead = 0;
uint8_t clockHistCount = 0;
volatile uint32_t lastClockMicros = 0;
volatile float quarterNoteTime = 0.5f;
float bpmDisplay = 120.0f;
int bpmShownInt = 120;

uint32_t lastEventMs[2] = { 0, 0 };
volatile uint32_t lastChNoteMs[2][16];
bool usbDirty = false;
uint32_t lastUsbFlushMs = 0;

OutRoute lfoRoute[LFO_COUNT];
OutRoute adsrRoute[ENV_COUNT];
OutRoute seqRoute[SEQ_COUNT];
InRoute adsrIn[ENV_COUNT];

const char* ClockDiv[] = { "16", "12", "08", "06", "05", "04", "03", "02", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" };
const char* ClockDivExt[] = { " ", "T", "D" };
const char* LFO_WAVES[] = { "SQR", "TRI", "SIN", "SW+", "SW-", "RND" };
const char* LFO_RETRIGGERS[] = { "free", "Clock", "Key", "Clock+Key", "Seq 01", "Seq 02", "Seq 03", "Seq 04", "Seq 05", "Seq 06" };
const char* LFO_SYNC_TEXT[] = { "Midi", "free" };

const char* const NAMES_SYNC[] = { "SYNC_INTERN", "SYNC_USB", "SYNC_MIDI" };
const char* const NAMES_PPQN[] = { "24 PPQN", "48 PPQN", "12 PPQN" };
const char* const NAMES_IO[] = { "off", "USB MIDI", "HW MIDI" };
const char* const NAMES_ADSR_IN[] = { "off", "USB MIDI", "HW MIDI", "Seq 01", "Seq 02", "Seq 03", "Seq 04", "Seq 05", "Seq 06" };
const char* const SHORT_ADSR_IN[] = { "off", "USB", "HW", "Seq 01", "Seq 02", "Seq 03", "Seq 04", "Seq 05", "Seq 06" };
const char* const NAMES_MIDIIN[] = { "off", "USB MIDI", "HW MIDI", "USB + HW" };
const char* const NAMES_TARGET[] = { "off", "USB MIDI", "HW MIDI", "CV0", "CV1" };
const char* const NAMES_SEQMODE[] = { "Mono Steps", "cc-mode", "Poly: Piano roll", "Drum Pattern" };
const char* const SHORT_SEQMODE[] = { "Mono Steps", "cc-mode", "Piano Roll", "Drum Pat" };
const char* const NAMES_RATCHET[] = { "1/4", "1/8", "1/16", "1/32", "1/64" };
const char* const SHORT_TGT[] = { "off", "USB", "HW", "CV0", "CV1" };
const char* const SHORT_SRC[] = { "off", "USB", "HW" };
const char* const ADSR_CURVE_TEXT[] = { "exp", "lin" };
const char* const ADSR_SPEED_TEXT[] = { "fast", "slow" };
const char* const NAMES_RESTART_TRIG[] = { "Midi Clock", "Key" };
const char* const NAMES_THEME[] = { "Dark Theme", "Light Theme" };
const char* const NAMES_IN_CH[17] = {
  "All", "01", "02", "03", "04", "05", "06", "07", "08",
  "09", "10", "11", "12", "13", "14", "15", "16"
};

const char* const NAMES_SCALE_BASE[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
const char* const NAMES_SCALE[13] = {
  "off", "Major", "Natural Minor", "Harmonic Minor", "Melodic Minor",
  "Chromatic", "Ionian", "Dorian", "Phrygian", "Lydian",
  "Mixolydian", "Aeolian", "Locrian"
};
const uint16_t SCALE_MASKS[13] = {
  0x0FFF, 0x0AB5, 0x05AD, 0x09AD, 0x0AAD,
  0x0FFF, 0x0AB5, 0x06AD, 0x05AB, 0x0AD5,
  0x06B5, 0x05AD, 0x056B
};

const char* const GM_DRUM_35_81[47] = {
  "Kick2", "Kick", "Rim", "Snare", "Claps", "ESnare",
  "LoTom2", "HH-cls", "LoTom1", "HH-ped", "LoTom", "HH-opn",
  "LMidTm", "HMidTm", "Crash1", "HiTom", "Ride1", "China",
  "RideBl", "Tamb", "Splash", "Cowbel", "Crash2", "VibSlp",
  "Ride2", "HiBngo", "LoBngo", "MtCong", "OpCong", "LoCong",
  "HiTimb", "LoTimb", "HiAgog", "LoAgog", "Cabasa", "Maraca",
  "WhisSh", "WhisLn", "GuiroS", "GuiroL", "Claves", "HiWdBk",
  "LoWdBk", "CuicaM", "CuicaO", "TriMut", "TriOpn"
};

// LFO
volatile uint32_t phase[LFO_COUNT];
uint32_t phaseInc[LFO_COUNT];
uint16_t sineTable[TABLE_SIZE];
uint16_t randomSH[LFO_COUNT];
volatile uint16_t LFO[LFO_COUNT];
bool LFO_Sync[LFO_COUNT];
float LFO_Freq[LFO_COUNT];
uint8_t LFO_Div[LFO_COUNT];
uint8_t LFO_DivExt[LFO_COUNT];
uint16_t LFO_PhaseStart[LFO_COUNT];
uint8_t LFO_Wave[LFO_COUNT];
uint16_t LFO_Amp[LFO_COUNT];
uint16_t LFO_Offset[LFO_COUNT];
uint8_t LFO_Retrigger[LFO_COUNT];
uint32_t lfoLastSeqCnt[LFO_COUNT];

uint8_t lfoSelectedItem = 0;
bool lfoEditMode = false;
bool lfoSubPage = false;
uint8_t activeLFO = 0;
int lfoLastPhaseX = -1;
uint32_t lfoLastPhaseMs = 0;

// ADSR
uint8_t adsrP[ENV_COUNT][4];
uint8_t adsrCurve[ENV_COUNT];
uint8_t adsrSpeed[ENV_COUNT];
volatile uint32_t adsrAtk[ENV_COUNT];
volatile uint32_t adsrDec[ENV_COUNT];
volatile uint32_t adsrRel[ENV_COUNT];
volatile uint32_t adsrSus[ENV_COUNT];
uint32_t adsrLevel[ENV_COUNT];
uint8_t adsrStage[ENV_COUNT];
bool adsrPrevGate[ENV_COUNT];
volatile bool adsrGate[ENV_COUNT];
volatile uint16_t adsrOut[ENV_COUNT];
uint32_t adsrHeld[ENV_COUNT][4];
uint32_t adsrLastSeqCnt[ENV_COUNT];
bool adsrSubPage = false;
uint8_t activeADSR = 0;

// Step Sequencer
const uint16_t BASE_TICKS[6] = { 384, 192, 96, 48, 24, 12 };
const uint16_t GATE_TICKS[6] = { 12, 24, 48, 96, 192, 384 };
const uint8_t RATCHET_TICKS[5] = { 96, 48, 24, 12, 6 };
const uint8_t SEQ_STEP_COUNTS[4] = { 8, 16, 32, 64 };
const uint8_t SEQ_STEP_COUNTS_T[4] = { 6, 12, 24, 48 };

inline uint8_t seqStepsOf(const SeqPattern& pat) {
  return (pat.baseMod == 1) ? SEQ_STEP_COUNTS_T[pat.stepsIdx] : SEQ_STEP_COUNTS[pat.stepsIdx];
}

const char* const SEQ_BASE_TXT[] = { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" };
const char* const SEQ_GATE_TXT[] = { "1/32", "1/16", "1/8", "1/4", "1/2", "1/1" };
const char* const SEQ_MOD_TXT[] = { "", "T", "D" };
const char* const SEQ_DIR_TXT[] = { "fwd", "rev", "alt", "rnd" };
const char* const SEQ_REC_TXT[] = { "Off", "Rec", "Trans" };
const char* const NAMES_TRANS_PLAY[] = { "continue", "one shot" };
const char* const NAMES_BASE_MOD[] = { "normal", "triplet", "dotted" };

SeqPattern seqPat[SEQ_COUNT][SEQ_PATTERNS];
volatile uint8_t activePat[SEQ_COUNT];
volatile int8_t pendingPat[SEQ_COUNT] = { -1, -1, -1, -1, -1, -1 };
volatile bool uiReloadFlag = false;
uint8_t seqPatStepsDone[SEQ_COUNT];
uint8_t seqRecMode[SEQ_COUNT];
int8_t seqTranspose[SEQ_COUNT];
uint8_t seqRestartTrig[SEQ_COUNT];
uint8_t seqOneShot[SEQ_COUNT];
bool seqOSPlaying[SEQ_COUNT];
uint8_t seqInSrc[SEQ_COUNT];
uint8_t seqInCh[SEQ_COUNT];
uint8_t seqDrumMap[SEQ_COUNT];
volatile int8_t seqCur[SEQ_COUNT];
int8_t seqDirSign[SEQ_COUNT];
int32_t seqStepLeft[SEQ_COUNT];
SeqEvent seqEv[SEQ_COUNT][SEQ_EV_MAX];
volatile uint32_t seqTickCount = 0;
volatile bool seqRunning = false;
volatile uint16_t seqTgt12[SEQ_COUNT];
volatile uint16_t seqOut12[SEQ_COUNT];
volatile uint8_t seqActiveNotes[SEQ_COUNT];
volatile bool seqGateActive[SEQ_COUNT];
volatile uint32_t seqNoteOnSeq[SEQ_COUNT];

bool recActive[SEQ_COUNT];
int8_t recIdx[SEQ_COUNT];
uint8_t recPat[SEQ_COUNT];
uint8_t recNote[SEQ_COUNT];
uint32_t recStart[SEQ_COUNT];
PolyRecVoice polyRec[SEQ_COUNT][SEQ_POLY_VOICES];

// Song Mode
const uint16_t SONG_GRID_32[SONG_GRID_COUNT] = {
  1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048
};
const char* const NAMES_SONG_GRID[SONG_GRID_COUNT] = {
  "1/32", "1/16", "1/8", "1/4", "1/2", "1/1", "2/1", "4/1", "8/1", "16/1", "32/1", "64/1"
};
const char* const NAMES_SONG_LEN[5] = { "Full", "Half", "1/4", "1/8", "1/16" };
const char* const NAMES_SONG_PLAYMODE[2] = { "Play & Stop", "Loop" };

volatile bool songModeActive = false;
SongClip songClips[SEQ_COUNT][SONG_CLIPS_PER_SEQ];
uint8_t songGridIdx = 1;  // Default 1/16
uint8_t songInSrc = 3;
uint8_t songInCh = 0;
uint8_t songTimeMode = 0;
uint8_t songLoopMode = 0;  // 0 = Play & Stop, 1 = Loop
volatile uint32_t songPlayTick = 0;
uint16_t songCursor32 = 0;
uint16_t songViewStart32 = 0;
uint8_t songSelSeq = 0;
uint8_t songPrePat = 0;
uint8_t songPreLen = 0;
volatile bool songRecMode = false;
bool songRecActive[SEQ_COUNT];
uint16_t songRecStart32[SEQ_COUNT];
uint8_t songRecPat[SEQ_COUNT];
uint8_t songSubPage = 0;
bool songDelConfirm = false;
bool songMultiOpen = false;
uint8_t songMultiCount = 4;
uint32_t songRowKey[SEQ_COUNT];
uint32_t songRulerKey = 0xFFFFFFFFUL;
uint32_t songOverviewKey = 0xFFFFFFFFUL;
uint32_t songLastPoll = 0;

uint8_t subTicksPending = 0;
uint32_t nextSubTickUs = 0;
uint32_t subPeriodUs = 0;
uint64_t nextIntFx = 0;
bool prevIntern = false;

int16_t modLast[LFO_COUNT + ENV_COUNT + SEQ_COUNT];

// Patch-, System-, Drummap- & Drumpattern-Verwaltung
BankIndex bankIdx[PATCH_BANKS];
DrumMapStore drumStore;
DrumPatBankIndex drumPatIdx;
DrumPatData ioDrumPat;
SeqPattern drumPatBackup;
bool fsReady = false;

uint8_t curBank = 0;
uint8_t curPatch = 0;
uint8_t selBank = 0;
uint8_t selPatch = 0;
char curPatchName[PATCH_NAME_LEN + 1] = "init";
char patchBanner[32] = "A-000 init";

volatile uint8_t fsCmd = FS_NONE;
volatile uint8_t fsArgBank = 0;
volatile uint8_t fsArgPatch = 0;
volatile bool fsDone = false;
volatile int8_t fsResult = 0;
volatile uint8_t fsLastDoneCmd = FS_NONE;

volatile bool pendingLoadActive = false;
volatile uint8_t pendingLoadBank = 0;
volatile uint8_t pendingLoadPatch = 0;

volatile bool fsPending = false;
bool loadConfirmMode = false;
bool saveMenuMode = false;
uint8_t saveBank = 0;
uint8_t savePatch = 0;
bool nameMode = false;
bool nameConfirm = false;
char nameBuf[PATCH_NAME_LEN + 1];
uint8_t namePos = 0;
bool initMenuMode = false;
bool initMenuConfirm = false;
uint8_t initMenuSel = 0;
uint8_t initBank = 0;
bool globalSaveConfirm = false;
uint32_t confirmWaitUntil = 0;
char homeMsg[40] = "";
uint32_t homeMsgUntil = 0;

bool feedbackActive = false;
uint32_t feedbackUntil = 0;

// Display-Cache
DrawKind drawnKind = DK_NONE;
char fieldTxt[MAX_FIELDS][64];
uint16_t fieldCol[MAX_FIELDS];
int8_t ledHwShown = -1;
int8_t ledUsbShown = -1;
uint16_t chBarShown[2] = { 0xFFFF, 0xFFFF };
int16_t seqLightShown = -2;
uint16_t seqPageBoxShown = 0xFFFF;
uint32_t seqBarKey[SEQ_PAGE_STEPS];
uint32_t pianoRowKey[PIANO_VIS_ROWS];
uint32_t seqSnap = 0;
uint32_t seqLastPoll = 0;
uint8_t activeSeq = 0;
uint8_t seqSel[SEQ_COUNT] = { 0, 0, 0, 0, 0, 0 };
uint8_t seqSubPage = 0;
bool seqDelConfirm = false;
bool seqCopyMode = false;
uint8_t seqCopyTarget = 0;
uint8_t seqCopyTargetSeq = 0;
bool seqShiftMode = false;
int seqShiftLast = 0;
bool seqInitConfirm = false;
bool seqTranspMode = false;
int8_t seqTranspDelta = 0;
int8_t seqTranspMin = 0;
int8_t seqTranspMax = 0;
uint8_t seqTranspMinNote = 0;
uint8_t seqTranspMaxNote = 0;
uint32_t lastBpmUpdate = 0;

// Piano Roll & Drum Pattern Editor State
uint8_t pianoKeyIdx[SEQ_COUNT];
uint8_t pianoViewBottom[SEQ_COUNT];
uint8_t pianoDefGate[SEQ_COUNT];
uint8_t pianoDefGateMod[SEQ_COUNT];
uint8_t pianoDefVel[SEQ_COUNT];
uint8_t pianoDefRat[SEQ_COUNT];

// Drum Pattern Button 9 / Drummap / Drumpattern UI State
bool drumBtn9Open = false;
uint8_t drumBtn9Sel = 0;
bool drumTrnspOpen = false;
uint8_t drumTrnspSrcNote = 36;
uint8_t drumTrnspTgtNote = 36;
uint8_t drumTrnspHits = 0;
bool drumTrnspPatOpen = false;
int8_t drumTrnspPatDelta = 0;
int8_t drumTrnspPatMin = 0;
int8_t drumTrnspPatMax = 0;
uint8_t drumTrnspPatMinNote = 0;
uint8_t drumTrnspPatMaxNote = 0;
bool drumNameOpen = false;
uint8_t drumNameTargetMap = 0;
uint8_t drumNameTargetNote = 0;
uint8_t drumNameKind = 0;
char drumNameBuf[DRUMMAP_NAME_LEN + 1];
uint8_t drumNamePos = 0;
uint8_t drumNameMaxLen = 6;
uint8_t drumNameReturnTo = 0;
bool drumHubOpen = false;
uint8_t drumHubSel = 0;
bool drumMapMenuOpen = false;
uint8_t drumMapSel = 0;
uint8_t drumMapTop = 0;
bool drumMapEditOpen = false;
uint8_t drumMapEditMap = 1;
uint8_t drumMapEditNote = 36;
uint8_t drumMapEditTop = 31;
bool drumPatMenuOpen = false;
uint8_t drumPatBank = 0;
uint8_t drumPatSel = 0;
uint8_t drumPatMode = 0;
bool drumPatBusy = false;
uint8_t drumPatBackupSel = 0;
uint8_t drumPatBackupPat = 0;
bool drumPatHasBackup = false;
bool drumPatNeedReload = false;
uint32_t drumPatDebounceUntil = 0;
uint8_t drumPatPostAction = 0;


uint16_t lastDacOut[DAC_COUNT] = { 0xFFFF, 0xFFFF };
uint32_t rngCore0State = 0xA5A51234UL;
uint32_t rngLfoState = 0x13572468UL;

#if DEBUGMODE
int lastButtonPressed = -1;
unsigned long lastDebugUpdate = 0;
#endif

// ==================== POLY-ATTRIBUT BITPACKING (1 BYTE STATT 3) ====================

inline uint8_t polyGetGate(uint8_t attr) {
  uint8_t g = attr & 0x07;
  return (g <= 5) ? g : 1;
}

inline uint8_t polyGetGateMod(uint8_t attr) {
  uint8_t gm = (attr >> 3) & 0x03;
  return (gm <= 2) ? gm : 0;
}

inline uint8_t polyGetRatN(uint8_t attr) {
  return ((attr >> 5) & 0x07) + 1;
}

inline uint8_t polyPackAttr(uint8_t gate, uint8_t gateMod, uint8_t ratN) {
  uint8_t g = (gate <= 5) ? gate : 1;
  uint8_t gm = (gateMod <= 2) ? gateMod : 0;
  uint8_t rn = (ratN >= 1 && ratN <= 8) ? (ratN - 1) : 0;
  return (uint8_t)((g & 0x07) | ((gm & 0x03) << 3) | ((rn & 0x07) << 5));
}

inline void polySetGate(uint8_t& attr, uint8_t gate) {
  attr = polyPackAttr(gate, polyGetGateMod(attr), polyGetRatN(attr));
}

inline void polySetGateMod(uint8_t& attr, uint8_t gateMod) {
  attr = polyPackAttr(polyGetGate(attr), gateMod, polyGetRatN(attr));
}

inline void polySetRatN(uint8_t& attr, uint8_t ratN) {
  attr = polyPackAttr(polyGetGate(attr), polyGetGateMod(attr), ratN);
}

// ==================== THEME-FARBEN ====================

inline uint16_t thBg() {
  return (uiTheme == 1) ? TFT_WHITE : TFT_BLACK;
}

inline uint16_t thMap(uint16_t darkCol) {
  if (uiTheme == 0) {
    return darkCol;
  }
  switch (darkCol) {
    case TFT_BLACK:     return TFT_WHITE;
    case TFT_WHITE:     return TFT_BLACK;
    case TFT_YELLOW:    return 0x0111;
    case TFT_CYAN:      return 0x032F;
    case TFT_GREEN:     return 0x03C0;
    case TFT_RED:       return 0xB000;
    case TFT_ORANGE:    return 0xBA80;
    case TFT_BLUE:      return 0x0194;
    case TFT_DARKGREY:  return 0x7BEF;
    case TFT_LIGHTGREY: return 0x4208;
    default:            return darkCol;
  }
}

inline uint16_t thViolet()     { return (uiTheme == 1) ? 0x780F : 0xD81F; }
inline uint16_t thRatLine()    { return (uiTheme == 1) ? TFT_WHITE : TFT_BLACK; }
inline uint16_t thLedOn()      { return (uiTheme == 1) ? 0xC800 : 0xFA28; }
inline uint16_t thLedOff()     { return (uiTheme == 1) ? 0xD69A : 0x3800; }
inline uint16_t thLedBorder()  { return (uiTheme == 1) ? 0x528A : TFT_DARKGREY; }
inline uint16_t thSegUnavail() { return (uiTheme == 1) ? 0xD69A : 0x2104; }

// ==================== BASIS- & SKALEN-HELPER ====================

inline void encLock() {
  encUpdating = true;
  __dmb();
}

inline void encUnlock() {
  __dmb();
  encUpdating = false;
}

inline bool playbackActive() {
  return (syncSource != SYNC_INTERN) || internalRunning;
}

inline bool seqIsClockActive() {
  if (!playbackActive() || !seqRunning) {
    return false;
  }
  if (syncSource == SYNC_INTERN) {
    return internalRunning;
  }
  return (lastClockMicros != 0 && (uint32_t)(micros() - lastClockMicros) < 600000UL);
}

inline uint32_t fastRandCore0() {
  uint32_t x = rngCore0State;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  rngCore0State = x;
  return x;
}

inline bool isNoteInScale(uint8_t note) {
  uint8_t st = scaleType;
  if (st == 0 || st == 5 || st > 12) {
    return true;
  }
  uint8_t rel = (note + 12 - (scaleBase % 12)) % 12;
  return (SCALE_MASKS[st] & (1u << rel)) != 0;
}

inline uint8_t quantizeScaleDown(int note) {
  if (note < 0) {
    note = 0;
  }
  if (note > 127) {
    note = 127;
  }
  uint8_t st = scaleType;
  if (st == 0 || st == 5 || st > 12) {
    return (uint8_t)note;
  }
  for (int n = note; n >= 0; n--) {
    if (isNoteInScale((uint8_t)n)) {
      return (uint8_t)n;
    }
  }
  for (int n = note + 1; n <= 127; n++) {
    if (isNoteInScale((uint8_t)n)) {
      return (uint8_t)n;
    }
  }
  return (uint8_t)note;
}

inline uint8_t countScaleNotes() {
  uint8_t st = scaleType;
  if (st == 0 || st == 5 || st > 12) {
    return 128;
  }
  uint8_t c = 0;
  for (int n = 0; n <= 127; n++) {
    if (isNoteInScale((uint8_t)n)) {
      c++;
    }
  }
  return (c > 0) ? c : 1;
}

inline uint8_t noteToScaleIdx(uint8_t note) {
  uint8_t st = scaleType;
  if (st == 0 || st == 5 || st > 12) {
    return (note <= 127) ? note : 127;
  }
  uint8_t q = quantizeScaleDown(note);
  uint8_t idx = 0;
  for (int n = 0; n < (int)q; n++) {
    if (isNoteInScale((uint8_t)n)) {
      idx++;
    }
  }
  return idx;
}

inline uint8_t scaleIdxToNote(uint8_t idx) {
  uint8_t st = scaleType;
  if (st == 0 || st == 5 || st > 12) {
    return (idx <= 127) ? idx : 127;
  }
  uint8_t c = 0;
  uint8_t lastValid = 0;
  for (int n = 0; n <= 127; n++) {
    if (isNoteInScale((uint8_t)n)) {
      lastValid = (uint8_t)n;
      if (c == idx) {
        return lastValid;
      }
      c++;
    }
  }
  return lastValid;
}

// ==================== PIANO ROLL / DRUM SKALEN- & BEREICHS-HELPER ====================

inline bool pianoIsScaleActive() {
  uint8_t st = scaleType;
  return (st != 0 && st != 5 && st <= 12);
}

inline bool seqUseScale(uint8_t s) {
  return (seqRoute[s].mode != SEQ_MODE_DRUM) && pianoIsScaleActive();
}

inline uint8_t seqCountKeys(uint8_t s) {
  if (!seqUseScale(s)) {
    return (PIANO_MAX_NOTE - PIANO_MIN_NOTE + 1);
  }
  uint8_t c = 0;
  for (int n = PIANO_MIN_NOTE; n <= PIANO_MAX_NOTE; n++) {
    if (isNoteInScale((uint8_t)n)) {
      c++;
    }
  }
  return (c > 0) ? c : 1;
}

inline uint8_t seqKeyIdxToNote(uint8_t s, uint8_t idx) {
  if (!seqUseScale(s)) {
    return (idx <= PIANO_MAX_NOTE) ? idx : PIANO_MAX_NOTE;
  }
  uint8_t c = 0;
  uint8_t lastValid = PIANO_MIN_NOTE;
  for (int n = PIANO_MIN_NOTE; n <= PIANO_MAX_NOTE; n++) {
    if (isNoteInScale((uint8_t)n)) {
      lastValid = (uint8_t)n;
      if (c == idx) {
        return lastValid;
      }
      c++;
    }
  }
  return lastValid;
}

inline uint8_t seqNoteToKeyIdx(uint8_t s, uint8_t note) {
  if (note > PIANO_MAX_NOTE) {
    note = PIANO_MAX_NOTE;
  }
  if (!seqUseScale(s)) {
    return note;
  }
  uint8_t q = quantizeScaleDown(note);
  if (q > PIANO_MAX_NOTE) {
    for (int n = PIANO_MAX_NOTE; n >= PIANO_MIN_NOTE; n--) {
      if (isNoteInScale((uint8_t)n)) {
        q = (uint8_t)n;
        break;
      }
    }
  }
  uint8_t idx = 0;
  for (int n = PIANO_MIN_NOTE; n < (int)q; n++) {
    if (isNoteInScale((uint8_t)n)) {
      idx++;
    }
  }
  return idx;
}

inline void seqClampView(uint8_t s) {
  uint8_t cnt = seqCountKeys(s);
  if (pianoKeyIdx[s] >= cnt) {
    pianoKeyIdx[s] = cnt - 1;
  }
  uint8_t maxBot = (cnt > PIANO_VIS_ROWS) ? (cnt - PIANO_VIS_ROWS) : 0;
  if (pianoKeyIdx[s] < pianoViewBottom[s]) {
    pianoViewBottom[s] = pianoKeyIdx[s];
  }
  if (pianoKeyIdx[s] >= pianoViewBottom[s] + PIANO_VIS_ROWS) {
    pianoViewBottom[s] = pianoKeyIdx[s] - (PIANO_VIS_ROWS - 1);
  }
  if (pianoViewBottom[s] > maxBot) {
    pianoViewBottom[s] = maxBot;
  }
}

inline void seqNoteName(char* b, size_t n, uint8_t note) {
  static const char* const nn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
  snprintf(b, n, "%s%d", nn[note % 12], (int)(note / 12) - 2);
}

inline void getDrumMapTitle(uint8_t mapIdx, char* out, size_t n) {
  if (mapIdx == 0) {
    snprintf(out, n, "GM Standard");
  } else if (mapIdx <= DRUMMAP_USER_COUNT) {
    const char* nm = drumStore.maps[mapIdx - 1].name;
    if (nm[0]) {
      snprintf(out, n, "%s", nm);
    } else {
      snprintf(out, n, "User %02u", (unsigned)mapIdx);
    }
  } else {
    snprintf(out, n, "GM Standard");
  }
}

inline void getDrumNoteLabel(uint8_t mapIdx, uint8_t note, char* out, size_t n, bool fallbackNoteName) {
  if (mapIdx == 0) {
    if (note >= 35 && note <= 81) {
      snprintf(out, n, "%s", GM_DRUM_35_81[note - 35]);
      return;
    }
  } else if (mapIdx <= DRUMMAP_USER_COUNT && note < DRUMMAP_NOTES) {
    const char* s = drumStore.maps[mapIdx - 1].notes[note];
    if (s[0]) {
      snprintf(out, n, "%s", s);
      return;
    }
  }
  if (fallbackNoteName) {
    seqNoteName(out, n, note);
  } else {
    out[0] = 0;
  }
}

inline void invalidateCaches() {
  for (int i = 0; i < MAX_FIELDS; i++) {
    fieldTxt[i][0] = '\x01';
    fieldTxt[i][1] = 0;
    fieldCol[i] = 0x1234;
  }
  ledHwShown = -1;
  ledUsbShown = -1;
  chBarShown[0] = 0xFFFF;
  chBarShown[1] = 0xFFFF;
  seqLightShown = -2;
  seqPageBoxShown = 0xFFFF;
  lfoLastPhaseX = -1;
  for (int i = 0; i < SEQ_PAGE_STEPS; i++) {
    seqBarKey[i] = 0xFFFFFFFFUL;
  }
  for (int i = 0; i < PIANO_VIS_ROWS; i++) {
    pianoRowKey[i] = 0xFFFFFFFFUL;
  }
  for (int i = 0; i < SEQ_COUNT; i++) {
    songRowKey[i] = 0xFFFFFFFFUL;
  }
  songRulerKey = 0xFFFFFFFFUL;
  songOverviewKey = 0xFFFFFFFFUL;
}

inline bool prepareScreen(DrawKind k) {
  if (drawnKind == k) {
    return false;
  }
  tft.fillScreen(thBg());
  drawnKind = k;
  invalidateCaches();
  return true;
}

inline void drawField(uint8_t id, int x, int y, int w, int h, uint8_t font, uint16_t col, const char* text) {
  uint16_t mc = thMap(col);
  uint16_t bg = thBg();
  if (fieldCol[id] == mc && strcmp(fieldTxt[id], text) == 0) {
    return;
  }
  strncpy(fieldTxt[id], text, sizeof(fieldTxt[id]) - 1);
  fieldTxt[id][sizeof(fieldTxt[id]) - 1] = 0;
  fieldCol[id] = mc;
  tft.fillRect(x, y, w, h, bg);
  tft.setTextFont(font);
  tft.setTextColor(mc, bg);
  tft.setCursor(x, y);
  tft.print(text);
}

inline void drawFieldRaw(uint8_t id, int x, int y, int w, int h, uint8_t font, uint16_t colRaw, const char* text) {
  uint16_t bg = thBg();
  if (fieldCol[id] == colRaw && strcmp(fieldTxt[id], text) == 0) {
    return;
  }
  strncpy(fieldTxt[id], text, sizeof(fieldTxt[id]) - 1);
  fieldTxt[id][sizeof(fieldTxt[id]) - 1] = 0;
  fieldCol[id] = colRaw;
  tft.fillRect(x, y, w, h, bg);
  tft.setTextFont(font);
  tft.setTextColor(colRaw, bg);
  tft.setCursor(x, y);
  tft.print(text);
}

inline void drawFieldBold(uint8_t id, int x, int y, int w, int h, uint8_t font, uint16_t col, const char* text) {
  uint16_t mc = thMap(col);
  uint16_t bg = thBg();
  if (fieldCol[id] == mc && strcmp(fieldTxt[id], text) == 0) {
    return;
  }
  strncpy(fieldTxt[id], text, sizeof(fieldTxt[id]) - 1);
  fieldTxt[id][sizeof(fieldTxt[id]) - 1] = 0;
  fieldCol[id] = mc;
  tft.fillRect(x, y, w, h, bg);
  tft.setTextFont(font);
  tft.setTextColor(mc);
  tft.setCursor(x, y);
  tft.print(text);
  tft.setCursor(x + 1, y);
  tft.print(text);
}

inline void drawRow(uint8_t id, int y, int xl, int xv, const char* label, const char* value, uint8_t state) {
  char key[64];
  snprintf(key, sizeof(key), "%s|%s|%u|%u", label, value, (unsigned)state, (unsigned)uiTheme);
  if (strcmp(fieldTxt[id], key) == 0) {
    return;
  }
  strncpy(fieldTxt[id], key, sizeof(fieldTxt[id]) - 1);
  fieldTxt[id][sizeof(fieldTxt[id]) - 1] = 0;
  uint16_t bg = thBg();
  tft.fillRect(0, y - 2, SCREENWIDTH, 20, bg);
  tft.setTextFont(2);
  if (label[0]) {
    tft.setTextColor(thMap(TFT_YELLOW), bg);
    tft.setCursor(xl, y);
    tft.print(label);
    tft.setTextColor(thMap(TFT_GREEN), bg);
    tft.setCursor(xv, y);
    tft.print(value);
  }
  if (state) {
    tft.drawRect(xl - 4, y - 2, 312, 19, thMap(state == 2 ? TFT_RED : TFT_WHITE));
  }
}