#include <Arduino.h>

#ifndef DEFINITIONS_H
#define DEFINITIONS_H

//----------BOARD----------
constexpr unsigned long SERIAL_BAUD_RATE = 115200;

//----------BRELAY BOARD----------
constexpr uint8_t RELAY_OUT_PIN = 23;

//----------ROTARY ENCODER----------
constexpr uint8_t ENC_CLK_PIN = 19;
constexpr uint8_t ENC_DT_PIN = 18;
constexpr uint8_t ENC_SW_PIN = 5;
constexpr unsigned long ENC_DEBOUNCE_MS = 50;
constexpr uint8_t ENC_STEPS = 2;

// Lookup table for rotary encoder state transitions
// Index = (prevState << 2) | newState, state = (CLK << 1) | DT
// +1 = one quarter-step clockwise, -1 = counter-clockwise, 0 = invalid/bounce
static const int8_t ENC_TABLE[16] =
{
     0, -1, +1,  0,
    +1,  0,  0, -1,
    -1,  0,  0, +1,
     0, +1, -1,  0
};

//----------LCD DISPLAY----------
constexpr uint8_t LCD_I2C_ADDR = 0x27;
constexpr uint8_t LCD_I2C_SDA = 21;
constexpr uint8_t LCD_I2C_SCL = 22;
constexpr uint8_t LCD_ROWS = 4;
constexpr uint8_t LCD_COLUMNS = 20;

//----------Temperature Sensor Amplifier MAX31865----------
//SPI pinout
constexpr uint8_t TEMP_MOSI = 13;
constexpr uint8_t TEMP_MISO = 12;
constexpr uint8_t TEMP_SCK = 14;
constexpr uint8_t TEMP_CS = 15;

//Constants for correct temp measurement using the PT1000 thermalcouple
constexpr float_t TEMP_RREF = 4300.0;
constexpr float_t TEMP_RNOMINAL = 1000.0;

//UPDATE AND SENSOR READ TIMES in ms
constexpr int TIME_SENSOR_READ = 500;
constexpr int TIME_SCR_UPDATE = 500;

//MIN AND MAX LIMITS FOR THE TEMP SENSOR in degree C
constexpr int TEMP_LIMIT_MAX = 180;
constexpr int TEMP_LIMIT_MIN = 50;
constexpr int TEMP_LIMIT_DEFAULT = 130;
constexpr int TEMP_LIMIT_TOLERANCE = 10;

constexpr size_t EEPROM_ADDRESS_START = 0;
constexpr size_t EEPROM_ADDRESS_SIZE = 4; // Reserving 4 bytes as that is the size of int for ESP32

//WIFI and WEB SERVER
constexpr const char* WIFI_SSID = "YourSSID";
constexpr const char* WIFI_PASSWORD = "YourPassword";
constexpr uint16_t WEB_SERVER_PORT = 80;

#endif // DEFINITIONS_H