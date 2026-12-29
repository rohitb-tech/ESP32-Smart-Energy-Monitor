#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_SSD1306.h>
#include <esp_system.h>
#include <esp_timer.h>
#include "meter.h"
#include "dashboard.h"

WebServer web(80);
Adafruit_SSD1306 display(128,64,&Wire,-1);
Meter meter;
bool screen=false;
uint32_t previous=0;
char sampleJson[180];
uint32_t secondsUp(){ return esp_timer_get_time()/1000000ULL; }

bool readRegister(uint8_t reg, uint16_t &value) {
  Wire.beginTransmission(0x40);
  Wire.write(reg);
  if (Wire.endTransmission(false)!=0) return false;
  if (Wire.requestFrom((uint8_t)0x40,(size_t)2)!=2) return false;
  value=uint16_t(Wire.read())<<8;
  value|=Wire.read();
  return true;
}

void measure(){
  uint16_t bus=0, shunt=0;
  bool ok=readRegister(2,bus) && readRegister(1,shunt);
  meter.update(millis(),bus,(int16_t)shunt,ok);
  unsigned long sec=secondsUp();
  if (meter.valid) {
    snprintf(sampleJson,sizeof sampleJson,
      R"json({"sec":%lu,"v":%.3f,"a":%.5f,"w":%.6f,"wh":%.9f})json",
      sec,meter.v,meter.a,meter.w,meter.wh);
    Serial.printf("%lu,%.3f,%.5f,%.6f,%.9f\n",sec,meter.v,meter.a,meter.w,meter.wh);
  } else Serial.println("# Check INA219 and polarity");
  if (!screen) return;
  display.clearDisplay();
  display.setCursor(0,0);
  display.println("CURRENT / DC");
  if (meter.valid) {
    display.printf("%.3f V\n%.1f mA\n%.3f W\n%.5f Wh\n",meter.v,meter.a*1000,meter.w,meter.wh);
  } else display.println("CHECK SENSOR / LOAD");
  display.println(WiFi.softAPIP());
  display.display();
}

void setup(){
  Serial.begin(115200);
  Wire.begin(21,22);
  Wire.beginTransmission(0x3C);
  screen=Wire.endTransmission()==0 && display.begin(SSD1306_SWITCHCAPVCC,0x3C,false,false);
  if(screen){
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
  }
  // INA219 power-on defaults select continuous bus and shunt conversion.
  WiFi.mode(WIFI_AP);
  char pass[17];
  snprintf(pass,sizeof pass,"%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random());
  if (!WiFi.softAP("Current-ESP32",pass)) {
    Serial.println("# AP error. Restart board.");
  } else {
    Serial.printf("# WiFi Current-ESP32 password %s\n",pass);
    Serial.print("# http://");
    Serial.println(WiFi.softAPIP());
  }
  Serial.println("seconds,V,A,W,Wh");
  web.on("/",HTTP_GET,[]{web.send_P(200,"text/html; charset=utf-8",PAGE);});
  web.on("/api",HTTP_GET,[]{
    web.sendHeader("Cache-Control","no-store");
    if (meter.valid) web.send(200,"application/json",sampleJson);
    else web.send(503,"application/json","{\"error\":\"check sensor\"}");
  });
  web.begin();
  measure();
  previous=millis();
}

void loop(){
  if (millis()-previous>=1000) {
    previous=millis();
    measure();
  }
  web.handleClient();
  delay(2);
}
