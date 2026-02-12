/**
 * ROLE: Real-time Actuator Controller & Telemetry Hub (Slave)
 * DATA FLOW: XIAO ESP32S3 (Master) -> I2C -> THIS MODULE -> RC Hardware
 * TELEMETRY: ICM-20948 (IMU) -> I2C -> THIS MODULE -> (Future: Forward to
 * XIAO/Browser)
 */

#include "ICM_20948.h" // SparkFun ICM-20948 Library
#include <Arduino.h>
#include <ESP32Servo.h>
#include <Wire.h>

// I2C Configuration
const int SLAVE_ADDR = 0x08; // Address this module occupies on the I2C bus
const byte HEADER = 0xAA;    // Start of packet header from XIAO

// Actuator State
uint16_t targetSteering = 1500;
uint16_t targetThrottle = 1500;
bool newData = false;

// --- PIN ASSIGNMENTS (SparkFun Thing Plus ESP32-WROOM-C) ---
// THROTTLE_PIN (GPIO 18): 3.3V Output. Directly connected to the ESC signal
// wire.
const int THROTTLE_PIN = 18;

// STEERING_PIN (GPIO 19): 3.3V Output. Directly connected to the Steering Servo
// signal wire.
const int STEERING_PIN = 19;

// QWIIC / I2C BUS (Shared with Master XIAO):
// SDA (GPIO 21): 3.3V. Data line for IMU and Master Control link.
// SCL (GPIO 22): 3.3V. Clock line for IMU and Master Control link.

// PWM Ranges
const int PWM_MIN = 1000;
const int PWM_NEUTRAL = 1500;
const int PWM_MAX = 2000;

Servo throttleServo;
Servo steeringServo;
ICM_20948_I2C myICM; // IMU Object

/**
 * I2C Receive Callback
 * Triggered when the XIAO (Master) sends control data.
 */
void receiveEvent(int howMany) {
  if (howMany == 6) {
    byte packet[6];
    for (int i = 0; i < 6; i++) {
      packet[i] = Wire.read();
    }

    // Packet Validation: Header [0xAA] + Steering [2] + Throttle [2] + Checksum
    // [1]
    if (packet[0] == HEADER) {
      byte checksum = packet[1] ^ packet[2] ^ packet[3] ^ packet[4];
      if (checksum == packet[5]) {
        targetSteering = (packet[1] << 8) | packet[2];
        targetThrottle = (packet[3] << 8) | packet[4];
        newData = true;
      }
    }
  } else {
    while (Wire.available())
      Wire.read(); // Flush unexpected data
  }
}

void setup() {
  Serial.begin(115200);

  // Servo Setup (Timer allocation for ESP32)
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  steeringServo.setPeriodHertz(50);
  throttleServo.setPeriodHertz(50);
  steeringServo.attach(STEERING_PIN, PWM_MIN, PWM_MAX);
  throttleServo.attach(THROTTLE_PIN, PWM_MIN, PWM_MAX);

  // Initialize Actuators to Neutral
  steeringServo.writeMicroseconds(PWM_NEUTRAL);
  throttleServo.writeMicroseconds(PWM_NEUTRAL);

  // I2C Initialization
  // Wire.begin(ADDR, SDA, SCL) - Note: GPIO 21/22 are standard for Qwiic on
  // Thing Plus
  Wire.begin(SLAVE_ADDR, 21, 22);
  Wire.onReceive(receiveEvent);

  Serial.println("Thing Plus Controller: Initialized as I2C Slave (0x08)");

  // IMU Initialization (ICM-20948)
  bool initialized = false;
  while (!initialized) {
    myICM.begin(Wire, 1); // 1 = ADR pin is high (default for SparkFun breakout)
    if (myICM.status != ICM_20948_Stat_Ok) {
      Serial.println("IMU Init Failed. Retrying...");
      delay(500);
    } else {
      initialized = true;
    }
  }
  Serial.println("ICM-20948 IMU: Initialized via Qwiic/I2C");

  Serial.println("Ready for Master Control (XIAO) commands.");
}

void loop() {
  // 1. Process New Control Data from XIAO
  if (newData) {
    steeringServo.writeMicroseconds(
        constrain(targetSteering, PWM_MIN, PWM_MAX));
    throttleServo.writeMicroseconds(
        constrain(targetThrottle, PWM_MIN, PWM_MAX));

    // Serial debugging for field verification
    Serial.printf("ROLE_ACTUATOR: St:%d Th:%d\n", targetSteering,
                  targetThrottle);
    newData = false;
  }

  // 2. Sample IMU Telemetry (Position Fine Tuning)
  if (myICM.dataReady()) {
    myICM.getAGMT(); // Get Accel, Gyro, Mag, Temp
    Serial.printf("ROLE_TELEMETRY: AccelX:%.2f AccelY:%.2f AccelZ:%.2f\n",
                  myICM.accX(), myICM.accY(), myICM.accZ());
  }

  // 3. Serial Debug Override (Direct Field Control)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    if (cmd.startsWith("S:")) {
      int sPos = cmd.indexOf("S:") + 2;
      int tPos = cmd.indexOf(",T:");
      if (tPos != -1) {
        int sVal = cmd.substring(sPos, tPos).toInt();
        int tVal = cmd.substring(tPos + 3).toInt();
        steeringServo.writeMicroseconds(constrain(sVal, PWM_MIN, PWM_MAX));
        throttleServo.writeMicroseconds(constrain(tVal, PWM_MIN, PWM_MAX));
        Serial.printf("FIELD_OVERRIDE: St:%d Th:%d\n", sVal, tVal);
      }
    }
  }

  delay(20); // Maintain stability, 50Hz control loop is sufficient
}
