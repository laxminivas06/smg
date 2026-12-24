#include "Storage.h"
#include "Config.h"
#include "Calibration.h"
#include "DisplayUI.h"
#include <SPI.h>
#include <SD.h>
#include <WebServer.h>

extern WebServer server;

static const char *CSV_HEADER =
  "timestamp_ms,session_id,acc_x_g,acc_y_g,acc_z_g,"
  "gyro_x_dps,gyro_y_dps,gyro_z_dps,roll_deg,pitch_deg,rel_yaw_deg,"
  "fsr1_raw,fsr2_raw,fsr1_pct,fsr2_pct,temp_c,activity";

static const uint32_t TEST_REC_DURATION_MS = 10000;
static const uint32_t DIAG_STEP_GAP_MS = 140;

enum class SdDiagPhase : uint8_t {
  IDLE = 0,
  CHECK_CARD,
  WRITE_FILE,
  READ_FILE,
  VERIFY_AND_CLEANUP
};

static bool sdOK = false;
static bool cardDetected = false;
static bool recording = false;
static bool sessionFinalized = false;
static String sdError = "Initializing";

static File logFile;
static String currentFile = "";      // e.g. "/S0001.CSV" or "/TD0001.CSV"
static String currentSessionId = ""; // e.g. "S0001" or "TD0001"
static uint32_t savedCount = 0;
static uint32_t sessionSamples = 0;
static uint32_t sessionAccumMs = 0;
static uint32_t segmentStartMs = 0;

// Bounded static write buffer (8 FAT sectors) to avoid heap fragmentation and SD stalls
static char writeBuf[4096];
static size_t writeBufLen = 0;
static uint32_t lastFlushMs = 0;

// Cached storage diagnostics snapshot (updated on mount, refresh, close, and diagnostics)
static StorageInfoSnapshot infoSnap;
static SdDiagResult diagRes;
static TestRecResult testRecRes;

// Non-blocking MicroSD test state
static SdDiagPhase diagPhase = SdDiagPhase::IDLE;
static uint32_t diagStepDueMs = 0;
static uint32_t diagSeq = 0;
static File diagFile;
static char diagPayload[128];
static size_t diagPayloadLen = 0;
static char diagReadBuf[192];

// Non-blocking 10-second real sensor recording verification state
static bool testRecActive = false;
static uint32_t testRecStartMs = 0;
static bool testRecMpuSeen = false;

static bool isValidRecordingName(const String &rawName, String &normalizedOut) {
  String name = rawName;
  name.trim();
  name.toUpperCase();

  // Regular sessions: S0001.CSV .. S9999.CSV
  if (name.length() == 9 && name[0] == 'S' && name.substring(5) == ".CSV") {
    for (int i = 1; i < 5; i++) {
      if (!isDigit(name[i])) return false;
    }
    normalizedOut = name;
    return true;
  }

  // Diagnostic verification sessions: TD0001.CSV .. TD9999.CSV
  if (name.length() == 10 && name[0] == 'T' && name[1] == 'D' && name.substring(6) == ".CSV") {
    for (int i = 2; i < 6; i++) {
      if (!isDigit(name[i])) return false;
    }
    normalizedOut = name;
    return true;
  }

  return false;
}

static String detectCardTypeLabel() {
  if (!sdOK) return String("None");
  sdcard_type_t t = SD.cardType();
  switch (t) {
    case CARD_NONE: return String("None");
    case CARD_MMC:  return String("MMC");
    case CARD_SD:   return String("SDSC");
    case CARD_SDHC: {
      // ESP32 SPI layer maps both SDHC (<=32 GB) and SDXC (>32 GB) to CARD_SDHC.
      uint64_t bytes = SD.cardSize();
      if (bytes > (32ULL * 1024ULL * 1024ULL * 1024ULL)) {
        return String("SDXC");
      }
      return String("SDHC");
    }
    default: return String("Unknown");
  }
}

static void recordLastWrite(const String &desc) {
  infoSnap.lastWriteOp = desc;
  infoSnap.lastWriteMs = millis();
}

