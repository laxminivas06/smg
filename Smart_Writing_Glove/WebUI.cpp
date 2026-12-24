#include "WebUI.h"
#include "WebAssets.h"
#include "Config.h"
#include "Sensors.h"
#include "Storage.h"
#include "DisplayUI.h"
#include "Controls.h"
#include "Calibration.h"
#include <WiFi.h>
#include <WebServer.h>

WebServer server(80);
static bool wifiReady = false;
extern SensorData sensor;

static void escapeJson(const String &in, char *out, size_t outSize) {
  size_t j = 0;
  for (size_t i = 0; i < in.length() && j + 2 < outSize; i++) {
    char c = in[i];
    if (c == '\\' || c == '"') {
      if (j + 3 >= outSize) break;
      out[j++] = '\\';
      out[j++] = c;
    } else if (c == '\n' || c == '\r' || c == '\t') {
      out[j++] = ' ';
    } else {
      out[j++] = c;
    }
  }
  out[j] = '\0';
}

static void sendJsonResult(bool ok, const String &msg) {
  char safeMsg[160];
  escapeJson(msg, safeMsg, sizeof(safeMsg));
  char buf[220];
  snprintf(buf, sizeof(buf), "{\"ok\":%s,\"message\":\"%s\"}",
           ok ? "true" : "false", safeMsg);
  server.send(ok ? 200 : 400, "application/json", buf);
}

static void sendStatus() {
  const CalibrationConfig &cal = getCalibrationConfig();
  String ip = getWifiIP();
  String sess = getCurrentSessionName();

  char safeMsg[128], safeCalMsg[128], safeSdErr[64], safeSess[32], safeKey[16];
  escapeJson(getLastStatusMessage(), safeMsg, sizeof(safeMsg));
  escapeJson(getCalibStatusMessage(), safeCalMsg, sizeof(safeCalMsg));
  escapeJson(storageErrorText(), safeSdErr, sizeof(safeSdErr));
  escapeJson(sess, safeSess, sizeof(safeSess));
  escapeJson(getLastActiveKey(), safeKey, sizeof(safeKey));

  char buf[1536];
  snprintf(
      buf, sizeof(buf),
      "{\"wifi\":%s,\"ssid\":\"%s\",\"ip\":\"%s\",\"clients\":%u,"
      "\"mpu\":%s,\"mpuAddr\":\"0x%02X\",\"mpuWho\":\"0x%02X\",\"mpuErr\":%lu,"
      "\"sd\":%s,\"sdDet\":%s,\"sdErr\":\"%s\","
      "\"oled\":%s,\"oledAddr\":\"0x%02X\",\"oledPage\":%u,"
      "\"recording\":%s,\"diagRun\":%s,\"testRec\":%s,\"testRemMs\":%lu,"
      "\"session\":\"%s\",\"savedCount\":%lu,\"durMs\":%lu,\"samples\":%lu,"
      "\"message\":\"%s\",\"key\":\"%s\",\"uptimeMs\":%lu,"
      "\"ax\":%.3f,\"ay\":%.3f,\"az\":%.3f,"
      "\"gx\":%.2f,\"gy\":%.2f,\"gz\":%.2f,"
      "\"roll\":%.1f,\"pitch\":%.1f,\"yaw\":%.1f,\"temp\":%.1f,"
      "\"gMag\":%.2f,\"dAcc\":%.3f,"
      "\"f1\":%d,\"f2\":%d,\"f1Pct\":%.1f,\"f2Pct\":%.1f,"
      "\"t1\":%s,\"t2\":%s,\"grip\":%s,"
      "\"actCode\":%u,\"act\":\"%s\","
      "\"calActive\":%s,\"calTask\":\"%s\",\"calOk\":%s,\"calMsg\":\"%s\","
      "\"gCal\":%s,\"f1Cal\":%s,\"f2Cal\":%s,"
      "\"f1Zero\":%u,\"f1Ref\":%u,\"f2Zero\":%u,\"f2Ref\":%u,"
      "\"pOn\":%.1f,\"pOff\":%.1f,\"gOn\":%.1f,\"gOff\":%.1f,"
      "\"aOn\":%.2f,\"aOff\":%.2f,\"holdMs\":%lu}",
      wifiReady ? "true" : "false", WIFI_SSID, ip.c_str(), (unsigned)getWifiClientCount(),
      sensor.mpuOK ? "true" : "false", sensor.mpuAddress, sensor.mpuWhoAmI,
      (unsigned long)sensor.mpuErrorCount,
      storageReady() ? "true" : "false", isSdCardDetected() ? "true" : "false", safeSdErr,
      isDisplayReady() ? "true" : "false", getDisplayAddress(), (unsigned)(getDisplayPage() + 1),
      isRecording() ? "true" : "false", isSdDiagRunning() ? "true" : "false",
      isTestRecordingActive() ? "true" : "false", (unsigned long)getTestRecRemainingMs(),
      safeSess, (unsigned long)getSavedSessionCount(),
      (unsigned long)getSessionDurationMs(), (unsigned long)getSessionSampleCount(),
      safeMsg, safeKey, (unsigned long)millis(),
      sensor.ax, sensor.ay, sensor.az,
      sensor.gx, sensor.gy, sensor.gz,
      sensor.roll, sensor.pitch, sensor.relYaw, sensor.temperature,
      sensor.gyroMag, sensor.dynAcc,
      sensor.fsr1, sensor.fsr2, sensor.fsr1Pct, sensor.fsr2Pct,
      sensor.touch1 ? "true" : "false", sensor.touch2 ? "true" : "false",
      sensor.gripDetected ? "true" : "false",
      (unsigned)sensor.activity, activityStateLabel(sensor.activity),
      isCalibrationActive() ? "true" : "false", getCalibTaskName(),
      didLastCalibSucceed() ? "true" : "false", safeCalMsg,
      cal.gyroCalibrated ? "true" : "false",
      (cal.fsr1ZeroCalibrated && cal.fsr1RefCalibrated) ? "true" : "false",
      (cal.fsr2ZeroCalibrated && cal.fsr2RefCalibrated) ? "true" : "false",
      cal.fsr1Zero, cal.fsr1Ref, cal.fsr2Zero, cal.fsr2Ref,
      cal.pressureOnPct, cal.pressureOffPct, cal.gyroOnDps, cal.gyroOffDps,
      cal.accOnG, cal.accOffG, (unsigned long)cal.activityHoldMs);

  server.send(200, "application/json", buf);
}

