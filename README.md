# IoT-Based Smart Footwear for Real-Time Health Monitoring

## Project Overview

Smart Footwear is an intelligent wearable monitoring system developed as a B.Tech Product Development project. It integrates embedded systems, IoT communication, sensor technology and web application development to monitor foot pressure distribution, physical movement and walking activity.

The system uses an ESP32 microcontroller, three Force Sensitive Resistors (FSRs) positioned at the heel, mid-foot and toe, and an MPU6050 accelerometer and gyroscope for movement-based step counting.

A responsive web application provides sensor visualization, interactive charts, activity analysis and session management. A Node.js backend proxy facilitates communication between the ESP32 and the web application while addressing browser cross-origin restrictions.

## Key Features

- Real-time foot pressure monitoring
- Movement-based step counting
- Accelerometer and gyroscope visualization
- Pitch and roll monitoring
- Interactive pressure distribution charts
- Activity and motion analysis
- Session recording and historical analytics
- Local data storage and JSON export
- Standalone demonstration mode
- ESP32 Wi-Fi integration
- Responsive dark and light themes
- Portable battery-powered hardware

## Technologies Used

**Hardware:** ESP32, FSR sensors, MPU6050, LM2596 buck converter and rechargeable batteries.

**Software:** HTML5, CSS3, JavaScript, Node.js, Embedded C++ and Arduino IDE.

**Communication:** Wi-Fi, HTTP REST API and JSON.

**Storage:** Browser Local Storage.

## Future Enhancements

- Bluetooth Low Energy (BLE) communication
- Dedicated Android mobile application
- Firebase cloud integration
- Advanced gait analysis
- Long-term activity tracking
- Improved sensor calibration and step-counting accuracy

## Project Status

The standalone website and ESP32 integration layer have been developed. The ESP32 sensor API has been verified, while complete live website synchronization is undergoing hardware testing.

This project is an educational wearable monitoring prototype and is not a medically validated diagnostic device.