static void recordLastRead(const String &desc) {
  infoSnap.lastReadOp = desc;
  infoSnap.lastReadMs = millis();
}

static void refreshSavedCountInternal() {
  if (!sdOK) {
    savedCount = 0;
    infoSnap.savedSessions = 0;
    return;
  }
  File root = SD.open("/");
  if (!root) {
    savedCount = 0;
    infoSnap.savedSessions = 0;
    return;
  }
  uint32_t count = 0;
  File f = root.openNextFile();
  while (f) {
    if (!f.isDirectory()) {
      String name = String(f.name());
      int slash = name.lastIndexOf('/');
      if (slash >= 0) name = name.substring(slash + 1);
      String norm;
      if (isValidRecordingName(name, norm)) {
        count++;
      }
    }
    f.close();
    f = root.openNextFile();
  }
  root.close();
  savedCount = count;
  infoSnap.savedSessions = count;
}

static void refreshCapacityInternal() {
  infoSnap.cardDetected = cardDetected;
  infoSnap.initialized = sdOK;
  infoSnap.errorDetail = sdOK ? String("None") : sdError;

  if (!sdOK) {
    infoSnap.cardType = "None";
    infoSnap.cardSizeBytes = 0;
    infoSnap.totalBytes = 0;
    infoSnap.usedBytes = 0;
    infoSnap.availBytes = 0;
    infoSnap.usagePct = 0.0f;
    infoSnap.savedSessions = 0;
    return;
  }

  infoSnap.cardType = detectCardTypeLabel();
  infoSnap.cardSizeBytes = SD.cardSize();
  infoSnap.totalBytes = SD.totalBytes();
  infoSnap.usedBytes = SD.usedBytes();
  infoSnap.availBytes = (infoSnap.totalBytes >= infoSnap.usedBytes)
                          ? (infoSnap.totalBytes - infoSnap.usedBytes)
                          : 0ULL;
  infoSnap.usagePct = (infoSnap.totalBytes > 0)
                        ? (float)(((double)infoSnap.usedBytes * 100.0) / (double)infoSnap.totalBytes)
                        : 0.0f;
  refreshSavedCountInternal();
}

static bool probeLiveCardPresence() {
  if (!sdOK) return false;
  if (SD.cardType() == CARD_NONE) return false;
  // Probe sector 0 over SPI to detect physical card removal at runtime
  static uint8_t sectorBuf[512];
  return SD.readRAW(sectorBuf, 0);
}

static String findNextUnusedPath(const char *prefix, String &outId) {
  char path[18];
  char id[10];
  for (uint32_t n = 1; n < 10000; n++) {
    snprintf(id, sizeof(id), "%s%04lu", prefix, (unsigned long)n);
    snprintf(path, sizeof(path), "/%s.CSV", id);
    if (!SD.exists(path)) {
      outId = String(id);
      return String(path);
    }
  }
  snprintf(id, sizeof(id), "%s9999", prefix);
  snprintf(path, sizeof(path), "/%s.CSV", id);
  outId = String(id);
  return String(path);
}

static String findNextUnusedDiagTmpPath() {
  char path[18];
  for (uint32_t n = 1; n < 10000; n++) {
    snprintf(path, sizeof(path), "/SDT%04lu.TMP", (unsigned long)n);
    if (!SD.exists(path)) {
      return String(path);
    }
  }
  return String("/SDT9999.TMP");
}

static bool flushWriteBufferInternal(bool syncToCard) {
  if (writeBufLen == 0) {
    if (syncToCard && logFile) logFile.flush();
    return true;
  }
  if (!logFile) {
    writeBufLen = 0;
    return false;
  }
  size_t len = writeBufLen;
  size_t written = logFile.write((const uint8_t *)writeBuf, len);
  if (written != len) {
    writeBufLen = 0;
    sdError = "MicroSD write failed";
    cardDetected = false;
    Serial.println("ERROR: MicroSD write failed; stopping recording.");
    logFile.close();
    recording = false;
    testRecActive = false;
    sdOK = false;
    refreshCapacityInternal();
    return false;
  }
  writeBufLen = 0;
  if (syncToCard) {
    logFile.flush();
  }
  recordLastWrite(currentSessionId + ".CSV (" + String((unsigned long)written) + " B)");
  return true;
}

