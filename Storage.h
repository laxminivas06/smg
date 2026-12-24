#pragma once
#include "Sensors.h"
void initStorage();
bool storageReady();
bool isRecording();
void startRecording();
void stopRecording();
void newSession();
void appendSample(const SensorData &d, const String &key);
void saveMarker(const String &marker);
String sessionListJson();
bool sendSessionFile(const String &name);