static void sendSdStatus() {
  const StorageInfoSnapshot &info = getStorageInfoSnapshot();
  const SdDiagResult &diag = getSdDiagResult();
  const TestRecResult &tr = getTestRecResult();

  char sType[24], sWr[80], sRd[80], sErr[96];
  char sTmp[32], sDSum[64], sDErr[96];
  char sTFile[32], sTSum[64], sTErr[96];

  escapeJson(info.cardType, sType, sizeof(sType));
  escapeJson(info.lastWriteOp, sWr, sizeof(sWr));
  escapeJson(info.lastReadOp, sRd, sizeof(sRd));
  escapeJson(info.errorDetail, sErr, sizeof(sErr));
  escapeJson(diag.tempFile, sTmp, sizeof(sTmp));
  escapeJson(diag.summary, sDSum, sizeof(sDSum));
  escapeJson(diag.errorDetail, sDErr, sizeof(sDErr));
  escapeJson(tr.fileName, sTFile, sizeof(sTFile));
  escapeJson(tr.summary, sTSum, sizeof(sTSum));
  escapeJson(tr.errorDetail, sTErr, sizeof(sTErr));

  char buf[2048];
  snprintf(
      buf, sizeof(buf),
      "{\"cardDetected\":%s,\"initialized\":%s,\"cardType\":\"%s\","
      "\"cardSizeBytes\":%llu,\"totalBytes\":%llu,\"usedBytes\":%llu,\"availBytes\":%llu,"
      "\"usagePct\":%.1f,\"savedSessions\":%lu,"
      "\"lastWriteOp\":\"%s\",\"lastWriteMs\":%lu,"
      "\"lastReadOp\":\"%s\",\"lastReadMs\":%lu,"
      "\"uptimeMs\":%lu,\"errorDetail\":\"%s\","
      "\"recording\":%s,\"diagRunning\":%s,\"testRecRunning\":%s,\"testRemMs\":%lu,"
      "\"diag\":{\"hasRun\":%s,\"running\":%s,\"passed\":%s,"
      "\"steps\":{\"init\":%d,\"fs\":%d,\"create\":%d,\"write\":%d,"
      "\"flush\":%d,\"reopen\":%d,\"read\":%d,\"compare\":%d,\"delete\":%d},"
      "\"writeUs\":%lu,\"readUs\":%lu,"
      "\"bytesExp\":%lu,\"bytesWr\":%lu,\"bytesRd\":%lu,"
      "\"tempFile\":\"%s\",\"summary\":\"%s\",\"error\":\"%s\"},"
      "\"testRec\":{\"hasRun\":%s,\"running\":%s,\"passed\":%s,\"mpuObserved\":%s,"
      "\"fileName\":\"%s\",\"fileSize\":%lu,\"validSamples\":%lu,"
      "\"durationMs\":%lu,\"summary\":\"%s\",\"error\":\"%s\"}}",
      info.cardDetected ? "true" : "false",
      info.initialized ? "true" : "false",
      sType,
      (unsigned long long)info.cardSizeBytes,
      (unsigned long long)info.totalBytes,
      (unsigned long long)info.usedBytes,
      (unsigned long long)info.availBytes,
      info.usagePct,
      (unsigned long)info.savedSessions,
      sWr, (unsigned long)info.lastWriteMs,
      sRd, (unsigned long)info.lastReadMs,
      (unsigned long)millis(), sErr,
      isRecording() ? "true" : "false",
      isSdDiagRunning() ? "true" : "false",
      isTestRecordingActive() ? "true" : "false",
      (unsigned long)getTestRecRemainingMs(),
      diag.hasRun ? "true" : "false",
      diag.running ? "true" : "false",
      diag.overallPassed ? "true" : "false",
      (int)diag.stepInit, (int)diag.stepFsAccess, (int)diag.stepCreate,
      (int)diag.stepWrite, (int)diag.stepFlushClose, (int)diag.stepReopen,
      (int)diag.stepRead, (int)diag.stepCompare, (int)diag.stepDelete,
      (unsigned long)diag.writeUs, (unsigned long)diag.readUs,
      (unsigned long)diag.bytesExpected, (unsigned long)diag.bytesWritten,
      (unsigned long)diag.bytesRead,
      sTmp, sDSum, sDErr,
      tr.hasRun ? "true" : "false",
      tr.running ? "true" : "false",
      tr.passed ? "true" : "false",
      tr.mpuObserved ? "true" : "false",
      sTFile, (unsigned long)tr.fileSize, (unsigned long)tr.validSamples,
      (unsigned long)tr.durationMs, sTSum, sTErr);

  server.send(200, "application/json", buf);
}

