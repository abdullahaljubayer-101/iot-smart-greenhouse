// ESP32: shows the greenhouse on a web page and on a small screen.

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESPAsyncWebServer.h>
#include <WiFi.h>
#include <Wire.h>

#include "dashboard.h"
#include "message.h"
#include "wifi_settings.h"

const uint8_t SCREEN_ADDRESS = 0x3C;
const unsigned long READ_EVERY_MS = 2000;
const unsigned long OFFLINE_AFTER_MS = 7000;

Adafruit_SSD1306 screen(128, 64, &Wire, -1);
AsyncWebServer server(80);

// Web requests arrive on another task. They only touch the newest copy of the
// data and this queue, so loop() is the only one that talks to the Uno.
QueueHandle_t commands;
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
GreenhouseData newest = {};
unsigned long newestAt = 0;
bool everRead = false;

bool screenFound = false;
unsigned long lastRead = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin();  // SDA is pin 21, SCL is pin 22
  commands = xQueueCreate(16, sizeof(char));

  // The greenhouse works fine without the screen.
  screenFound = screen.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS);
  if (!screenFound) Serial.println("No screen found");
  showMessage("Connecting to Wi-Fi");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.print("\nOpen this address in your browser: http://");
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", DASHBOARD);
  });
  server.on("/data", HTTP_GET, sendData);
  server.on("/control", HTTP_POST, receiveCommand);
  server.begin();
}

void loop() {
  char command;
  while (xQueueReceive(commands, &command, 0)) {
    Wire.beginTransmission(FIELD_CONTROLLER_ADDRESS);
    Wire.write(command);
    if (Wire.endTransmission() != 0) Serial.println("The Uno did not get the command");
    // Read back soon, so the page shows the change quickly.
    lastRead = millis() - READ_EVERY_MS + 100;
  }

  if (millis() - lastRead >= READ_EVERY_MS) {
    lastRead = millis();
    readGreenhouse();
  }
  delay(20);
}

void readGreenhouse() {
  GreenhouseData data;
  const size_t received = Wire.requestFrom(FIELD_CONTROLLER_ADDRESS, (uint8_t)sizeof(data));
  if (received != sizeof(data)) {
    while (Wire.available()) Wire.read();
    Serial.println("Can't read from the Uno");
    if (!isOnline()) showMessage("No answer from\nthe Arduino Uno");
    return;
  }
  Wire.readBytes((uint8_t *)&data, sizeof(data));

  portENTER_CRITICAL(&lock);
  newest = data;
  newestAt = millis();
  everRead = true;
  portEXIT_CRITICAL(&lock);

  showReadings(data);
}

bool isOnline() {
  return everRead && millis() - newestAt < OFFLINE_AFTER_MS;
}

void sendData(AsyncWebServerRequest *request) {
  portENTER_CRITICAL(&lock);
  const GreenhouseData data = newest;
  const bool online = isOnline();
  portEXIT_CRITICAL(&lock);

  // null tells the page that the DHT11 can't be read.
  char temperature[12] = "null";
  char humidity[12] = "null";
  if (data.climateOk) {
    snprintf(temperature, sizeof(temperature), "%.1f", data.temperature);
    snprintf(humidity, sizeof(humidity), "%.1f", data.humidity);
  }

  char json[256];
  snprintf(json, sizeof(json),
           "{\"online\":%s,\"temperature\":%s,\"humidity\":%s,\"soil\":%u,\"rain\":%u,\"water\":%u,\"gas\":%u,"
           "\"fanOn\":%s,\"fanAuto\":%s,\"pumpOn\":%s,\"pumpAuto\":%s,\"shadeOut\":%s}",
           yesNo(online), temperature, humidity, data.soil, data.rain, data.water, data.gas,
           yesNo(data.fanOn), yesNo(data.fanAuto), yesNo(data.pumpOn), yesNo(data.pumpAuto), yesNo(data.shadeOut));
  request->send(200, "application/json", json);
}

const char *yesNo(bool value) {
  return value ? "true" : "false";
}

void receiveCommand(AsyncWebServerRequest *request) {
  const String text = request->hasParam("command") ? request->getParam("command")->value() : "";
  if (text.length() != 1 || !isCommand(text[0])) {
    request->send(400, "text/plain", "Unknown command");
    return;
  }

  const char command = text[0];
  if (xQueueSend(commands, &command, 0) != pdTRUE) {
    request->send(503, "text/plain", "Too many commands, try again");
    return;
  }
  request->send(202, "text/plain", "OK");
}

bool isCommand(char letter) {
  switch (letter) {
    case FAN_ON:
    case FAN_OFF:
    case FAN_AUTO:
    case PUMP_ON:
    case PUMP_OFF:
    case PUMP_AUTO:
    case SHADE_OUT:
    case SHADE_IN:
      return true;
    default:
      return false;
  }
}

void startScreen() {
  screen.clearDisplay();
  screen.setTextSize(1);
  screen.setTextColor(SSD1306_WHITE);
  screen.setCursor(0, 0);
}

void showMessage(const char *text) {
  if (!screenFound) return;
  startScreen();
  screen.println(text);
  screen.display();
}

void showReadings(const GreenhouseData &data) {
  if (!screenFound) return;
  startScreen();
  screen.println(WiFi.localIP());
  if (data.climateOk) {
    screen.printf("Temp:  %.1f C\nHumid: %.1f %%\n", data.temperature, data.humidity);
  } else {
    screen.print("Temp:  --\nHumid: --\n");
  }
  screen.printf("Soil:  %u %%\nWater: %u %%\nGas:   %u\n", data.soil, data.water, data.gas);
  screen.printf("Fan %s  Pump %s\n", data.fanOn ? "ON" : "off", data.pumpOn ? "ON" : "off");
  screen.printf("Shade %s\n", data.shadeOut ? "out" : "in");
  screen.display();
}
