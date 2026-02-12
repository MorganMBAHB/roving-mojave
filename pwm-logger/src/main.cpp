#include <Arduino.h>
#include <SD.h>
#include <SPI.h>

// --- PIN ASSIGNMENTS (SparkFun Thing Plus ESP32-WROOM-C) ---
// PIN_THROTTLE (GPIO 32): 3.3V Input. Tapped via Y-cable from RC Receiver Channel 2.
// WARNING: Signal must be level-shifted if original receiver output is 5V.
const int PIN_THROTTLE = 32;

// PIN_STEERING (GPIO 33): 3.3V Input. Tapped via Y-cable from RC Receiver Channel 1.
// WARNING: Signal must be level-shifted if original receiver output is 5V.
const int PIN_STEERING = 33;

// SD_CS (GPIO 5): 3.3V Output. Dedicated Chip Select for the on-board MicroSD slot.
const int SD_CS = 5;

// Variables to store pulse widths
volatile uint32_t throttle_start = 0;
volatile uint32_t throttle_width = 1500;
volatile uint32_t steering_start = 0;
volatile uint32_t steering_width = 1500;

// Interrupt Service Routines
void IRAM_ATTR handleThrottle() {
  uint32_t now = micros();
  if (digitalRead(PIN_THROTTLE) == HIGH) {
    throttle_start = now;
  } else {
    if (throttle_start > 0) {
      throttle_width = now - throttle_start;
    }
  }
}

void IRAM_ATTR handleSteering() {
  uint32_t now = micros();
  if (digitalRead(PIN_STEERING) == HIGH) {
    steering_start = now;
  } else {
    if (steering_start > 0) {
      steering_width = now - steering_start;
    }
  }
}

// Data Logging
File logFile;
const char *logFileName = "/pwm_log.csv";
unsigned long lastLogTime = 0;
const unsigned long logInterval = 100; // Log every 100ms

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }

  Serial.println("PWM Logger Initializing...");

  // Setup PWM pins
  pinMode(PIN_THROTTLE, INPUT);
  pinMode(PIN_STEERING, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_THROTTLE), handleThrottle, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_STEERING), handleSteering, CHANGE);

  // Initialize SD Card
  if (!SD.begin(SD_CS)) {
    Serial.println("SD Card initialization failed!");
  } else {
    Serial.println("SD Card initialized.");

    // Create/Open log file
    logFile = SD.open(logFileName, FILE_APPEND);
    if (logFile) {
      if (logFile.size() == 0) {
        logFile.println("timestamp_ms,throttle_us,steering_us,speed_pts,"
                        "turning_radius_pts");
      }
      logFile.close();
      Serial.println("Logging started to: " + String(logFileName));
    } else {
      Serial.println("Failed to open log file for writing.");
    }
  }
}

// Simple translation logic
float translateToSpeed(uint32_t pulse) {
  // Assuming 1500us is neutral, 1000us max reverse, 2000us max forward
  // Returns a value from -1.0 to 1.0
  return (float)(pulse - 1500) / 500.0f;
}

float translateToTurningRadius(uint32_t pulse) {
  // Returns a value from -1.0 (full left) to 1.0 (full right)
  return (float)(pulse - 1500) / 500.0f;
}

void loop() {
  unsigned long now = millis();

  if (now - lastLogTime >= logInterval) {
    lastLogTime = now;

    float speed = translateToSpeed(throttle_width);
    float turn = translateToTurningRadius(steering_width);

    // Print to Serial
    Serial.printf("T: %lu us (%.2f) | S: %lu us (%.2f)\n", throttle_width,
                  speed, steering_width, turn);

    // Log to SD
    logFile = SD.open(logFileName, FILE_APPEND);
    if (logFile) {
      logFile.printf("%lu,%lu,%lu,%.2f,%.2f\n", now, throttle_width,
                     steering_width, speed, turn);
      logFile.close();
    }
  }
}