static bool mountSdCard() {
  SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);

  // Try 10 MHz first; fall back to 4 MHz for breadboard jumper reliability
  bool ok = SD.begin(PIN_SD_CS, SPI, 10000000);
  if (!ok) {
    SD.end();
    ok = SD.begin(PIN_SD_CS, SPI, 4000000);
  }
  if (!ok || SD.cardType() == CARD_NONE) {
    SD.end();
    sdOK = false;
    cardDetected = false;
    sdError = "Card not detected or not FAT32";
    refreshCapacityInternal();
    return false;
  }
  sdOK = true;
  cardDetected = true;
  sdError = "None";
  refreshCapacityInternal();
  return true;
}

void initStorage() {
  recording = false;
  testRecActive = false;
  sessionFinalized = false;
  currentFile = "";
  currentSessionId = "";
  writeBufLen = 0;
  sessionSamples = 0;
  sessionAccumMs = 0;
  diagPhase = SdDiagPhase::IDLE;
  diagRes = SdDiagResult();
  testRecRes = TestRecResult();
  infoSnap = StorageInfoSnapshot();

  if (mountSdCard()) {
    Serial.printf("MicroSD ready (%s, %lu existing CSV sessions)\n",
                  infoSnap.cardType.c_str(), (unsigned long)savedCount);
  } else {
    Serial.println("MicroSD error: check module voltage, wiring, and FAT32 card format.");
  }
}

bool reinitStorage() {
  if (recording || testRecActive || diagPhase != SdDiagPhase::IDLE) {
    return false;
  }
  SD.end();
  return mountSdCard();
}

bool storageReady() { return sdOK; }
bool isSdCardDetected() { return cardDetected; }
const String &storageErrorText() { return sdError; }
bool isRecording() { return recording; }
bool isTestRecordingActive() { return testRecActive; }
bool isSdDiagRunning() { return diagPhase != SdDiagPhase::IDLE; }

static bool createSessionWithPrefix(const char *prefix) {
  if (!sdOK && !reinitStorage()) return false;
  if (recording) stopRecording();

  String newId;
  String nextPath = findNextUnusedPath(prefix, newId);
  if (SD.exists(nextPath)) {
    sdError = "No free session filename";
    infoSnap.errorDetail = sdError;
    return false;
  }

  File f = SD.open(nextPath, FILE_WRITE);
  if (!f) {
    sdError = "Failed creating CSV file";
    infoSnap.errorDetail = sdError;
    return false;
  }
  size_t hdrLen = strlen(CSV_HEADER);
  size_t written = f.println(CSV_HEADER);
  f.flush();
  f.close();
  if (written < hdrLen) {
    sdError = "Failed writing CSV header";
    infoSnap.errorDetail = sdError;
    return false;
  }

  recordLastWrite(newId + ".CSV header (" + String((unsigned long)written) + " B)");
  currentFile = nextPath;
  currentSessionId = newId;
  sessionSamples = 0;
  sessionAccumMs = 0;
  segmentStartMs = millis();
  writeBufLen = 0;
  sessionFinalized = false;
  refreshCapacityInternal();
  return true;
}

bool newSession() {
  if (diagPhase != SdDiagPhase::IDLE) {
    sdError = "Cannot create session during MicroSD test";
    return false;
  }
  if (testRecActive) {
    sdError = "Test recording in progress";
    return false;
  }
  return createSessionWithPrefix("S");
}

bool startRecording() {
  if (diagPhase != SdDiagPhase::IDLE) {
    sdError = "Cannot record during MicroSD test";
    return false;
  }
  if (testRecActive) {
    sdError = "Test recording already active";
    return false;
  }
  if (recording) return true;
  if (!sdOK && !reinitStorage()) return false;

  if (currentFile.length() == 0 || sessionFinalized) {
    if (!createSessionWithPrefix("S")) return false;
  }

  logFile = SD.open(currentFile, FILE_APPEND);
  if (!logFile) {
    sdError = "Failed opening session file";
    sdOK = false;
    cardDetected = false;
    refreshCapacityInternal();
    return false;
  }

  recording = true;
  segmentStartMs = millis();
  lastFlushMs = segmentStartMs;
  writeBufLen = 0;
  return true;
}

