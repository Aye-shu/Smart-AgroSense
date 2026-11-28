# Smart AgroSense 🌱💧

**An IoT-based smart irrigation monitoring and control system using ESP32, soil moisture sensor, relay-controlled pump, and Blynk mobile dashboard.**

---

## 📖 Overview

**Smart AgroSense** is an embedded IoT system designed to automate and monitor irrigation for small-scale gardens, greenhouses, and precision agriculture. It continuously reads soil moisture, controls a water pump automatically when the soil becomes dry, and allows remote monitoring and manual control via the **Blynk** mobile app. A 16×2 LCD provides local real-time status.

The system addresses common agricultural challenges: water scarcity, inefficient irrigation, and lack of real-time environmental data.

---

## ✨ Features

- **Real-time soil moisture monitoring** – measures soil water content as a percentage.
- **Automated irrigation** – turns the pump ON when moisture drops below a threshold (30%) and OFF when it is sufficiently wet (≥60%).
- **Manual override via Blynk** – start/stop the pump remotely from your phone.
- **Local LCD display** – shows moisture percentage and motor status.
- **Low-cost & scalable** – suitable for small gardens, greenhouses, or precision farming.
- **Future-ready** – designed for solar power integration for off-grid operation.

---

## 🛠 Hardware Requirements

| Component | Quantity | Notes |
|-----------|----------|-------|
| ESP32 Development Board | 1 | Main controller with Wi-Fi |
| Soil Moisture / Humidity Sensor | 1 | Analog output |
| Relay Module (5V, 1-channel) | 1 | Active-LOW recommended |
| Water Pump (AC/DC) | 1 | Powered via relay |
| 16×2 LCD with I2C Module | 1 | I2C address typically `0x27` |
| 3.7V Li-ion Battery | 1 | Portable power for pump (optional) |
| External 5V DC Power Supply | 1 | For ESP32 and sensors |
| Jumper Wires, Breadboard | – | For prototyping |

---

## 🔌 Circuit Diagram

![Smart Irrigation and Environmental Monitoring System](circuit_diagram.png)

**Wiring summary:**

- **Soil moisture sensor** → ESP32 **GPIO 33** (analog)
- **Relay module** → ESP32 **GPIO 4** (digital)
- **LCD I2C** → ESP32 **SDA (21)** and **SCL (22)**
- **Relay COM/NO** → Pump power line
- **ESP32** powered via USB or external 5V
- **Pump** powered by external supply through relay

> ⚠️ **Safety Note:** When using AC mains for the pump, ensure proper isolation and consult a qualified electrician. For prototyping, use a low-voltage DC pump.

---

## 💻 Software & Libraries

### Arduino IDE

Install the following libraries via **Library Manager**:

- **Blynk** (by Volodymyr Shymanskyy) – for IoT dashboard
- **LiquidCrystal_I2C** (by Frank de Brabander) – for LCD control
- **Wire** (built-in) – for I2C communication
- **WiFiClient** (built-in with ESP32 board package)

### ESP32 Board Package

Add this URL in **Preferences → Additional Board Manager URLs**:

```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```

Then install **esp32** from Boards Manager.

---

## 📱 Blynk Setup

1. Create a **Blynk Template** named `Smart Watering System`.
2. Add two **Datastreams**:
   - **V0** – `Integer` (0–100) – Soil moisture percentage
   - **V1** – `Integer` (0–1) – Motor control (button/switch)
3. Copy your **Template ID**, **Template Name**, and **Auth Token**.
4. Paste them into the code (see below).
5. Add a **Gauge** widget for V0 and a **Button** widget for V1 on your Blynk dashboard.

> 🔐 **Security:** Never commit real credentials to GitHub. **Regenerate your Blynk Auth Token** and change your Wi-Fi password before publishing.

---

## 📄 Code

The main sketch is located at `Smart_AgroSense.ino`. Key sections:

```cpp
#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Smart Watering System"
#define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"

#define sensor 33   // Soil moisture analog pin
#define relay  4    // Relay digital pin

LiquidCrystal_I2C lcd(0x27, 16, 2);
char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";
```

**Irrigation logic:**

| Soil Moisture | Action |
|---------------|--------|
| ≥ 60% | Motor OFF (soil wet) |
| < 30% | Motor ON automatically (unless manually stopped) |
| 30–59% | Maintain current state; reset manual stop if ≥ 40% |
| Manual V1 = 1 | Motor ON |
| Manual V1 = 0 | Motor OFF (manual stop) |

> **Note:** The original PDF code contains duplicated/truncated sections. The repository version has been **cleaned and corrected** to compile without errors.

---

## 🚀 Installation & Upload

1. Clone this repository:

   ```bash
   git clone https://github.com/yourusername/Smart-AgroSense.git
   ```

2. Open `Smart_AgroSense.ino` in Arduino IDE.
3. Replace:
   - `YOUR_TEMPLATE_ID`
   - `YOUR_AUTH_TOKEN`
   - `YOUR_WIFI_SSID`
   - `YOUR_WIFI_PASSWORD`
4. Select **Board:** ESP32 Dev Module, **Port:** your COM port.
5. Upload the sketch.
6. Open Serial Monitor at **115200 baud** to verify sensor readings and motor state.

---

## 🧪 Calibration

The code uses:

```cpp
int moisture = map(rawValue, 4095, 0, 0, 100);
```

- **4095** = dry air reading (sensor in dry soil)
- **0** = fully submerged in water

**To calibrate:**

1. Read `rawValue` in dry soil → adjust the first value.
2. Read `rawValue` in water → adjust the second value.
3. Update the `map()` function accordingly.

---

## 🖥 Usage

- **Local:** LCD shows `Moisture: XX%` and `Motor: ON/OFF`.
- **Remote:** Open Blynk app → view live moisture on gauge → toggle motor button.
- **Automatic mode:** Works without internet; Blynk is only for remote monitoring/override.

---

## 🐞 Troubleshooting

| Problem | Possible Cause | Solution |
|---------|----------------|----------|
| LCD shows nothing | I2C address wrong | Run I2C scanner; change `0x27` to detected address |
| Pump never turns ON | Relay logic inverted | Swap `HIGH`/`LOW` in code or change relay module |
| Blynk not connecting | Wrong token/Wi-Fi | Verify credentials; check 2.4 GHz Wi-Fi (ESP32 doesn't support 5 GHz) |
| Moisture always 0% or 100% | Sensor calibration | Recalibrate `map()` values |
| Motor turns ON/OFF randomly | Power supply noise | Add decoupling capacitor; use separate power for pump |

---

## 🔮 Future Enhancements

- ☀️ **Solar power integration** for sustainable off-grid operation
- 🌡 **Additional sensors** – temperature, humidity, light intensity
- 📊 **Data logging** to cloud (ThingSpeak / Firebase) for analytics
- 📱 **Custom mobile app** with historical graphs
- 🔔 **Alerts & notifications** when moisture is critically low
- 🧠 **AI-based irrigation scheduling** using weather forecasts

---

## 📜 License

This project is licensed under the **MIT License** – see the [LICENSE](LICENSE) file for details.

---

## 🙏 Acknowledgments

- **Blynk** for the IoT platform
- **ESP32** community for excellent documentation
- Original project report: *Smart AgroSense: An Embedded Smart Irrigation Monitoring System*

---

## 📬 Contact

For questions or suggestions, please open an issue or contact:

**Your Name** – [ayeshaishika@gmail.com](mailto:ayeshaishika@gmail.com)

---

⭐ **If this project helped you, please give it a star!**
