#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "cyd_display.h"

CydDisplay display;
SPIClass diagnosticTouchBus(HSPI);
// Deliberately poll pressure directly: no reliance on the GPIO36 IRQ wire.
XPT2046_Touchscreen diagnosticTouch(33);
uint32_t lastPaint=0, sampleCount=0, pressCount=0;
bool wasPressed=false;

void setup() {
  Serial.begin(115200);
  pinMode(33,OUTPUT);digitalWrite(33,HIGH);
  pinMode(15,OUTPUT);digitalWrite(15,HIGH);
  pinMode(36,INPUT);
  pinMode(21,OUTPUT);digitalWrite(21,HIGH);
  display.init();display.setRotation(1);display.fillScreen(TFT_BLACK);
  diagnosticTouchBus.begin(25,39,32,33);
  diagnosticTouch.begin(diagnosticTouchBus);
  diagnosticTouch.setRotation(1);
  display.setTextColor(TFT_WHITE,TFT_BLACK);
  display.drawString("CYD RAW TOUCH TEST",8,8,2);
  display.drawString("Press firmly with plastic stylus",8,32,2);
  display.drawString("X/Y should change as you move",8,54,2);
  display.drawString("No calibration or Bluetooth used",8,210,2);
  Serial.println("CYD raw touch diagnostic: polling, no interrupt; no settings written");
}

void loop() {
  TS_Point point=diagnosticTouch.getPoint();
  bool pressed=point.z>=400;
  if(pressed&&!wasPressed)pressCount++;
  wasPressed=pressed;sampleCount++;
  if(millis()-lastPaint>=150){
    lastPaint=millis();
    display.fillRect(0,80,320,126,TFT_BLACK);
    display.setTextColor(pressed?TFT_GREEN:TFT_WHITE,TFT_BLACK);
    char line[64];
    snprintf(line,sizeof(line),"Raw X: %d  Y: %d",point.x,point.y);
    display.drawString(line,8,84,2);
    snprintf(line,sizeof(line),"Pressure Z: %d  IRQ: %d",point.z,digitalRead(36));
    display.drawString(line,8,110,2);
    snprintf(line,sizeof(line),"Presses: %lu  Samples: %lu",(unsigned long)pressCount,(unsigned long)sampleCount);
    display.drawString(line,8,136,2);
    display.drawString(pressed?"PRESSURE DETECTED":"Waiting for pressure",8,166,2);
    Serial.printf("TOUCH X=%d Y=%d Z=%d IRQ=%d presses=%lu\n",point.x,point.y,point.z,digitalRead(36),(unsigned long)pressCount);
  }
  delay(10);
}
