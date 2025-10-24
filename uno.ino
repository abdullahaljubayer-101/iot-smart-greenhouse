#include <Wire.h>     // For I2C
#include <DHT.h>      // For DHT11
#include <Servo.h>    // For Servo

// --- Pin Definitions ---
#define DHT_PIN 2
#define SOIL_PIN A0
#define RAIN_PIN A1
#define WATER_LEVEL_PIN A2
#define GAS_PIN A3         // <-- NEW
#define SERVO_PIN 9
#define LED_PIN 13

// L298N Motor Pins
#define FAN_IN1 4
#define FAN_IN2 5
#define PUMP_IN3 6
#define PUMP_IN4 7

// --- Sensor Objects ---
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);
Servo shadeServo;

// --- Data Structure ---
// This struct will hold all our data to send to the ESP32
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

// --- Alert Threshold ---
const int GAS_THRESHOLD = 400; // Calibrate this value!

// --- I2C Address ---
#define SLAVE_ADDRESS 8

void setup() {
  Serial.begin(9600);
  
  // Initialize I2C as slave
  Wire.begin(SLAVE_ADDRESS); 
  
  // Set up I2C event handlers
  Wire.onRequest(requestData); // Function to run when master requests data
  Wire.onReceive(receiveCommand); // Function to run when master sends a command

  // Initialize sensors
  dht.begin();
  shadeServo.attach(SERVO_PIN);
  shadeServo.write(0); // Start with shade retracted
  data.shadePosition = 0;

  // Initialize actuator pins
  pinMode(FAN_IN1, OUTPUT);
  pinMode(FAN_IN2, OUTPUT);
  pinMode(PUMP_IN3, OUTPUT);
  pinMode(PUMP_IN4, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  
  stopAllActuators();
  Serial.println("Arduino Field Controller Initialized (with Gas Sensor).");
}

void loop() {
  // This loop continuously updates the sensor data
  readAllSensors();
  
  // --- Automatic Logic ---
  
  // Fan Logic: Turn on if temp OR gas is high
  if (data.temperature > 30.0 || data.gasLevel > GAS_THRESHOLD) { // <-- UPDATED
    controlFan(true);
  } else {
    controlFan(false);
  }
  
  // Pump Logic
  if (data.soilMoisture < 40) { // Assuming lower is dryer
    controlPump(true);
  } else {
    controlPump(false);
  }

  delay(2000); // Read sensors every 2 seconds
}

// --- Sensor Reading Function ---
void readAllSensors() {
  data.temperature = dht.readTemperature();
  data.humidity = dht.readHumidity();
  
  // Map analog values to a 0-100% scale for easier use
  data.soilMoisture = map(analogRead(SOIL_PIN), 1023, 0, 0, 100); // Calibrate these!
  data.rainLevel = map(analogRead(RAIN_PIN), 1023, 0, 0, 100);
  data.waterLevel = map(analogRead(WATER_LEVEL_PIN), 0, 1023, 0, 100);
  data.gasLevel = analogRead(GAS_PIN); // <-- NEW

  // Handle DHT read errors
  if (isnan(data.temperature) || isnan(data.humidity)) {
    Serial.println("Failed to read from DHT");
    data.temperature = -1; // Use -1 to indicate an error
    data.humidity = -1;
  }
}

// --- Actuator Control Functions ---
void stopAllActuators() {
  controlFan(false);
  controlPump(false);
}

void controlFan(bool turnOn) {
  if (turnOn) {
    digitalWrite(FAN_IN1, HIGH);
    digitalWrite(FAN_IN2, LOW);
    data.fanOn = true;
  } else {
    digitalWrite(FAN_IN1, LOW);
    digitalWrite(FAN_IN2, LOW);
    data.fanOn = false;
  }
}

void controlPump(bool turnOn) {
  if (turnOn) {
    digitalWrite(PUMP_IN3, HIGH);
    digitalWrite(PUMP_IN4, LOW);
    data.pumpOn = true;
    digitalWrite(LED_PIN, HIGH); // Status LED
  } else {
    digitalWrite(PUMP_IN3, LOW);
    digitalWrite(PUMP_IN4, LOW);
    data.pumpOn = false;
    digitalWrite(LED_PIN, LOW);
  }
}

void controlShade(int angle) {
  shadeServo.write(angle);
  data.shadePosition = angle;
}

// --- I2C Event Handlers ---

// This function is called when the ESP32 (Master) requests data
void requestData() {
  // Send the entire data structure
  Wire.write((byte*)&data, sizeof(data)); 
}

// This function is called when the ESP32 (Master) sends a command
void receiveCommand() {
  while (Wire.available()) {
    char command = Wire.read(); // Read the command character
    
    // Check the command and act
    if (command == 'F') controlFan(true);      // 'F' = Fan On
    if (command == 'f') controlFan(false);     // 'f' = Fan Off
    if (command == 'P') controlPump(true);     // 'P' = Pump On
    if (command == 'p') controlPump(false);    // 'p' = Pump Off
    if (command == 'S') controlShade(90);    // 'S' = Shade Deployed
    if (command == 's') controlShade(0);     // 's' = Shade Retracted
  }
}