bool stopRecording() {
  if (!recording) return true;
  flushWriteBufferInternal(true);
  if (logFile) {
    logFile.flush();
    logFile.close();
  }
  sessionAccumMs += (millis() - segmentStartMs);
  recording = false;
  testRecActive = false;
  refreshCapacityInternal();
  return true;
}

bool saveSession() {
  if (!sdOK) return false;
  if (recording) {
    if (!stopRecording()) return false;
  }
  if (currentFile.length() == 0) {
    return false;
  }
  sessionFinalized = true;
  refreshCapacityInternal();
  return true;
}

void flushStorageBuffer() {
  if (recording && logFile) {
    flushWriteBufferInternal(true);
  }
}

void appendSample(const SensorData &d) {
  if (!recording || !logFile) return;

  uint32_t now = millis();
  char line[208];
  int len = snprintf(
      line, sizeof(line),
      "%lu,%s,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%d,%.1f,%.1f,%.2f,%s\n",
      (unsigned long)now,
      currentSessionId.c_str(),
      d.ax, d.ay, d.az,
      d.gx, d.gy, d.gz,
      d.roll, d.pitch, d.relYaw,
      d.fsr1, d.fsr2,
      d.fsr1Pct, d.fsr2Pct,
      d.temperature,
      activityStateLabel(d.activity));

  if (len <= 0 || len >= (int)sizeof(line)) return;

  if (writeBufLen + (size_t)len >= sizeof(writeBuf)) {
    if (!flushWriteBufferInternal(true)) return;
    lastFlushMs = now;
  }

  memcpy(writeBuf + writeBufLen, line, (size_t)len);
  writeBufLen += (size_t)len;
  sessionSamples++;

  if (writeBufLen >= 3072 || (now - lastFlushMs >= 1000)) {
    flushWriteBufferInternal(true);
    lastFlushMs = now;
  }
}

bool refreshStorageInfo(String *outMsg) {
  if (diagPhase != SdDiagPhase::IDLE) {
    if (outMsg) *outMsg = "MicroSD test running";
    return false;
  }
  if (recording || testRecActive) {
    // Do not interrupt active file writes; return safe cached snapshot
    infoSnap.savedSessions = savedCount;
    if (outMsg) *outMsg = "Recording active (showing safe cached info)";
    return true;
  }
  if (sdOK) {
    if (!probeLiveCardPresence()) {
      SD.end();
      sdOK = false;
      cardDetected = false;
      sdError = "Card removed or SPI communication lost";
      refreshCapacityInternal();
      if (outMsg) *outMsg = sdError;
      return false;
    }
    refreshCapacityInternal();
    if (outMsg) {
      *outMsg = "Storage refreshed (" + infoSnap.cardType + ", " +
                String((unsigned long)savedCount) + " CSV files)";
    }
    return true;
  }
  refreshCapacityInternal();
  if (outMsg) *outMsg = "MicroSD not initialized: " + sdError;
  return false;
}

static void finishDiag(bool passed) {
  if (diagFile) {
    diagFile.close();
  }
  diagPhase = SdDiagPhase::IDLE;
  diagRes.running = false;
  diagRes.overallPassed = passed;
  diagRes.completedMs = millis();
  diagRes.summary = passed ? "MICROSD TEST PASSED" : "MICROSD TEST FAILED";
  if (passed) {
    diagRes.errorDetail = "None";
    sdError = "None";
  } else if (diagRes.errorDetail == "None") {
    diagRes.errorDetail = "Diagnostic check failed";
  }
  refreshCapacityInternal();
  infoSnap.errorDetail = passed ? String("None") : diagRes.errorDetail;
  showSdDiagResult(passed);
  Serial.printf("[SD DIAG] %s (write=%lu us, read=%lu us, err=%s)\n",
                diagRes.summary.c_str(),
                (unsigned long)diagRes.writeUs,
                (unsigned long)diagRes.readUs,
                diagRes.errorDetail.c_str());
}

