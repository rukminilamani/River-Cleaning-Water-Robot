# River Cleaning, River Depth Detection and Water Quality Monitoring Robot

An IoT-based autonomous floating robot designed to collect floating waste, monitor water quality and provide remote monitoring through an ESP32-based web dashboard.

## 1. Project Overview

Water pollution caused by floating waste is a major environmental concern. This project proposes an IoT-enabled river cleaning robot that combines waste collection, water monitoring and wireless control in a single floating platform.

The system uses ESP32 and ESP32-CAM modules for embedded control, sensor data acquisition, camera monitoring and communication with a web-based dashboard.

## 2. Objectives

- Develop a floating robot for collecting waste from water bodies.
- Monitor water quality using sensors.
- Measure water depth using an ultrasonic sensor.
- Provide live camera monitoring.
- Enable wireless robot operation through a web dashboard.

## 3. Technologies Used

- **Microcontroller:** ESP32
- **Camera Module:** ESP32-CAM
- **Programming:** Embedded C/C++ (Arduino IDE)
- **Frontend:** HTML, CSS, JavaScript
- **Communication:** Wi-Fi and WebSocket
- **Hardware Interface:** GPIO and sensor interfacing

## 4. Hardware Components

| Component | Purpose |
|---|---|
| ESP32 | Main controller |
| ESP32-CAM | Live camera monitoring |
| TDS sensor | Water quality estimation |
| DS18B20 | Water temperature measurement |
| JSN-SR04T ultrasonic sensor | Distance/depth measurement |
| DHT11 | Ambient temperature and humidity |
| L298N motor driver | Motor control |
| DC motors | Robot movement |
| Battery and power supply | System power |

## 5. Key Features

1. Floating robot platform for waste collection.
2. Water quality monitoring using a TDS sensor.
3. Water temperature monitoring.
4. Ambient temperature and humidity monitoring.
5. Ultrasonic distance measurement.
6. Live camera monitoring using ESP32-CAM.
7. Web-based dashboard for sensor visualization.
8. Wireless robot movement and control.

## 6. System Architecture

The system consists of two ESP32-based modules.

- **Main ESP32:** Handles sensor interfacing, motor control, waste collection control and communication with the dashboard.
- **ESP32-CAM:** Provides live video monitoring.
- **Web Dashboard:** Displays sensor information and provides remote control through Wi-Fi and WebSocket communication.

## 7. My Contribution

Worked on embedded system development, sensor interfacing, ESP32 programming, IoT communication and web dashboard integration.

## 8. Project Outcome

Developed an IoT-based prototype integrating river waste collection, water monitoring and remote observation using embedded systems and wireless communication.

## 9. Future Scope

- GPS-based navigation.
- Automated waste detection and classification.
- Advanced water quality analysis.
- Solar-powered operation.
- Improved autonomous navigation and obstacle avoidance.

## 10. Repository Structure

```text
River-Cleaning-Water-Robot/
│
├── firmware/
│   └── esp32maincontroller/
│       ├── esp32maincontroller.ino
│       ├── dashboard.h
│       └── types.h
│
├── esp32-camera/
│   └── esp32-cam/
│       └── esp32-cam.ino
│
├── docs/
│   ├── 1_Main_Controller_ESP32_Code.pdf
│   ├── 2_ESP32_CAM_Code.pdf
│   ├── 3_Website_Dashboard_Code.pdf
│   └── Project documentation files
│
└── README.md
```

## 11. Project Domain

Embedded Systems | Internet of Things (IoT) | Robotics | Water Quality Monitoring
