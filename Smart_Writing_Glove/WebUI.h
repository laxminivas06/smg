#pragma once
#include <Arduino.h>

void initWeb();
void webLoop();
bool isWifiReady();
String getWifiIP();
uint8_t getWifiClientCount();
