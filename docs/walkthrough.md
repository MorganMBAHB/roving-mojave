# Arrma Grom Mojave Self-Driving Mod Walkthrough

This walkthrough explains the software architecture and the steps to verify the dual-microcontroller setup on your Arrma Grom Mojave.

## Project Structure

The project is split into two PlatformIO modules:
- `/controller-wroom`: Sparkfun Thing Plus (ESP32) for motor and steering control.
- `/vision-esp32cam`: Seeed Studio ESP32-CAM for image processing and navigation commands.

## Code Overview

### [Control Layer](file:///home/michael/.gemini/antigravity/scratch/self-driving-rc-mod/controller-wroom/src/main.cpp)
The Sparkfun Thing Plus acts as the "Driver." It uses the `ESP32Servo` library to generate 50Hz PWM signals:
- **Steering:** Pin 19 (Standard 1000us - 2000us)
- **Throttle:** Pin 18 (Standard 1000us - 2000us)
It listens on the Primary Serial port for commands from the ESP32-CAM in the format `S:xxxx,T:yyyy`.

### [Vision Layer](file:///home/michael/.gemini/antigravity/scratch/self-driving-rc-mod/vision-esp32cam/src/main.cpp)
The ESP32-CAM acts as the "Eyes." It initializes the OV2640 camera and currently sends a "Move Forward" heartbeat (`S:1500,T:1550`) to the controller. This is where you will implement your obstacle avoidance algorithms (e.g., color detection or TinyML).

## How to Test

1. **Wiring:**
   - Connect ESP32-CAM **TX** to Sparkfun Thing **RX** (and Ground).
   - Ensure the Arrma Grom ESC is connected to PIN 18 and the Steering Servo to PIN 19 on the Sparkfun board.
2. **Flash:**
   - Flash `/controller-wroom` to the Sparkfun Thing.
   - Flash `/vision-esp32cam` to the Seeed Studio module.
3. **Monitor:**
   - Open the Serial Monitor for the Sparkfun Thing. You should see `Navigation Update -> Steering: 1500, Throttle: 1550` logs every 100ms when the camera is powered on.

## Next Steps
- Implement specific obstacle detection logic in [vision-esp32cam/src/main.cpp](file:///home/michael/.gemini/antigravity/scratch/self-driving-rc-mod/vision-esp32cam/src/main.cpp).
- Fine-tune the PWM ranges for the Arrma Grom's specific hardware.
