# Further Research: Computer Vision & Communication for ESP32-CAM

This document outlines research into lightweight computer vision frameworks, communication protocols, and digital filters suitable for the ESP32-CAM (Seeed Studio) and its integration with the main RC control module.

## 1. Lightweight Computer Vision Frameworks

Given the resource constraints of the ESP32-CAM (dual-core 240MHz, 4MB PSRAM), the following frameworks are recommended for on-device processing:

### [ESP-WHO](https://github.com/espressif/esp-who)

- **Description**: Espressif's official AI development framework.
- **Key Features**: Face detection, recognition, and gesture recognition.
- **Use Case**: Best for projects requiring human tracking or specific facial triggers.

### [ESP-DL](https://github.com/espressif/esp-dl)

- **Description**: A deep learning library designed specifically for ESP32.
- **Key Features**: High-performance operator implementation (Conv2D, Pooling, etc.).
- **Use Case**: Building custom neural networks or porting small models for object classification.

### [TensorFlow Lite for Microcontrollers](https://www.tensorflow.org/lite/microcontrollers)

- **Description**: A version of TensorFlow designed for microcontrollers with only kilobytes of memory.
- **Key Features**: Extensive tooling (Edge Impulse) for training and quantizing models.
- **Use Case**: General-purpose TinyML tasks like motion detection or simple obstacle classification.

### [Shrinked OpenCV (SimpleCV)](https://github.com/joachim-neu/esp32-camera-opencv)

- **Description**: Ported subsets of OpenCV for the ESP32.
- **Key Features**: Basic image transformations (grayscale, threshold, Canny edge detection).
- **Use Case**: Simple lane following or color-blob tracking without deep learning overhead.

## 2. Communication Protocol Research

### I2C (Inter-Integrated Circuit)

- **Efficiency**: Wired communication, no radio interference.
- **Topology**: Master-Slave (XIAO as Master for vision, Thing Plus as Slave for actuation).
- **Advantage**: Zero latency compared to wireless; leaves WiFi entirely dedicated to video streaming.

## 3. Dedicated Communication Strategy ("Split Mode")

For maximum FPV performance, we move away from shared WiFi traffic:

- **Control over I2C**: Commands for speed and steering are sent via physical SCL/SDA lines.
- **Video over WiFi/WebSockets**: The vision module (XIAO) uses its WiFi radio *only* for streaming.

### Implementation Constraints

> [!TIP]
> **FPV Latency**: By removing control data from the WiFi channel, we eliminate "lag spikes" caused by the ESP32 switching between ESP-NOW and standard WiFi packets.

## 4. Web Portal & Control Override

A browser-based dashboard can provide a central interface for the RC car.

### Desktop/Mobile Web Dashboard

- **Live Stream**: MJPEG stream displayed in an `<img>` tag.
- **Virtual Joystick**: Using `nipplejs` or custom JS to send coordinates.
- **Control Override**: A dedicated UI toggle to take manual control from the autonomous logic.

### Architecture Overview

1. **ESP32-CAM** hosts an `ESPAsyncWebServer`.
2. **WebSocket** channel is opened for bidirectional telemetry and overrides.
3. **HTTP Endpoint** serves the static HTML/JS for the dashboard.

## 5. Digital Filters for Logic Responsiveness

Filter implementation can be split between the camera's hardware registers and software algorithms.

### Hardware-Level (OV2640 Registers)

Before data reaches the CPU, the OV2640 sensor can apply:

- **Contrast & Brightness**: Enhancing line visibility for lane detection.
- **Gamma Correction**: Normalizing light levels in varied environments (indoor/outdoor).

### Software-Level (ESP32 Side)

Implementing these filters in the pipeline makes logic more responsive:

| Filter Type | Purpose | Responsibility |
| :--- | :--- | :--- |
| **Thresholding** | Converts RGB to Binary (B&W) | Simplifies lane/object detection logic. |
| **Median Filter** | Removes salt-and-pepper noise | Reduces false positives in motion detection. |
| **Exponential Moving Average (EMA)** | Smooths sensor data (yaw/pitch) | Prevents jerky steering responses. |
| **Region of Interest (ROI)** | Processes only the bottom 1/3 of image | Dramatically speeds up frame rate by ignoring the "sky". |

## 6. General Topics for Further Reading

