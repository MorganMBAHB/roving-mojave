# Arrma Grom Mojave: System Design & Integration Guide

This document serves as the authoritative guide for the autonomous conversion of the Arrma Grom Mojave RC car. It combines hardware specifications, wiring diagrams, and software architecture.

## 1. System Architecture

The project uses a dual-microcontroller approach to separate real-time control from high-level vision and navigation tasks.

### Core Components

- **Primary Controller (Sparkfun Thing Plus - ESP32-WROOM-C):**
  - **Role:** Actuator Control & Telemetry Hub.
  - **Responsibilities:** PWM signal generation for ESC/Servo, IMU data collection, safety failsafes.
- **Vision Processor (Seeed Studio XIAO ESP32S3 Sense):**
  - **Role:** Master Control & Vision Engine.
  - **Responsibilities:** Camera frame capture, MJPEG streaming, future AI/CV processing, and I2C master for commanding the Thing Plus.
- **High-Level Control (Intel NUC):**
  - **Role:** ROS2 System.
  - **Responsibilities:** Complex mapping, SLAM, and path planning. Sends commands to the ESP32 via micro-ROS.

---

## 2. Data Flow

```mermaid
graph TD
    NUC[Intel NUC - ROS2] -- micro-ROS (Wi-Fi) --> XIAO[XIAO ESP32S3]
    XIAO -- I2C (Master) --> Thing[SparkFun Thing Plus]
    Thing -- PWM --> ESC[RC Speed Controller]
    Thing -- PWM --> Servo[Steering Servo]
    IMU[ICM-20948 IMU] -- Qwiic/I2C --> Thing
    Camera[OV2640] -- Parallel --> XIAO
    XIAO -- MJPEG Stream (Wi-Fi) --> Browser[Remote Dashboard]
```

---

## 3. Hardware & Wiring

### 3.1 Voltage Safety (CRITICAL)

- **ESP32 Pins are 3.3V ONLY.**
- RC Receivers/ESCs typically output **5V to 6V** on the signal lines.
- **Always use a logic level shifter or a voltage divider (1kΩ/2kΩ) when tapping 5V signals.**

### 3.2 Pin Mapping: SparkFun Thing Plus (Actuators & Logging)

| Function | Pin Label | GPIO | Logic Level | Description |
| :--- | :--- | :--- | :--- | :--- |
| **Throttle PWM Out** | 18 | 18 | 3.3V | Signal to ESC |
| **Steering PWM Out** | 19 | 19 | 3.3V | Signal to Steering Servo |
| **Throttle Tap In** | 32 | 32 | 3.3V (Max) | Input from Receiver (via Y-cable) |
| **Steering Tap In** | 33 | 33 | 3.3V (Max) | Input from Receiver (via Y-cable) |
| **I2C SDA** | SDA | 21 | 3.3V | I2C Data (Qwiic & XIAO Header) |
| **I2C SCL** | SCL | 22 | 3.3V | I2C Clock (Qwiic & XIAO Header) |
| **SD CS** | 5 | 5 | 3.3V | Chip Select for on-board MicroSD |

### 3.3 Pin Mapping: XIAO ESP32S3 Sense (Vision & Master)

| Function | Pin Label | GPIO | Logic Level | Description |
| :--- | :--- | :--- | :--- | :--- |
| **I2C SDA** | D4 | 5 | 3.3V | I2C Master Data to Thing Plus |
| **I2C SCL** | D5 | 6 | 3.3V | I2C Master Clock to Thing Plus |
| **Camera Pins** | Multiple | - | 3.3V | See `camera_pins.h` for details |

---

## 4. Software Layers

### 4.1 Actuator Layer (`controller-wroom`)

- Configured as an **I2C Slave (0x08)**.
- Receives 6-byte control packets: `[HEADER][SteerH][SteerL][ThrotH][ThrotL][CHECKSUM]`.
- Directly interfaces with `ESP32Servo` library and `ICM_20948` IMU library.

### 4.2 Vision/Master Layer (`vision-esp32cam`)

- Configured as an **I2C Master**.
- Hosts an MJPEG stream for remote viewing.
- (In Progress) micro-ROS client to bridge ROS2 commands from the NUC to the I2C bus.

### 4.3 Logger Layer (`pwm-logger`)

- Independent module for recording manual training data to the SD card.
- Synchronizes timestamped PWM values for offline model training.

---

## 5. Verification Plan

### Automated Build Tests

- All PlatformIO projects must compile without errors.
- Checksums in I2C packets must be verified on both ends.

### Manual Field Tests

1. **Actuator Sweep:** Verify full range of motion for steering and throttle via Serial Override.
2. **Telemetry Check:** Verify IMU readings are updating in the telemetry log.
3. **Communication Bridge:** Verify XIAO can drive the Thing Plus via I2C commands.
4. **micro-ROS Connectivity:** Verify topic subscription from the NUC to the XIAO.
