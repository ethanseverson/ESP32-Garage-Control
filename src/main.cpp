#include <Arduino.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include <Wire.h>

#define TFT_BL   4
#define ADC_EN   14

TFT_eSPI tft = TFT_eSPI(135, 240);

void setup() {
  Serial.begin(115200);
  pinMode(ADC_EN, OUTPUT);
  digitalWrite(ADC_EN, HIGH);

  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_GREEN);
  tft.setCursor(10, 60);
  tft.println("TTGO T-Display");
  tft.setCursor(10, 90);
  tft.println("It works!");

  // Turn on backlight
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
}

void loop() {
  // Nothing here for now
}