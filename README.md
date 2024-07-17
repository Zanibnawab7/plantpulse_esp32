# PlantPulse ESP32 Automated System

PlantPulse is an IoT-based smart plant monitoring and automated environment control system built on the ESP32 platform. It continuously monitors environmental factors such as temperature, humidity, soil moisture, and light intensity, sending real-time data to a Firebase Realtime Database and a Google Sheets document. The system also fetches control thresholds directly from Firebase to automatically trigger relays and servos, managing the plant's environment dynamically.

## 🌟 Key Features

- **Real-Time Monitoring:** Tracks Temperature, Humidity, Soil Moisture, and Light levels.
- **Cloud Integration:** 
  - Syncs sensor data to **Firebase Realtime Database**.
  - Logs historical data and timestamps to **Google Sheets** via Google Apps Script.
- **Dynamic Threshold Control:** Fetches environment control parameters (e.g., `tempUp`, `humidDown`, `moistureUp`) from Firebase, allowing remote configuration without flashing the device.
- **Automated Environment Management:** Uses a 6-channel relay system and a servo motor to control water pumps, lights, fans, or heaters based on sensor readings and user-defined thresholds.
- **Local State Saving:** Saves fetched threshold configurations into the ESP32's flash memory using `LittleFS` to maintain operations even if connectivity drops.
- **Live Local Display:** Visualizes current readings and statuses on a 16x2 I2C LCD display.
- **Time Synchronization:** Uses an NTP client to fetch accurate time (configured for Pakistan Standard Time, UTC+5) for precise Google Sheets logging.

## 🛠️ Hardware Requirements

- **Microcontroller:** ESP32 Development Board
- **Sensors:**
  - DHT11 Temperature and Humidity Sensor
  - Soil Moisture Sensor (Analog)
  - LDR (Light Dependent Resistor) Module (Digital Output)
- **Actuators & Displays:**
  - 16x2 LCD Display with I2C Module buffer
  - Servo Motor
  - 6-Channel Relay Module (Active-Low)
- **Miscellaneous:** Jumper Wires, Breadboard, Power Supply for Relays/ESP32.

## 🔌 Pin Configuration

| Component                 | ESP32 Pin |
| ------------------------- | --------- |
| DHT11 Sensor              | GPIO 26   |
| LDR Sensor (Digital Out)  | GPIO 13   |
| Soil Moisture (Analog)    | GPIO 36 (A0) |
| I2C LCD (SDA, SCL)        | Default I2C Pins (GPIO 21, 22) |
| Servo Motor               | GPIO 12   |
| **Relay 1** (Temp Control)| GPIO 17   |
| **Relay 2** (Temp Control)| GPIO 5    |
| **Relay 3** (Humid/Servo) | GPIO 18   |
| **Relay 4** (Light Control)| GPIO 19  |
| **Relay 5** (Moisture/Pump)| GPIO 16  |
| **Relay 6** (Humidity)    | GPIO 4    |
| Status LED (Blue)         | GPIO 2    |

## ⚙️ Software Setup & Dependencies

This project relies on the following Arduino libraries. Ensure they are installed via the Library Manager before compiling:
- `WiFi.h` & `WiFiUdp.h`
- `Firebase_ESP_Client.h`
- `DHT.h`
- `LiquidCrystal_I2C.h`
- `ESP32Servo.h`
- `LittleFS.h`
- `HTTPClient.h`
- `ArduinoJson.h`
- `NTPClient.h`

## 🚀 Installation and Usage

1. **Clone the Repository:** Download the project files.
2. **Configure Secrets:** 
   - Rename `example_secrets.h` to `secrets.h`.
   - Open `secrets.h` and update your Wi-Fi credentials (`WIFI_SSID`, `WIFI_PASSWORD`).
   - Replace the `API_KEY`, `DATABASE_URL`, `USER_EMAIL`, and `USER_PASSWORD` with your Firebase credentials.
   - Replace the `scriptUrl` and `spreadsheetId` with your Google Apps Script Web App URL and Google Sheets ID.
3. **Compile & Upload:** Select your ESP32 board in your IDE (Arduino IDE, PlatformIO, etc.) and upload the code.
4. **Dashboard Interaction:** Use your PlantPulse web dashboard (or interact directly with Firebase) to update the control thresholds. The ESP32 will fetch these and adjust its automated controls accordingly.

## 🎛️ Control Logic Overview

- **Temperature:** Triggers Relays 1 & 2 when the temperature exceeds `tempUp` and turns them off when it drops below `tempDown`.
- **Humidity:** Triggers Relay 6 based on upper and lower humidity thresholds (`humidUp` & `humidDown`). Relays 3 and the Servo motor also react dynamically to combined high-humidity and high-temperature conditions.
- **Light:** Relay 4 activates in the dark (LDR = HIGH) and deactivates in the light.
- **Moisture:** Relay 5 activates (LOW output for active-low relays) when moisture falls below `moistureDown` and deactivates when it exceeds `moistureUp`.
