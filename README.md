# 🌱 IoT Smart Greenhouse

<p>
  <img alt="Arduino" src="https://img.shields.io/badge/Arduino%20Uno-00878F?style=for-the-badge&logo=arduino&logoColor=white">
  <img alt="ESP32" src="https://img.shields.io/badge/ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white">
  <img alt="C++" src="https://img.shields.io/badge/C++-00599C?style=for-the-badge&logo=cplusplus&logoColor=white">
  <img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-3FB950?style=for-the-badge">
</p>

A greenhouse that looks after its plants. It waters dry soil, starts a fan when it gets too hot, and lets you watch and control it from your phone.

### 🔗 [Try the live demo](https://abdullahaljubayer-101.github.io/iot-smart-greenhouse/)

The demo greenhouse is simulated in your browser, so you can play with it without any hardware. The dashboard is the real one.

![A simulated greenhouse above the dashboard, on a hot day with dry soil](screenshots/dashboard.png)

## ✨ What it does

- 🌡️ Shows temperature, humidity, soil moisture, rain, water level and gas
- 🌀 Starts the fan above 30 °C or when there is too much gas
- 💧 Starts the pump when the soil is below 40 %
- ⛱️ Covers the plants with a shade when you ask it to
- 🎛️ On and Off stay as you set them until you press **Auto**
- 🖥️ Shows the same numbers on a small screen inside the greenhouse

## 🧠 How it works

Two small computers share the work. The **Arduino Uno** reads the sensors and runs the motors. The **ESP32** connects to Wi-Fi and shows the web page. If the Wi-Fi stops, the Uno keeps looking after the plants.

![Which part goes to which pin](wiring.svg)

## 🚀 Build your own

**Only the demo:** install [Node.js](https://nodejs.org), then run this and open `demo/site/index.html`.

```bash
node demo/build.mjs
```

**With the hardware:**

1. Connect the parts as in the picture above.
2. In the [Arduino IDE](https://www.arduino.cc/en/software), add ESP32 board support and install these libraries: `DHT sensor library`, `Servo`, `Adafruit GFX Library`, `Adafruit SSD1306`, `ESP Async WebServer`, `Async TCP`.
3. Upload `field-controller` to the Uno.
4. In `web-controller`, copy `wifi_settings.example.h` to `wifi_settings.h` and write your Wi-Fi name and password in it.
5. Upload `web-controller` to the ESP32. The Serial Monitor (115200) shows the address to open on your phone.

> [!TIP]
> Every gas and soil sensor is a little different. You can change the limits at the top of `field-controller.ino`.

> [!NOTE]
> Anyone on the same Wi-Fi can open the dashboard, so keep it on your home network.

## 📂 What's inside

```text
iot-smart-greenhouse/
├── field-controller/   # Arduino Uno: sensors, fan, pump and shade
├── web-controller/     # ESP32: Wi-Fi, dashboard and small screen
├── demo/               # the simulated greenhouse
└── wiring.svg
```

## 👥 Team

- **Abdullah Al Jubayer** (team leader)
- **Tansim Zannat Ridita**
- **Manzil Mahim**
- **Fahad Bin Romel**

## 📄 License

[MIT](LICENSE). You are free to use, change and share this code.

---

Made by **Abdullah Al Jubayer** and team · [GitHub](https://github.com/abdullahaljubayer-101) · [Portfolio](https://abdullahaljubayer.com)
