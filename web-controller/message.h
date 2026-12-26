// The message the two boards send each other. This file must be the same in
// field-controller/ and web-controller/.
#pragma once

#include <stdint.h>

const uint8_t FIELD_CONTROLLER_ADDRESS = 8;

// An int is 2 bytes on the Uno but 4 on the ESP32, so every size is spelled out
// and "packed" stops the ESP32 from leaving gaps between the values.
struct __attribute__((packed)) GreenhouseData {
  float temperature;  // °C
  float humidity;     // %
  uint8_t soil;       // %, higher is wetter
  uint8_t rain;       // %
  uint8_t water;      // % left in the tank
  uint16_t gas;       // 0 to 1023
  bool climateOk;     // false when the DHT11 can't be read
  bool fanOn;
  bool fanAuto;
  bool pumpOn;
  bool pumpAuto;
  bool shadeOut;      // true when it covers the plants
};

static_assert(sizeof(GreenhouseData) == 19, "Both boards must agree on the size");

// Commands from the ESP32 to the Uno, one letter each.
const char FAN_ON = 'F';
const char FAN_OFF = 'f';
const char FAN_AUTO = 'A';
const char PUMP_ON = 'P';
const char PUMP_OFF = 'p';
const char PUMP_AUTO = 'Q';
const char SHADE_OUT = 'S';
const char SHADE_IN = 's';