bool startSdDiagTest(String *outMsg) {
  if (recording || testRecActive) {
    if (outMsg) *outMsg = "Disabled during active recording";
    return false;
  }
  if (diagPhase != SdDiagPhase::IDLE) {
    if (outMsg) *outMsg = "MicroSD test already running";
    return false;
  }

  diagRes = SdDiagResult();
  diagRes.hasRun = true;
  diagRes.running = true;
  diagRes.summary = "Running MicroSD diagnostic...";
  diagRes.errorDetail = "None";

  snprintf(diagPayload, sizeof(diagPayload),
           "SMG_SD_DIAG_V1|SEQ=%lu|MS=%lu|PATTERN=0123456789ABCDEF|CHECK=A55A\n",
           (unsigned long)++diagSeq, (unsigned long)millis());
  diagPayloadLen = strlen(diagPayload);
  diagRes.bytesExpected = diagPayloadLen;

  diagPhase = SdDiagPhase::CHECK_CARD;
  diagStepDueMs = millis() + DIAG_STEP_GAP_MS;
  showSdDiagProgress(SdDiagOledStage::CHECKING);
  if (outMsg) *outMsg = "MicroSD diagnostic started";
  return true;
}

static uint32_t countCommas(const String &line) {
  uint32_t c = 0;
  for (size_t i = 0; i < line.length(); i++) {
    if (line[i] == ',') c++;
  }
  return c;
}

static void finalizeAndVerifyTestRecording() {
  String path = currentFile;
  String fname = getCurrentSessionName();
  uint32_t actualDurMs = millis() - testRecStartMs;

  stopRecording();
  sessionFinalized = true;

  testRecRes.running = false;
  testRecRes.fileName = fname;
  testRecRes.durationMs = actualDurMs;
  testRecRes.mpuObserved = testRecMpuSeen;
  testRecRes.fileSize = 0;
  testRecRes.validSamples = 0;
  testRecRes.passed = false;

  if (!sdOK || path.length() == 0) {
    testRecRes.errorDetail = sdError;
    testRecRes.summary = "TEST RECORDING FAILED";
    return;
  }

  File vf = SD.open(path, FILE_READ);
  if (!vf) {
    testRecRes.errorDetail = "Failed reopening CSV for verification";
    testRecRes.summary = "TEST RECORDING FAILED";
    return;
  }

  testRecRes.fileSize = vf.size();
  bool headerValid = false;
  uint32_t validRows = 0;

  if (vf.available()) {
    String hdr = vf.readStringUntil('\n');
    hdr.trim();
    headerValid = (hdr == CSV_HEADER);
  }
  while (vf.available()) {
    String row = vf.readStringUntil('\n');
    row.trim();
    if (row.length() == 0) continue;
    // Expect 17 comma-separated fields (16 commas)
    if (countCommas(row) == 16) {
      validRows++;
    }
  }
  vf.close();

  testRecRes.validSamples = validRows;
  recordLastRead("Verify " + fname + " (" + String((unsigned long)validRows) + " rows)");
  refreshCapacityInternal();

  if (headerValid && validRows > 0 && testRecRes.fileSize > strlen(CSV_HEADER)) {
    testRecRes.passed = true;
    testRecRes.errorDetail = "None";
    testRecRes.summary = "Verified " + fname + " (" + String((unsigned long)validRows) + " samples)";
  } else {
    testRecRes.passed = false;
    testRecRes.errorDetail = headerValid ? "No valid sample rows verified" : "CSV header verification failed";
    testRecRes.summary = "TEST RECORDING FAILED";
  }
}