static GloveCommand parseAction(const String &act) {
  if (act == "start")          return GloveCommand::START_RECORDING;
  if (act == "stop")           return GloveCommand::STOP_RECORDING;
  if (act == "save")           return GloveCommand::SAVE_SESSION;
  if (act == "new")            return GloveCommand::NEW_SESSION;
  if (act == "calib_gyro")     return GloveCommand::CALIBRATE_GYRO;
  if (act == "calib_fsr_zero") return GloveCommand::CALIBRATE_FSR_ZERO;
  if (act == "calib_fsr_ref")  return GloveCommand::CALIBRATE_FSR_REF;
  if (act == "calib_reset")    return GloveCommand::CALIBRATE_RESET;
  if (act == "oled_next")      return GloveCommand::OLED_NEXT_PAGE;
  if (act == "oled_prev")      return GloveCommand::OLED_PREV_PAGE;
  if (act == "oled_home")      return GloveCommand::OLED_HOME_PAGE;
  if (act == "clear_vis")      return GloveCommand::CLEAR_DASHBOARD_VIS;
  if (act == "retry_sd")       return GloveCommand::RETRY_STORAGE;
  if (act == "sd_test")        return GloveCommand::RUN_SD_DIAG;
  if (act == "sd_refresh")     return GloveCommand::REFRESH_SD_INFO;
  if (act == "test_rec")       return GloveCommand::RUN_TEST_RECORDING;
  return GloveCommand::NONE;
}

