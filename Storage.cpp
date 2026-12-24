#include "Storage.h"
#include "Config.h"
#include <SPI.h>
#include <SD.h>
#include <WebServer.h>

static bool sdOK=false, recording=false;
static File logFile;
static String currentFile="";
static uint32_t sessionNo=1;
extern WebServer server;

bool storageReady(){ return sdOK; }
bool isRecording(){ return recording; }
static String nextName(){
  char name[16];
  for (uint32_t n=1; n<10000; n++) { snprintf(name,sizeof(name),"/S%04lu.CSV",(unsigned long)n); if(!SD.exists(name)){sessionNo=n;return String(name);} }
  return "/SESSION.CSV";
}
void initStorage(){
  SPI.begin(PIN_SD_SCK,PIN_SD_MISO,PIN_SD_MOSI,PIN_SD_CS);
  sdOK=SD.begin(PIN_SD_CS,SPI,10000000);
  Serial.println(sdOK?"MicroSD ready":"MicroSD not available; check module voltage, wiring and card format");
}
void newSession(){
  if(!sdOK) return;
  stopRecording();
  currentFile=nextName();
  File f=SD.open(currentFile,FILE_WRITE);
  if(f){ f.println("ms,acc_x_g,acc_y_g,acc_z_g,gyro_x_dps,gyro_y_dps,gyro_z_dps,temp_c,fsr1,fsr2,key,event"); f.close(); }
}
void startRecording(){
  if(!sdOK) return;
  if(currentFile.length()==0) newSession();
  if(currentFile.length()==0) return;
  logFile=SD.open(currentFile,FILE_APPEND);
  recording=(bool)logFile;
}
void stopRecording(){ if(logFile){logFile.flush();logFile.close();} recording=false; }
void appendSample(const SensorData &d,const String &key){
  if(!recording || !logFile) return;
  logFile.printf("%lu,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%d,%d,%s,\n",(unsigned long)millis(),d.ax,d.ay,d.az,d.gx,d.gy,d.gz,d.temperature,d.fsr1,d.fsr2,key.c_str());
  static uint32_t lastFlush=0; if(millis()-lastFlush>1000){logFile.flush();lastFlush=millis();}
}
void saveMarker(const String &marker){
  if(!sdOK) return;
  if(currentFile.length()==0) newSession();
  if(currentFile.length()==0) return;
  bool was=recording; if(was) stopRecording();
  File f=SD.open(currentFile,FILE_APPEND);
  if(f){ f.printf("%lu,,,,,,,,,,,%s\n",(unsigned long)millis(),marker.c_str()); f.close(); }
  if(was) startRecording();
}
String sessionListJson(){
  if(!sdOK) return "[]";
  String out="["; File root=SD.open("/"); bool first=true;
  File f=root.openNextFile();
  while(f){ String name=String(f.name()); int slash=name.lastIndexOf('/'); if(slash>=0) name=name.substring(slash+1); name.toUpperCase();
    if(name.startsWith("S") && name.endsWith(".CSV")) { if(!first) out+=","; first=false; out+="\""+name+"\""; }
    f.close(); f=root.openNextFile();
  }
  root.close(); out+="]"; return out;
}
bool sendSessionFile(const String &name){
  if(!sdOK || name.length()!=9 || name[0]!='S' || name.substring(5)!=".CSV") return false;
  for(int i=1;i<5;i++) if(!isDigit(name[i])) return false;
  String path="/"+name;
  if(!SD.exists(path)) return false;
  File f=SD.open(path,FILE_READ); if(!f) return false;
  server.sendHeader("Content-Disposition","attachment; filename="+name);
  server.streamFile(f,"text/csv"); f.close(); return true;
}
