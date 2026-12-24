#pragma once
#include <Arduino.h>
#include "Sensors.h"

struct SdDiagResult {
  bool hasRun = false;
  bool running = false;
  bool overallPassed = false;

  // Step statuses: 0 = not run, 1 = PASS, -1 = FAIL
  int8_t stepInit = 0;
  int8_t stepFsAccess = 0;
  int8_t stepCreate = 0;
  int8_t stepWrite = 0;
  int8_t stepFlushClose = 0;
  int8_t stepReopen = 0;
  int8_t stepRead = 0;
  int8_t stepCompare = 0;
  int8_t stepDelete = 0;

  uint32_t writeUs = 0;
  uint32_t readUs = 0;
  size_t bytesExpected = 0;
  size_t bytesWritten = 0;
  size_t bytesRead = 0;
  String tempFile = "";
  String summary = "Not run";
  String errorDetail = "None";
  uint32_t completedMs = 0;
};

struct TestRecResult {
  bool hasRun = false;
  bool running = false;
  bool passed = false;
  bool mpuObserved = false;
  String fileName = "";
  size_t fileSize = 0;
  uint32_t validSamples = 0;
  uint32_t durationMs = 0;
  String summary = "Not run";
  String errorDetail = "None";
};

struct StorageInfoSnapshot {
  bool cardDetected = false;
  bool initialized = false;
  String cardType = "None";
  uint64_t cardSizeBytes = 0;
  uint64_t totalBytes = 0;
  uint64_t usedBytes = 0;
  uint64_t availBytes = 0;
  float usagePct = 0.0f;
  uint32_t savedSessions = 0;
  String lastWriteOp = "None yet";
  uint32_t lastWriteMs = 0;
  String lastReadOp = "None yet";
  uint32_t lastReadMs = 0;
  String errorDetail = "None";
};

void initStorage();
bool reinitStorage();
bool storageReady();
bool isSdCardDetected();
const String &storageErrorText();

bool isRecording();
bool isTestRecordingActive();
bool isSdDiagRunning();

bool startRecording();
bool stopRecording();
bool saveSession();
bool newSession();

void appendSample(const SensorData &d);
void flushStorageBuffer();

// Non-blocking MicroSD diagnostic and 10-second test recording handlers
bool refreshStorageInfo(String *outMsg = nullptr);
bool startSdDiagTest(String *outMsg = nullptr);
bool startTestRecording(String *outMsg = nullptr);
void updateStorageTasks(const SensorData &d);

const StorageInfoSnapshot &getStorageInfoSnapshot();
const SdDiagResult &getSdDiagResult();
const TestRecResult &getTestRecResult();
uint32_t getTestRecRemainingMs();

String getCurrentSessionName();
String getCurrentSessionId();
uint32_t getSavedSessionCount();
uint32_t getSessionDurationMs();
uint32_t getSessionSampleCount();

String sessionListJson();
bool sendSessionFile(const String &name);
bool sendSessionPreview(const String &name);
