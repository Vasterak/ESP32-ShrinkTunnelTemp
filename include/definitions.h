#include <Arduino.h>

#ifndef DEFINITIONS_H
#define DEFINITIONS_H

//BOARD
constexpr unsigned long SERIAL_BAUD_RATE = 115200;

//ROTARY ENCODER
constexpr uint8_t ENC_CLK_PIN = 18;
constexpr uint8_t ENC_DT_PIN = 19;
constexpr uint8_t ENC_SW_PIN = 21;
constexpr unsigned long BUTTON_DEBOUNCE_MS = 50;
constexpr uint8_t ENC_STEPS = 2;

//WIFI
constexpr const char* WIFI_SSID = "YourSSID";
constexpr const char* WIFI_PASSWORD = "YourPassword";

//WEB SERVER
constexpr uint16_t WEB_SERVER_PORT = 80;

#endif // DEFINITIONS_H