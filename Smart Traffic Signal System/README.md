<div align="center">

# 🚦 Smart Traffic Signal & Congestion Monitoring System

**An ESP32 traffic signal that adapts green time to demand and shows live data on a web dashboard**

![ESP32](https://img.shields.io/badge/Board-ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white)
![Firebase](https://img.shields.io/badge/Cloud-Firebase-FFCA28?style=for-the-badge&logo=firebase&logoColor=black)
![Vercel](https://img.shields.io/badge/Dashboard-Vercel-000000?style=for-the-badge&logo=vercel)
![C++](https://img.shields.io/badge/Code-Arduino_C++-00599C?style=for-the-badge&logo=cplusplus)

🎓 ME-446 AI & IoT • Open Ended Lab • NED University of Engineering & Technology

### 🔗 [Open the Live Dashboard](https://smart-traffic-amber.vercel.app/)

</div>

---

## 📌 Overview
Fixed-time signals give every road the same green time. This prototype counts vehicles on two roads with ultrasonic sensors and adjusts the green time to match the demand.

## ✨ Features
- 🚗 Vehicle detection and counting on two roads
- 📊 LOW / MEDIUM / HIGH congestion from a rolling 3-second window
- ⏱️ Adaptive green time, extended when demand rises
- 🖥️ Status on a 16x2 I2C LCD
- ☁️ Live upload to Firebase Realtime Database
- 📴 Signals keep working without Wi-Fi

## 📸 Prototype
![Prototype](images/prototype.png)

## 🏗️ System Architecture
```mermaid
flowchart LR
    L[Left sensor] --> E[ESP32]
    R[Right sensor] --> E
    E --> S[Traffic LEDs]
    E --> D[LCD]
    E -- Wi-Fi / HTTPS --> F[(Firebase)] --> W[Vercel dashboard]
```

## 🚥 Signal Logic
| Vehicles in last 3 s | Congestion | Green time |
|---|---|---|
| 0 – 1 | 🟢 LOW | 5 s |
| 2 | 🟡 MEDIUM | 10 s |
| 3 or more | 🔴 HIGH | 15 s |

Yellow lasts 2 s. A vehicle is detected when it is closer than 15 cm on two readings in a row.

## 🔌 Pin Map
| Function | Left road | Right road |
|---|---|---|
| Ultrasonic TRIG / ECHO | 5 / 18 | 19 / 23 |
| Red / Yellow / Green | 25 / 26 / 27 | 32 / 33 / 4 |

LCD (0x27): SDA 21, SCL 22

## 🖥️ Dashboard
![Dashboard](images/dashboard.png)

## 🚀 Getting Started
1. Install the ESP32 board package and the **LiquidCrystal I2C** library in Arduino IDE.
2. In `smart_traffic_signal/`, copy `secrets.example.h` to `secrets.h`.
3. Add your Wi-Fi name, password and Firebase URL.
4. Select **ESP32 Dev Module** and upload.

## ⚠️ Limitations
- Counts passing vehicles, not queue length.
- No all-red clearance interval between directions.
- Ultrasonic ECHO lines need a 3.3 V-safe interface.
- HTTPS certificate checking is disabled; secure the database rules before real use.

## 🔮 Future Work
All-red phase, timestamped logging, traffic forecasting with AI and a pedestrian phase.

## 👥 Team
| Name | Roll No. |
|---|---|
| Inam Ullah | ME-23156 |
| Muhammad Yasin | ME-23157 |

The report includes a declaration of generative AI use.