static void handleCommandApi() {
  String act = server.hasArg("action") ? server.arg("action") : "";
  GloveCommand cmd = parseAction(act);
  if (cmd == GloveCommand::NONE) {
    sendJsonResult(false, "Unknown action");
    return;
  }
  CommandResult res = executeCommand(cmd, "WEB");
  sendJsonResult(res.ok, res.message);
}

static void handleThresholdsApi() {
  const CalibrationConfig &cur = getCalibrationConfig();
  float pOn  = server.hasArg("pOn")  ? server.arg("pOn").toFloat()  : cur.pressureOnPct;
  float pOff = server.hasArg("pOff") ? server.arg("pOff").toFloat() : cur.pressureOffPct;
  float gOn  = server.hasArg("gOn")  ? server.arg("gOn").toFloat()  : cur.gyroOnDps;
  float gOff = server.hasArg("gOff") ? server.arg("gOff").toFloat() : cur.gyroOffDps;
  float aOn  = server.hasArg("aOn")  ? server.arg("aOn").toFloat()  : cur.accOnG;
  float aOff = server.hasArg("aOff") ? server.arg("aOff").toFloat() : cur.accOffG;
  uint32_t holdMs = server.hasArg("holdMs") ? (uint32_t)server.arg("holdMs").toInt() : cur.activityHoldMs;

  String msg;
  bool ok = updateActivityThresholds(pOn, pOff, gOn, gOff, aOn, aOff, holdMs, msg);
  setStatusMessage(msg);
  sendJsonResult(ok, msg);
}

void initWeb() {
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  wifiReady = WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_HTML);
  });
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/api/sd/status", HTTP_GET, sendSdStatus);
  server.on("/api/sd/test", HTTP_POST, []() {
    CommandResult res = executeCommand(GloveCommand::RUN_SD_DIAG, "WEB_SD_TEST");
    sendJsonResult(res.ok, res.message);
  });
  server.on("/api/sd/refresh", HTTP_POST, []() {
    CommandResult res = executeCommand(GloveCommand::REFRESH_SD_INFO, "WEB_SD_REFRESH");
    sendJsonResult(res.ok, res.message);
  });
  server.on("/api/sd/retry", HTTP_POST, []() {
    CommandResult res = executeCommand(GloveCommand::RETRY_STORAGE, "WEB_SD_RETRY");
    sendJsonResult(res.ok, res.message);
  });
  server.on("/api/sd/test_rec", HTTP_POST, []() {
    CommandResult res = executeCommand(GloveCommand::RUN_TEST_RECORDING, "WEB_TEST_REC");
    sendJsonResult(res.ok, res.message);
  });
  server.on("/api/sessions", HTTP_GET, []() {
    server.send(200, "application/json", sessionListJson());
  });
  server.on("/api/cmd", HTTP_POST, handleCommandApi);
  server.on("/api/thresholds", HTTP_POST, handleThresholdsApi);
  server.on("/api/preview", HTTP_GET, []() {
    if (!server.hasArg("file") || !sendSessionPreview(server.arg("file"))) {
      server.send(404, "text/plain", "Session file not found or invalid name");
    }
  });
  server.on("/download", HTTP_GET, []() {
    if (!server.hasArg("file") || !sendSessionFile(server.arg("file"))) {
      server.send(404, "text/plain", "Session file not found or invalid name");
    }
  });
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });

  server.begin();
  Serial.printf("WiFi AP status: %s\n", wifiReady ? "READY" : "ERROR");
  Serial.printf("WiFi AP SSID: %s\n", WIFI_SSID);
  Serial.printf("WiFi AP IP: http://%s\n", getWifiIP().c_str());
}

bool isWifiReady() { return wifiReady; }
String getWifiIP() { return wifiReady ? WiFi.softAPIP().toString() : String("0.0.0.0"); }
uint8_t getWifiClientCount() { return wifiReady ? (uint8_t)WiFi.softAPgetStationNum() : 0; }
void webLoop() { server.handleClient(); }
