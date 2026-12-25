<div align="center">

# 🌬️ Smart Air Quality Monitoring & Ventilation System

**An ESP32-based IoT prototype that monitors indoor conditions and controls a ventilation fan**

![ESP32](https://img.shields.io/badge/Board-ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white)
![Blynk](https://img.shields.io/badge/IoT-Blynk-23C48E?style=for-the-badge)
![Course](https://img.shields.io/badge/Course-ME--446_AI_%26_IoT-1F6FEB?style=for-the-badge)
![Status](https://img.shields.io/badge/Status-Testing_Pending-F0AD4E?style=for-the-badge)

🎓 Open Ended Lab • Department of Mechanical Engineering • NED University of Engineering & Technology

</div>

---

## 📌 Overview
Indoor air can be affected by dust, smoke, vapours and poor ventilation. This project designs a low-cost system that reads environmental sensors, shows readings on an LCD, raises alerts, switches a DC fan at a threshold and is designed to send data to a Blynk dashboard over Wi-Fi.

## ✨ Features
- 🌡️ Temperature and humidity sensing
- 🧪 Relative gas response (MQ-135)
- 🌫️ Optical dust sensing
- 🚦 Green, yellow and red status LEDs with a buzzer
- 🌀 Threshold-based fan control
- 📱 Remote monitoring through Blynk

## 🏗️ System Architecture
```mermaid
flowchart LR
    A[MQ-135] --> E[ESP32]
    B[DHT11] --> E
    C[Dust sensor] --> E
    D[Potentiometer] -. pin to be reassigned .-> E
    E --> F[I2C LCD]
    E --> G[LEDs and buzzer]
    E --> H[IRF520 driver] --> I[DC fan]
    E -- Wi-Fi --> J[Blynk dashboard]
```

## 🧰 Components
| Component | Role |
|---|---|
| ESP32 development board | Controller and Wi-Fi |
| MQ-135 | Gas-sensitive response |
| DHT11 | Temperature and relative humidity |
| Sharp GP2Y1010 series | Dust sensing |
| I2C LCD (0x27) | Local display |
| IRF520 MOSFET module | Fan switching |
| DC fan | Ventilation |
| LEDs, buzzer, potentiometer | Status, alert and threshold setting |

## 🔌 Pin Allocation
| Device / signal | ESP32 pin |
|---|---|
| DHT11 data | GPIO25 |
| MQ-135 analogue output | GPIO34 |
| Dust sensor output | GPIO35 |
| Dust sensor LED control | GPIO27 |
| Green / yellow / red LED | GPIO14 / GPIO13 / GPIO33 |
| Buzzer | GPIO32 |
| Fan driver input | GPIO26 |
| LCD SDA / SCL | GPIO21 / GPIO22 |
| Potentiometer wiper | ⚠️ Not assigned (GPIO36 is not exposed on this board) |

## 📊 Blynk Datastreams
| Virtual pin | Data |
|---|---|
| V0 | MQ-135 raw value |
| V1 | Temperature (°C) |
| V2 | Humidity (%RH) |
| V3 | Dust raw value |
| V4 | Fan status |
| V5 | Air status |
| V6 | Threshold setpoint |

## ⚙️ Control Logic
1. Read the sensors and the threshold setting.
2. Check that the readings are valid and filter them.
3. Compare the MQ-135 response with the threshold.
4. Switch the fan and alerts on or off.
5. Update the LCD and Blynk, then repeat.

Intended threshold mapping (once the potentiometer has a valid ADC1 pin):

`Threshold = 500 + (ADC / 4095) × 3000`

## 🧪 Project Status
| Item | Status |
|---|---|
| System design and pin plan | ✅ Documented |
| LCD I2C address detection | ✅ Detected at 0x27 |
| Potentiometer input | ⚠️ Needs a new pin |
| Sensor, fan and Wi-Fi tests | ⏳ Pending |
| Live Blynk verification | ⏳ Pending |

> The observation tables and dashboard image in the report are **illustrative examples**, not measured results.

## ⚠️ Limitations
- MQ-135 gives a relative response. It is not a calibrated AQI, ppm or CO₂ reading.
- Dust values need correct pulse timing and calibration.
- Check that no sensor output exceeds the ESP32 input limit.

## 🚀 Future Work
- Reassign the potentiometer pin
- Calibrate the sensors against reference instruments
- Add data logging and verify hysteresis
- Measure fan current, airflow and power

## 👥 Team
| Name | Roll No. |
|---|---|
| Hunain Hussain | ME-23112 |
| Muhammad Yasin | ME-23157 |
| Hamza Bin Anwar | ME-23115 |
| Prem Kumar | ME-23164 |

<div align="center">

⭐ *If you find this project useful, consider giving it a star.*

</div>
