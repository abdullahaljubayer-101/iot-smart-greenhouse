// Arduino Uno: reads the sensors and runs the fan, the pump and the shade.

#include <DHT.h>
#include <Servo.h>
#include <Wire.h>

#include "message.h"

const uint8_t DHT_PIN = 2;
const uint8_t FAN_PIN_1 = 4;
const uint8_t FAN_PIN_2 = 5;
const uint8_t PUMP_PIN_1 = 6;
const uint8_t PUMP_PIN_2 = 7;
const uint8_t SHADE_PIN = 9;
const uint8_t PUMP_LED_PIN = 13;
const uint8_t SOIL_PIN = A0;
const uint8_t RAIN_PIN = A1;
const uint8_t WATER_PIN = A2;
const uint8_t GAS_PIN = A3;

// Change these to suit your plants and your gas sensor.
const float HOT = 30.0;
const int GAS_LIMIT = 400;
const int DRY_SOIL = 40;

const unsigned long READ_EVERY_MS = 2000;

enum Mode : uint8_t { OFF, ON, AUTO };

DHT dht(DHT_PIN, DHT11);
Servo shade;

// The ESP32 can call at any moment, so commands only change these three values
// and loop() does the real work.
volatile Mode fanMode = AUTO;
volatile Mode pumpMode = AUTO;
volatile bool shadeOut = false;

GreenhouseData data;      // what loop() is working on
GreenhouseData finished;  // the last complete copy, ready to send
unsigned long lastRead = 0;

void setup() {
  Serial.begin(9600);

  pinMode(FAN_PIN_1, OUTPUT);
  pinMode(FAN_PIN_2, OUTPUT);
  pinMode(PUMP_PIN_1, OUTPUT);
  pinMode(PUMP_PIN_2, OUTPUT);
  pinMode(PUMP_LED_PIN, OUTPUT);

  dht.begin();
  shade.attach(SHADE_PIN);

  readSensors();
  controlGreenhouse();

  Wire.begin(FIELD_CONTROLLER_ADDRESS);
  Wire.onRequest(sendData);
  Wire.onReceive(receiveCommands);
  Serial.println("Field controller ready");
}

void loop() {
  if (millis() - lastRead >= READ_EVERY_MS) {
    readSensors();
  }
  controlGreenhouse();
  delay(20);
}

void readSensors() {
  lastRead = millis();

  data.temperature = dht.readTemperature();
  data.humidity = dht.readHumidity();
  data.climateOk = !isnan(data.temperature) && !isnan(data.humidity);
  if (!data.climateOk) {
    data.temperature = 0;
    data.humidity = 0;
    Serial.println("Can't read the DHT11");
  }

  // The soil and rain sensors give a high value when dry, so they are turned around.
  data.soil = map(analogRead(SOIL_PIN), 1023, 0, 0, 100);
  data.rain = map(analogRead(RAIN_PIN), 1023, 0, 0, 100);
  data.water = map(analogRead(WATER_PIN), 0, 1023, 0, 100);
  data.gas = analogRead(GAS_PIN);
}

void controlGreenhouse() {
  const Mode fan = fanMode;
  const Mode pump = pumpMode;
  const bool coverPlants = shadeOut;

  const bool tooHot = data.climateOk && data.temperature > HOT;
  const bool tooMuchGas = data.gas > GAS_LIMIT;

  // On and Off stay until the person picks Auto again.
  data.fanAuto = fan == AUTO;
  data.fanOn = data.fanAuto ? (tooHot || tooMuchGas) : fan == ON;
  data.pumpAuto = pump == AUTO;
  data.pumpOn = data.pumpAuto ? data.soil < DRY_SOIL : pump == ON;
  data.shadeOut = coverPlants;

  digitalWrite(FAN_PIN_1, data.fanOn ? HIGH : LOW);
  digitalWrite(FAN_PIN_2, LOW);
  digitalWrite(PUMP_PIN_1, data.pumpOn ? HIGH : LOW);
  digitalWrite(PUMP_PIN_2, LOW);
  digitalWrite(PUMP_LED_PIN, data.pumpOn ? HIGH : LOW);
  shade.write(data.shadeOut ? 90 : 0);

  // Swap the copy in one go, so the ESP32 never gets half of it.
  noInterrupts();
  finished = data;
  interrupts();
}

void sendData() {
  Wire.write((const uint8_t *)&finished, sizeof(finished));
}

void receiveCommands(int) {
  while (Wire.available()) {
    switch (Wire.read()) {
      case FAN_ON: fanMode = ON; break;
      case FAN_OFF: fanMode = OFF; break;
      case FAN_AUTO: fanMode = AUTO; break;
      case PUMP_ON: pumpMode = ON; break;
      case PUMP_OFF: pumpMode = OFF; break;
      case PUMP_AUTO: pumpMode = AUTO; break;
      case SHADE_OUT: shadeOut = true; break;
      case SHADE_IN: shadeOut = false; break;
    }
  }
}
