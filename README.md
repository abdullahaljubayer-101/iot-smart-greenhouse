# 🌱 Smart Greenhouse Control

![Arduino](https://img.shields.io/badge/Arduino%20Uno-00878F?style=flat-square&logo=arduino&logoColor=white)
![ESP32](https://img.shields.io/badge/ESP32-E7352C?style=flat-square&logo=espressif&logoColor=white)
![C++](https://img.shields.io/badge/C++-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![I2C](https://img.shields.io/badge/Protocol-I2C-blueviolet?style=flat-square)

An IoT greenhouse system that **monitors the environment and reacts on its own**. It turns on a fan when it gets too hot, waters the plants when the soil is dry, and lets you watch and control everything from your phone over Wi-Fi. 🌿📱

The system uses **two boards that talk over I2C**: an Arduino Uno handles the sensors and motors, and an ESP32 handles Wi-Fi, the web dashboard and an OLED screen.

---

## ✨ Features

- 🌡️ **Live sensor readings**: temperature, humidity, soil moisture, rain, water level and gas
- 🤖 **Automatic control**
  - 🌀 Fan turns **on** when temperature goes above **30 °C** or gas goes above the threshold
  - 💧 Pump turns **on** when soil moisture drops below **40%**
- 📱 **Web dashboard** hosted on the ESP32 that refreshes on its own
- 🎛️ **Manual control** from the dashboard: fan on/off, pump on/off, shade deploy/retract
- 🖥️ **OLED display** on the ESP32 showing the current readings and fan/pump status

## 🧠 How it works

```text
 ┌──────────────────────┐        I2C         ┌──────────────────────────┐
 │     Arduino Uno       │ ◄────────────────► │          ESP32            │
 │  (slave, address 8)   │   sensor struct →  │  (master)                 │
 │                       │   ← commands       │                           │
 │ DHT11, soil, rain,    │                    │ Wi-Fi + async web server  │
 │ water level, gas      │                    │ SSD1306 OLED display      │
 │ L298N → fan + pump    │                    │ Dashboard: /, /data,      │
 │ Servo → shade         │                    │            /control       │
 └──────────────────────┘                    └──────────────────────────┘
```

- The **Uno** reads every sensor every 2 seconds, runs the automatic fan/pump logic and sends everything to the ESP32 as one struct.
- The **ESP32** shows the data on the OLED and serves a web page. The page fetches `/data` (JSON) and sends commands to `/control?cmd=...`.

### 🎮 Commands

| Command | Action |
| :-----: | ------ |
| `F` / `f` | Fan on / off |
| `P` / `p` | Pump on / off |
| `S` / `s` | Shade deployed / retracted |

## 🔌 Hardware

`Arduino Uno` · `ESP32` · `DHT11` · `Soil moisture sensor` · `Rain sensor` · `Water level sensor` · `Gas sensor` · `L298N motor driver` · `DC fan + water pump` · `Servo` · `SSD1306 OLED (128×64)`

## 🚀 Setup

1. Upload `uno.ino` to the **Arduino Uno**.
2. In `esp32.ino`, set your Wi-Fi `ssid` and `password`, then upload it to the **ESP32**.
3. Connect the two boards over I2C (SDA ↔ SDA, SCL ↔ SCL, common GND).
4. Open the Serial Monitor on the ESP32 to get its IP address, then open that IP in your browser. 🌐

**Libraries needed:** `DHT`, `Servo`, `ESPAsyncWebServer`, `AsyncTCP`, `Adafruit GFX`, `Adafruit SSD1306`

> 🔧 The gas threshold (`GAS_THRESHOLD = 400`) should be calibrated for your sensor.

---

Made by **Abdullah Al Jubayer** · [GitHub](https://github.com/abdullahaljubayer-101) · [Portfolio](https://abdullahaljubayer.com)
