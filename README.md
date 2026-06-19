# 🤖 Autonomous Mobile Robot – ESP32 Based Navigation Platform

An ESP32-powered mobile robot developed as a university engineering project, integrating **manual control, autonomous navigation, line following, GPS localization, and fault-tolerant embedded control** into a single platform.

---

## 📌 Project Overview

This project consists of the design and implementation of a **multi-mode autonomous mobile robot** capable of operating under different navigation strategies.

The robot combines embedded control, environmental sensing, wireless communication, and autonomous decision-making to operate under different scenarios without external infrastructure.

Operating modes include:

* 📱 Bluetooth manual driving
* 🚧 Autonomous obstacle avoidance
* 🛣️ Black line following
* 🌍 GPS data acquisition
* ⚙️ Real-time embedded control

This project was developed to apply concepts in:

* Embedded Systems
* Mobile Robotics
* Autonomous Navigation
* Sensor Fusion
* Mechatronics Design
* Real-Time Systems

---

# System Architecture

```text
                   Smartphone
                        │
                Bluetooth (ESP32)
                        │
 ┌─────────────────────────────────────────┐
 │                 ESP32                   │
 │                                         │
 │ • Motion Controller                     │
 │ • Autonomous Decision Logic             │
 │ • GPS Processing                        │
 │ • ADC Sensor Acquisition                │
 │ • Watchdog Supervision                  │
 └─────────────────────────────────────────┘
      │           │            │
      │           │            │
      ▼           ▼            ▼

 Motor Driver   HC-SR04      GPS NEO-6M
  (TB6612FNG)  Ultrasonic      Module

      │
      ▼

 Differential Drive Platform
```

---

# ✨ Features

## 📲 Bluetooth Remote Control

The robot supports wireless operation through Bluetooth communication using an ESP32.

Available commands:

| Command | Action          |
| ------- | --------------- |
| A       | Move Forward    |
| B       | Move Backward   |
| I       | Turn Left       |
| D       | Turn Right      |
| S       | Stop            |
| T       | Autonomous Mode |
| F       | Line Following  |
| G       | GPS Data        |
| H       | High Speed      |
| M       | Medium Speed    |
| L       | Low Speed       |

---

## 🚧 Autonomous Obstacle Avoidance

An **HC-SR04 ultrasonic sensor mounted on a servo motor** enables environmental scanning and autonomous navigation.

Decision process:

1. Move forward
2. Detect obstacle
3. Stop movement
4. Scan left and right
5. Compare available distances
6. Select optimal direction
7. Resume navigation

---

## 🛣️ Line Following Mode

The robot includes a **6-channel analog sensing system** for black line tracking.

Control strategy:

* Left sensors active → Turn left
* Center sensors active → Move forward
* Right sensors active → Turn right
* No line detected → Reverse

---

## 🌍 GPS Telemetry

Integrated with a **NEO-6M GPS module** for real-time localization.

Available telemetry:

* Latitude
* Longitude
* Altitude
* Satellite count
* HDOP precision
* Date and time

All data is transmitted through Bluetooth.

---

## 🛡️ Reliability – Watchdog Timer

To increase robustness and reliability, the control firmware implements a **Watchdog Timer (WDT)**.

Main functions:

✔ Detect execution stalls
✔ Recover blocked states
✔ Improve autonomous operation stability
✔ Increase embedded system reliability

---

# 🔧 Hardware

| Component       | Model              |
| --------------- | ------------------ |
| Microcontroller | ESP32              |
| Motor Driver    | TB6612FNG          |
| Distance Sensor | HC-SR04            |
| GPS Module      | NEO-6M             |
| Servo Motor     | SG90 / MG995       |
| Communication   | Bluetooth          |
| Drive System    | Differential Drive |

---

# 📚 Software Stack

```cpp
BluetoothSerial
TinyGPS++
HardwareSerial
analogWrite
ESP32Servo
driver/adc
esp_task_wdt
```

---

# 🚀 Technical Highlights

* Embedded firmware development in C++ for ESP32
* Differential drive motion control
* Real-time obstacle detection and avoidance
* GPS integration and telemetry transmission
* Multi-sensor decision-making
* Analog signal acquisition using ESP32 ADC
* Autonomous and manual operating modes
* Embedded fault tolerance implementation

---

# 📈 Future Improvements

* SLAM implementation
* IMU sensor fusion
* ROS2 migration
* Camera-based navigation
* Path planning algorithms
* Mobile application development
* AI-based object detection

---

# 👨‍💻 Author

**Rafael Garcia Romero**
Mechatronics Engineering | Computer Vision | Embedded Systems
