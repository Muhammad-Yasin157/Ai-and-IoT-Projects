<div align="center">

# ☀️🌱 Smart Agri-Voltaic Monitoring & Optimization System

**An ESP32 prototype that combines solar panel monitoring, servo tracking, smart irrigation and an IoT dashboard**

![ESP32](https://img.shields.io/badge/Board-ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white)
![Blynk](https://img.shields.io/badge/IoT-Blynk-23C48E?style=for-the-badge)
![AI](https://img.shields.io/badge/AI-Random_Forest-8A2BE2?style=for-the-badge)
![Course](https://img.shields.io/badge/Course-ME--446_AI_%26_IoT-1F6FEB?style=for-the-badge)

🎓 Open Ended Lab • Department of Mechanical Engineering • NED University of Engineering & Technology

</div>

---

## 📌 Overview
Agrivoltaics uses the same land for farming and solar power. This prototype monitors crop conditions and panel output, moves a servo toward the brighter side and waters the soil when needed.

## ✨ Features
- 🌡️ Temperature, humidity and soil moisture monitoring
- 🔆 LDR-based servo tracking (30° to 150°)
- ⚡ Voltage and current measurement
- 💧 Pump on below 30% soil moisture, off above 35%
- 🤖 Wheat soil-moisture recommendation using Random Forest Regression (model not included in this firmware)
- 📱 Live Blynk dashboard

## 🏗️ System Architecture
```mermaid
flowchart LR
    S[DHT11, soil, LDR, voltage and current sensors] --> E[ESP32]
    E --> M[Servo motors]
    E --> R[Relay] --> P[Water pump]
    E <-- Wi-Fi --> B[Blynk dashboard]
    A[Random Forest model] -. moisture recommendation .-> E
```

## 🔌 Circuit
![Circuit schematic](images/circuit_schematic.png)

| Device / signal | ESP32 pin |
|---|---|
| DHT11 | GPIO4 |
| Servo 1 / Servo 2 | GPIO18 / GPIO19 |
| LDR 1 / LDR 2 | GPIO34 / GPIO35 |
| Soil moisture | GPIO32 |
| Pump driver | GPIO26 |
| Voltage sensor | GPIO33 |
| ACS712 current sensor | GPIO36 (SP) |

## 📱 Dashboard
![Blynk dashboard](images/blynk_dashboard.png)

## 🧪 Test Results (as reported)
| Test | Observation |
|---|---|
| DHT11 | Readings shown on the serial monitor |
| Soil sensor | Responded correctly to damp paper |
| LDR tracking | Servo 1 followed the light |
| Servo 2 | Moved through three positions |
| Voltage / current | Consistent with multimeter checks |
| Blynk | Matched the serial monitor |
| Pump | Relay switched on and off |

## ⚠️ Limitations
- LDR values are raw ADC counts, not lux.
- Soil moisture percentage depends on calibration and soil type.
- Voltage and current readings need calibration.
- The AI model may not generalise to other crops or climates.

## 🚀 Future Work
- Data logging and history charts
- Better sensor calibration
- Testing the AI model on more soils, seasons and growth stages

## 📂 Folder Structure
```
02-Smart-Agri-Voltaic-System/
├── README.md
├── images/
├── smart_agri_voltaic/
└── report/
```

## 👥 Team
| Name | Roll No. |
|---|---|
| Muhammad Yasin | ME-23157 |
| Muhammad Usman | ME-23054 |
| Ammad Ali | ME-23061 |
| Reyan Rashid | ME-23063 |