bool startTestRecording(String *outMsg) {
  if (diagPhase != SdDiagPhase::IDLE) {
    if (outMsg) *outMsg = "Wait for MicroSD diagnostic test to finish";
    return false;
  }
  if (recording || testRecActive) {
    if (outMsg) *outMsg = "Recording already active";
    return false;
  }
  if (!sdOK) {
    if (outMsg) *outMsg = "MicroSD not initialized: " + sdError;
    return false;
  }

  testRecRes = TestRecResult();
  testRecRes.hasRun = true;
  testRecRes.running = true;
  testRecRes.summary = "Recording 10 s real sensor test...";
  testRecRes.errorDetail = "None";

  if (!createSessionWithPrefix("TD")) {
    testRecRes.running = false;
    testRecRes.errorDetail = sdError;
    testRecRes.summary = "TEST RECORDING FAILED";
    if (outMsg) *outMsg = "Test recording failed: " + sdError;
    return false;
  }

  logFile = SD.open(currentFile, FILE_APPEND);
  if (!logFile) {
    testRecRes.running = false;
    sdOK = false;
    cardDetected = false;
    sdError = "Failed opening diagnostic CSV";
    testRecRes.errorDetail = sdError;
    testRecRes.summary = "TEST RECORDING FAILED";
    refreshCapacityInternal();
    if (outMsg) *outMsg = sdError;
    return false;
  }

  recording = true;
  testRecActive = true;
  testRecStartMs = millis();
  segmentStartMs = testRecStartMs;
  lastFlushMs = testRecStartMs;
  testRecMpuSeen = false;
  writeBufLen = 0;
  testRecRes.fileName = getCurrentSessionName();

  if (outMsg) *outMsg = "10 s test recording started: " + testRecRes.fileName;
  return true;
}