- **PID Control Loops**: Essential for smoothing steering based on CV output.
- **Optical Flow**: Estimating speed and movement using consecutive image frames.
- **Edge Impulse**: Tool for automated TinyML model creation for microcontrollers.
- **ESP32 WiFi/ESP-NOW Coexistence**: Official documentation on managing resource sharing.

## 7. Back Office: Site Mapping & Environmental Learning

While microcontrollers handle real-time response, an **Intel NUC (Linux Mint/Ubuntu)** provides the "Macro" intelligence for site mapping and long-term environment learning.

### Recommended Stack: ROS2 Humble

- **OS**: Linux Mint (Ubuntu 22.04 core is highly compatible with ROS2 Humble).
- **Framework**: [ROS2 Humble Hawksbill](https://docs.ros.org/en/humble/index.html).
- **Visualization**: **RViz2** for real-time map viewing and **Foxglove Studio** for web-based telemetry dashboards.

### SLAM Frameworks (Simultaneous Localization and Mapping)

| Framework | Best For | Requirement |
| :--- | :--- | :--- |
| **slam_toolbox** | 2D Mapping | 2D LiDAR + Odometry |
| **RTAB-Map** | 3D / Visual Mapping | RGB-D Camera + IMU |
| **Cartographer** | High-Precision | High-frequency LiDAR |

### Micro-to-Macro Bridge: `micro-ROS`

To connect the ESP32 modules to the NUC:

1. **micro-ROS Agent**: Runs on the NUC as a background service.
2. **micro-ROS Client**: Runs on the XIAO/Thing Plus, publishing directly to ROS2 topics (e.g., `/imu`, `/odom`, `/scan`).
3. **Transport**: WiFi (UDP/TCP) for untethered mapping.

### Workflow: Environment Learning

1. **Discovery**: RC car explores a room using FPV/Autonomous logic.
2. **Transmission**: Raw sensor data (IMU, Camera features, LiDAR if added) sent to NUC via micro-ROS.
3. **Processing**: NUC runs SLAM to build a persistent `.yaml`/`.pgm` map.
4. **Learning**: Over time, the NUC identifies "waypoint" features that can be optimized and sent back to the car for faster navigation.

## 8. Open Standards & Interoperability

The transition to ROS 2 and "Back Office" mapping is enabled by several key open standards that ensure long-term hardware and software interoperability.

### Data Distribution Service (DDS)

- **Standard Body**: Object Management Group (OMG).
- **Protocol**: **RTPS** (Real-Time Publish-Subscribe).
- **Impact**: Provides a decentralized, vendor-independent communication layer with fine-grained Quality of Service (QoS) controls (reliability, durability, etc.).

### Micro XRCE-DDS

- **Standard Body**: OMG.
- **Impact**: Specifically designed for Extremely Resource Constrained Environments. It allows the ESP32 (client) to talk to the ROS 2 network (agent) using a lightweight version of the DDS protocol.

### Geospatial & Mapping Standards

- **Standard Body**: Open Geospatial Consortium (OGC).
- **Formats**:
  - **GeoJSON/GeoTIFF**: Standard for 2D spatial data.
  - **3D Tiles / glTF**: Standards for streaming and representing 3D environments and point clouds.
- **REP (ROS Enhancement Proposals)**: Community-driven standards (e.g., **REP-105** for coordinate frames) that ensure different nav algorithms "speak the same language."

## 9. Networking Strategy: "One Node" vs "Two Nodes"

When bootstrapping the connection to the Home Network (SSID: `SpectrumSetup-4D87`), there are two primary paths:

### Option A: The "Stealth" Actuator (Recommended for FPV)

- **Nodes**: Only the **XIAO** appears on the router.
- **Role**: XIAO handles all WiFi (Video, Browser Control, NUC Telemetry).
- **Benefit**: Zero WiFi interference for the Thing Plus; lower power consumption; simpler IP management.
- **Data**: Thing Plus sends IMU data to XIAO over I2C, and XIAO forwards it to the NUC.

### Option B: The "Dual Node" (Best for micro-ROS)

- **Nodes**: Both **XIAO** and **Thing Plus** appear as separate IP addresses.
- **Role**: Each board connects to the NUC independently.
- **Benefit**: True distributed ROS 2 architecture; the Thing Plus can be debugged directly over the network.
- **Risk**: Potential for slightly more radio interference inside the small RC chassis.

## 10. Topics for Further Reading

- **ROS2 Navigation Stack (Nav2)**: For autonomous path planning on the NUC.
- **Foxglove Studio**: Modern, cross-platform robotics visualization.
- **micro-ROS for ESP32**: Specific implementation guides for PlatformIO.
- **LiDAR Integration**: Adding a lightweight unit (e.g., RPLidar A1) for 2D mapping. -- Garmin SparkFun with Qwiic is about $150.

## 11. Interesting Projects for Small Vehicles

These projects provide established frameworks and communities for autonomous RC car development, offering inspiration for vision, sensing, and learning.

### [Donkey Car](https://www.donkeycar.com/)

- **Hardware**: Raspberry Pi / NVIDIA Jetson + Standard RC Car.
- **Learning**: **Behavioral Cloning**. Uses a CNN (Convolutional Neural Network) to map camera images to steering and throttle.
- **Benefit**: Extremely accessible; large community; supports simulation.

### [F1TENTH](https://f1tenth.org/)

- **Hardware**: 1:10 scale (Traxxas Slash 4x4) + NVIDIA Jetson.
- **Focus**: Perception, Planning, and Control. Uses **ROS/ROS2** extensively.
- **Benefit**: Academic rigor; focuses on competitive racing and high-speed autonomy.

### [OpenBot](https://www.openbot.org/)

- **Hardware**: Uses a **Smartphone** as the brain + Arduino Nano for motor control.
- **Focus**: Cost-effective; leverages existing smartphone hardware (camera, CPU, sensors).
- **Benefit**: Unique approach to "splitting" compute; great for quick prototyping.

### [MIT RACECAR Neo](https://mit-racecar.github.io/)

- **Hardware**: NVIDIA Jetson Nano + High-end sensors (LiDAR, ZED Camera).
- **Focus**: Rapid Autonomous Complex Environment Competing Ackermann steeRing.
- **Benefit**: Focuses on professional-grade robotics algorithms in a small footprint.

### [DIY Robocars](https://diyrobocars.com/)

- **Community**: The broader enthusiast movement hosting races and sharing varied stacks (OpenCV, TensorFlow, Reinforcement Learning).

---

## 12. Educational Resources & Courses

Courses to bridge the gap from embedded programming to autonomous vehicle engineering.

### Open University (OpenLearn)

- **[Introduction to Artificial Intelligence](https://www.open.edu/openlearn/science-maths-technology/introduction-artificial-intelligence/content-section-0)**: Free course covering fundamentals, history, and social impact of AI. Good for high-level context.

### MIT OpenCourseWare (OCW)

- **[6.S094: Deep Learning for Self-Driving Cars](https://selfdrivingcars.mit.edu/)**: (Lex Fridman) An excellent introduction to deep learning applied to CV and autonomous vehicles.
- **[6.141: Robotics: Science and Systems](https://ocw.mit.edu/courses/6-141-robotics-science-and-systems-spring-2011/)**: Foundational robotics course covering motion planning and sensing.

### Coursera / EdX

- **[Self-Driving Cars Specialization (U of Toronto)](https://www.coursera.org/specializations/self-driving-cars)**: Highly technical, 4-course series covering Visual Perception, Localization, and Motion Planning.
- **[Robotics Specialization (U of Penn)](https://www.coursera.org/specializations/robotics)**: Covers aerial locomotion, mobility, and perception.

### Udacity

- **[Intro to Self-Driving Cars](https://www.udacity.com/course/intro-to-self-driving-cars--ud191)**: (Free) Covers basic Bayesian inference, linear algebra, and CV.
- **[AI for Robotics](https://www.udacity.com/course/artificial-intelligence-for-robotics--cs373)**: (Free) Taught by Sebastian Thrun; covers SLAM, PID, and Kalman Filters.

### TinyML & Embedded AI

- **[Edge Impulse Workshops](https://www.edgeimpulse.com/university)**: Practical guides for training models for ESP32/microcontrollers.
- **[HarvardX: Tiny Machine Learning (TinyML)](https://www.edx.org/professional-certificate/harvardx-tiny-machine-learning)**: Deep dive into ML on resource-constrained devices.
