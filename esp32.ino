#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- Wi-Fi Credentials ---
const char* ssid = "Hotspot";
const char* password = "0987654321";

// --- I2C Definitions ---
#define ARDUINO_ADDRESS 8 // Must match the Arduino's slave address

// --- OLED Display Setup ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- Web Server Setup ---
AsyncWebServer server(80);

// --- Data Structure (MUST match the one on the Arduino) ---
struct SensorData {
  float temperature;
  float humidity;
  int soilMoisture;
  int rainLevel;
  int waterLevel;
  int gasLevel;       // <-- NEW
  bool fanOn;
  bool pumpOn;
  int shadePosition;
};
SensorData data;

// --- HTML for the Web Page ---
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html><head>
  <title>Smart Greenhouse Control</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body { font-family: Arial, sans-serif; margin: 0 auto; max-width: 600px; padding: 20px; }
    .card { background: #f4f4f4; border-radius: 8px; padding: 20px; margin-bottom: 20px; }
    .card-title { font-size: 1.5em; font-weight: bold; margin-bottom: 10px; }
    .sensor-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 15px; }
    .sensor { font-size: 1.1em; }
    .sensor-label { font-weight: bold; }
    .controls { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
    .btn { background: #007bff; color: white; border: none; padding: 15px; font-size: 1em; border-radius: 5px; cursor: pointer; }
    .btn-off { background: #6c757d; }
  </style>
</head><body>
  <div class="card">
    <div class="card-title">Greenhouse Status</div>
    <div class="sensor-grid">
      <div class="sensor"><span class="sensor-label">Temp:</span> <span id="temp">--</span> &deg;C</div>
      <div class="sensor"><span class="sensor-label">Humidity:</span> <span id="hum">--</span> %</div>
      <div class="sensor"><span class="sensor-label">Soil:</span> <span id="soil">--</span> %</div>
      <div class="sensor"><span class="sensor-label">Rain:</span> <span id="rain">--</span> %</div>
      <div class="sensor"><span class="sensor-label">Water Tank:</span> <span id="water">--</span> %</div>
      <div class="sensor"><span class="sensor-label">Gas Level:</span> <span id="gas">--</span></div> </div>
  </div>

  <div class="card">
    <div class="card-title">Manual Controls</div>
    <div class="controls">
      <button class="btn" onclick="sendCmd('F')">Fan ON</button>
      <button class="btn btn-off" onclick="sendCmd('f')">Fan OFF</button>
      <button class="btn" onclick="sendCmd('P')">Pump ON</button>
      <button class="btn btn-off" onclick="sendCmd('p')">Pump OFF</button>
      <button class="btn" onclick="sendCmd('S')">Shade DEPLOY</button>
      <button class="btn btn-off" onclick="sendCmd('s')">Shade RETRACT</button>
    </div>
  </div>

<script>
  function sendCmd(cmd) { fetch('/control?cmd=' + cmd); }
  setInterval(function() {
    fetch('/data')
      .then(response => response.json())
      .then(d => {
        document.getElementById('temp').innerText = d.temp.toFixed(1);
        document.getElementById('hum').innerText = d.hum.toFixed(1);
        document.getElementById('soil').innerText = d.soil;
        document.getElementById('rain').innerText = d.rain;
        document.getElementById('water').innerText = d.water;
        document.getElementById('gas').innerText = d.gas; // <-- NEW
      });
  }, 2000);
</script>
</body></html>
)rawliteral";


void setup() {
  Serial.begin(115200);
  Wire.begin(); // Join I2C bus as master (default SDA=21, SCL=22)

  // Initialize OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0,0);
  display.println("Connecting to WiFi...");
  display.display();

  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected.");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // --- Web Server Handlers ---
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });

  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    // Send sensor data as JSON
    String json = "{";
    json += "\"temp\":" + String(data.temperature) + ",";
    json += "\"hum\":" + String(data.humidity) + ",";
    json += "\"soil\":" + String(data.soilMoisture) + ",";
    json += "\"rain\":" + String(data.rainLevel) + ",";
    json += "\"water\":" + String(data.waterLevel) + ",";
    json += "\"gas\":" + String(data.gasLevel); // <-- NEW
    json += "}";
    request->send(200, "application/json", json);
  });

  server.on("/control", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("cmd")) {
      String cmdStr = request->getParam("cmd")->value();
      char cmd = cmdStr[0];
      
      // Send the command to the Arduino
      Wire.beginTransmission(ARDUINO_ADDRESS);
      Wire.write(cmd);
      Wire.endTransmission();
      
      request->send(200, "text/plain", "OK");
    } else {
      request->send(400, "text/plain", "Bad Request");
    }
  });

  server.begin();
}

void loop() {
  // 1. Request data from Arduino
  Wire.requestFrom(ARDUINO_ADDRESS, sizeof(data));
  
  // 2. Read the data into the struct
  if (Wire.available() == sizeof(data)) {
    Wire.readBytes((byte*)&data, sizeof(data));
    
    // 3. Update OLED Display
    updateOLED();
  } else {
    Serial.println("Failed to read from Arduino!");
  }
  
  delay(2000); // Poll data every 2 seconds
}

void updateOLED() {
  display.clearDisplay();
  display.setCursor(0,0);
  
  display.setTextSize(1);
  display.print("Temp: ");
  display.print(data.temperature, 1);
  display.println("C");

  display.print("Humi: ");
  display.print(data.humidity, 1);
  display.println("%");

  display.print("Soil: ");
  display.print(data.soilMoisture);
  display.println("%");

  display.print("Water: ");
  display.print(data.waterLevel);
  display.println("%");
  
  display.print("Gas:  "); // <-- NEW
  display.println(data.gasLevel); // <-- NEW
  
  display.print("Fan: ");
  display.print(data.fanOn ? "ON" : "OFF");
  display.print(" Pump: ");
  display.println(data.pumpOn ? "ON" : "OFF");
  
  display.display();
}