void updateStorageTasks(const SensorData &d) {
  uint32_t now = millis();

  // Track real sensor test recording progress (10 seconds non-blocking)
  if (testRecActive) {
    if (d.mpuOK) testRecMpuSeen = true;
    if (!recording) {
      // Stopped early or write failure occurred
      testRecActive = false;
      testRecRes.running = false;
      testRecRes.passed = false;
      testRecRes.errorDetail = sdOK ? "Recording stopped before 10 s completion" : sdError;
      testRecRes.summary = "TEST RECORDING STOPPED";
    } else if (now - testRecStartMs >= TEST_REC_DURATION_MS) {
      finalizeAndVerifyTestRecording();
    }
  }

  // Non-blocking MicroSD diagnostic state machine
  if (diagPhase == SdDiagPhase::IDLE || (int32_t)(now - diagStepDueMs) < 0) {
    return;
  }

  switch (diagPhase) {
    case SdDiagPhase::CHECK_CARD: {
      if (!sdOK) {
        diagRes.stepInit = -1;
        diagRes.errorDetail = sdError;
        finishDiag(false);
        return;
      }
      if (!probeLiveCardPresence()) {
        SD.end();
        sdOK = false;
        cardDetected = false;
        sdError = "Card missing or not responding";
        diagRes.stepInit = -1;
        diagRes.errorDetail = sdError;
        finishDiag(false);
        return;
      }
      diagRes.stepInit = 1;

      File root = SD.open("/");
      if (!root || !root.isDirectory()) {
        if (root) root.close();
        diagRes.stepFsAccess = -1;
        diagRes.errorDetail = "Root filesystem inaccessible";
        finishDiag(false);
        return;
      }
      root.close();

      refreshCapacityInternal();
      if (infoSnap.totalBytes > 0 && infoSnap.availBytes < diagPayloadLen + 512) {
        diagRes.stepFsAccess = -1;
        diagRes.errorDetail = "MicroSD storage full";
        finishDiag(false);
        return;
      }
      diagRes.stepFsAccess = 1;

      diagRes.tempFile = findNextUnusedDiagTmpPath();
      if (SD.exists(diagRes.tempFile)) {
        diagRes.stepCreate = -1;
        diagRes.errorDetail = "Could not allocate unique temp file";
        finishDiag(false);
        return;
      }
      diagFile = SD.open(diagRes.tempFile, FILE_WRITE);
      if (!diagFile) {
        diagRes.stepCreate = -1;
        diagRes.errorDetail = "Failed creating temp diagnostic file";
        finishDiag(false);
        return;
      }
      diagRes.stepCreate = 1;

      diagPhase = SdDiagPhase::WRITE_FILE;
      diagStepDueMs = now + DIAG_STEP_GAP_MS;
      showSdDiagProgress(SdDiagOledStage::WRITING);
      break;
    }

    case SdDiagPhase::WRITE_FILE: {
      uint32_t t0 = micros();
      size_t written = diagFile.write((const uint8_t *)diagPayload, diagPayloadLen);
      diagFile.flush();
      diagFile.close();
      uint32_t t1 = micros();

      diagRes.writeUs = t1 - t0;
      diagRes.bytesWritten = written;

      if (written != diagPayloadLen) {
        diagRes.stepWrite = -1;
        diagRes.stepFlushClose = -1;
        diagRes.errorDetail = "Write mismatch (" + String((unsigned long)written) +
                              "/" + String((unsigned long)diagPayloadLen) + " B)";
        if (SD.exists(diagRes.tempFile)) SD.remove(diagRes.tempFile);
        finishDiag(false);
        return;
      }
      diagRes.stepWrite = 1;
      diagRes.stepFlushClose = 1;
      recordLastWrite("Diag " + diagRes.tempFile.substring(1) + " (" + String((unsigned long)written) + " B)");

      diagPhase = SdDiagPhase::READ_FILE;
      diagStepDueMs = now + DIAG_STEP_GAP_MS;
      showSdDiagProgress(SdDiagOledStage::READING);
      break;
    }

    case SdDiagPhase::READ_FILE: {
      File rf = SD.open(diagRes.tempFile, FILE_READ);
      if (!rf) {
        diagRes.stepReopen = -1;
        diagRes.errorDetail = "Failed reopening temp file for read";
        if (SD.exists(diagRes.tempFile)) SD.remove(diagRes.tempFile);
        finishDiag(false);
        return;
      }
      diagRes.stepReopen = 1;

      uint32_t t0 = micros();
      size_t readLen = 0;
      while (rf.available() && readLen < sizeof(diagReadBuf) - 1) {
        int ch = rf.read();
        if (ch < 0) break;
        diagReadBuf[readLen++] = (char)ch;
      }
      diagReadBuf[readLen] = '\0';
      rf.close();
      uint32_t t1 = micros();

      diagRes.readUs = t1 - t0;
      diagRes.bytesRead = readLen;
      if (readLen == 0) {
        diagRes.stepRead = -1;
        diagRes.errorDetail = "Read returned 0 bytes";
        if (SD.exists(diagRes.tempFile)) SD.remove(diagRes.tempFile);
        finishDiag(false);
        return;
      }
      diagRes.stepRead = 1;
      recordLastRead("Diag " + diagRes.tempFile.substring(1) + " (" + String((unsigned long)readLen) + " B)");

      diagPhase = SdDiagPhase::VERIFY_AND_CLEANUP;
      diagStepDueMs = now + DIAG_STEP_GAP_MS;
      showSdDiagProgress(SdDiagOledStage::VERIFYING);
      break;
    }

    case SdDiagPhase::VERIFY_AND_CLEANUP: {
      bool matched = (diagRes.bytesRead == diagPayloadLen) &&
                     (memcmp(diagReadBuf, diagPayload, diagPayloadLen) == 0);
      diagRes.stepCompare = matched ? 1 : -1;
      if (!matched) {
        diagRes.errorDetail = "Read data differed from written payload";
      }

      bool deleted = SD.remove(diagRes.tempFile) && !SD.exists(diagRes.tempFile);
      diagRes.stepDelete = deleted ? 1 : -1;
      if (!deleted && diagRes.errorDetail == "None") {
        diagRes.errorDetail = "Failed deleting temporary diagnostic file";
      }

      bool ok = (diagRes.stepInit == 1 &&
                 diagRes.stepFsAccess == 1 &&
                 diagRes.stepCreate == 1 &&
                 diagRes.stepWrite == 1 &&
                 diagRes.stepFlushClose == 1 &&
                 diagRes.stepReopen == 1 &&
                 diagRes.stepRead == 1 &&
                 diagRes.stepCompare == 1 &&
                 diagRes.stepDelete == 1);
      finishDiag(ok);
      break;
    }

    default:
      diagPhase = SdDiagPhase::IDLE;
      break;
  }
}

