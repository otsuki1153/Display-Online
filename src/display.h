#pragma once

#include<Arduino.h>
#include<Adafruit_SSD1306.h>


void displayInit();
void displayDrawFrame(const uint8_t* buffer);
void displayDrawLogo();