const StorageInfoSnapshot &getStorageInfoSnapshot() { return infoSnap; }
const SdDiagResult &getSdDiagResult() { return diagRes; }
const TestRecResult &getTestRecResult() { return testRecRes; }

uint32_t getTestRecRemainingMs() {
  if (!testRecActive) return 0;
  uint32_t elapsed = millis() - testRecStartMs;
  return (elapsed >= TEST_REC_DURATION_MS) ? 0 : (TEST_REC_DURATION_MS - elapsed);
}

String getCurrentSessionName() {
  if (currentFile.length() == 0) return String("None");
  if (currentFile[0] == '/') return currentFile.substring(1);
  return currentFile;
}

String getCurrentSessionId() {
  if (currentSessionId.length() == 0) return String("None");
  return currentSessionId;
}

uint32_t getSavedSessionCount() {
  return savedCount;
}

uint32_t getSessionDurationMs() {
  if (currentFile.length() == 0) return 0;
  if (recording) return sessionAccumMs + (millis() - segmentStartMs);
  return sessionAccumMs;
}

uint32_t getSessionSampleCount() {
  return sessionSamples;
}

String sessionListJson() {
  if (!sdOK) return "[]";
  File root = SD.open("/");
  if (!root) return "[]";

  String out = "[";
  bool first = true;
  uint32_t count = 0;

  File f = root.openNextFile();
  while (f) {
    if (!f.isDirectory()) {
      String name = String(f.name());
      int slash = name.lastIndexOf('/');
      if (slash >= 0) name = name.substring(slash + 1);
      String norm;
      if (isValidRecordingName(name, norm)) {
        if (!first) out += ",";
        first = false;
        const char *kind = norm.startsWith("TD") ? "diag" : "session";
        out += "{\"name\":\"" + norm + "\",\"size\":" + String((unsigned long)f.size()) +
               ",\"kind\":\"" + kind + "\"}";
        count++;
      }
    }
    f.close();
    f = root.openNextFile();
  }
  root.close();
  out += "]";
  savedCount = count;
  infoSnap.savedSessions = count;
  return out;
}

bool sendSessionFile(const String &rawName) {
  if (!sdOK) return false;
  String norm;
  if (!isValidRecordingName(rawName, norm)) return false;

  String path = "/" + norm;
  if (!SD.exists(path)) return false;

  if (recording && currentFile == path) {
    flushWriteBufferInternal(true);
  }

  File f = SD.open(path, FILE_READ);
  if (!f) return false;
  size_t sz = f.size();
  server.sendHeader("Content-Disposition", "attachment; filename=" + norm);
  server.streamFile(f, "text/csv");
  f.close();
  recordLastRead("Download " + norm + " (" + String((unsigned long)sz) + " B)");
  return true;
}

bool sendSessionPreview(const String &rawName) {
  if (!sdOK) return false;
  String norm;
  if (!isValidRecordingName(rawName, norm)) return false;

  String path = "/" + norm;
  if (!SD.exists(path)) return false;

  if (recording && currentFile == path) {
    flushWriteBufferInternal(true);
  }

  File f = SD.open(path, FILE_READ);
  if (!f) return false;

  size_t totalBytes = f.size();
  String preview;
  preview.reserve(4096);
  const size_t MAX_PREVIEW_BYTES = 5120;
  const int MAX_HEAD_LINES = 45;
  int lines = 0;

  while (f.available() && preview.length() < MAX_PREVIEW_BYTES && lines < MAX_HEAD_LINES) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      preview += line + "\n";
      lines++;
    }
  }
  bool truncated = f.available() > 0;
  f.close();
  recordLastRead("Preview " + norm + " (" + String((unsigned long)preview.length()) + " B)");

  server.sendHeader("X-File-Bytes", String((unsigned long)totalBytes));
  server.sendHeader("X-Preview-Truncated", truncated ? "1" : "0");
  server.send(200, "text/plain", preview);
  return true;
}
