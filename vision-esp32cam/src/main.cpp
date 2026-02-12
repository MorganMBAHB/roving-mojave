/**
 * ROLE: Master Control & Vision Engine
 * DATA FLOW: Browser (WebSocket) -> THIS MODULE -> I2C -> Thing Plus (Actuator)
 * VISION: Camera -> THIS MODULE -> WiFi -> Browser (MJPEG Stream)
 */

#include "esp_camera.h"
#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>

// WiFi and ROS2 Configuration
#include "wifi_credentials.h"
#include <geometry_msgs/msg/twist.h>
#include <micro_ros_platformio.h>
#include <rcl/rcl.h>
#include <rclc/executor.h>
#include <rclc/rclc.h>

// Select camera model
#define CAMERA_MODEL_XIAO_ESP32S3
#include "camera_pins.h"

// --- ROS2 Configuration ---
rcl_subscription_t subscriber;
geometry_msgs__msg__Twist msg;
rclc_executor_t executor;
rclc_support_t support;
rcl_allocator_t allocator;
rcl_node_t node;

// Forward Declarations
void sendCommand(uint16_t steering, uint16_t throttle);
void error_loop();

#define RCCHECK(fn)                                                            \
  {                                                                            \
    rcl_ret_t temp_rc = fn;                                                    \
    if ((temp_rc != RCL_RET_OK)) {                                             \
      error_loop();                                                            \
    }                                                                          \
  }
#define RCSOFTCHECK(fn)                                                        \
  {                                                                            \
    rcl_ret_t temp_rc = fn;                                                    \
    if ((temp_rc != RCL_RET_OK)) {                                             \
    }                                                                          \
  }

void error_loop() {
  while (1) {
    delay(100);
  }
}

// --- PIN ASSIGNMENTS (Seeed XIAO ESP32S3 Sense) ---
// I2C MASTER BUS (Connects to Thing Plus):
// SDA (GPIO 5): 3.3V Data. Connected to Thing Plus SDA.
// SCL (GPIO 6): 3.3V Clock. Connected to Thing Plus SCL.

// CAMERA PINS:
// Defined in camera_pins.h. Uses a parallel DVP interface.

// Communication Configuration
const int SLAVE_ADDR = 0x08; // I2C Address of the Thing Plus (Actuation Module)
const byte HEADER = 0xAA;    // Start of packet header for synchronization

// --- ROS2 Callback ---
void subscription_callback(const void *msgin) {
  const geometry_msgs__msg__Twist *received_msg =
      (const geometry_msgs__msg__Twist *)msgin;

  // Map ROS2 twist (linear x and angular z) to RC PWM range (1000-2000)
  // linear.x: 1.0 (full speed) -> 2000, -1.0 (full reverse) -> 1000
  // angular.z: 1.0 (full left) -> 1000, -1.0 (full right) -> 2000
  uint16_t throttle = 1500 + (received_msg->linear.x * 500);
  uint16_t steering = 1500 - (received_msg->angular.z * 500);

  // Send to Actuator Module (Thing Plus) via I2C
  sendCommand(constrain(steering, 1000, 2000), constrain(throttle, 1000, 2000));
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();

  // 1. micro-ROS WiFi Setup
  IPAddress agent_ip;
  agent_ip.fromString(AGENT_IP);
  set_microros_wifi_transports((char *)WIFI_SSID, (char *)WIFI_PASSWORD,
                               agent_ip, AGENT_PORT);

  allocator = rcl_get_default_allocator();

  // create init_options
  RCCHECK(rclc_support_init(&support, 0, NULL, &allocator));

  // create node
  RCCHECK(rclc_node_init_default(&node, "esp32_vision_master", "", &support));

  // create subscriber
  RCCHECK(rclc_subscription_init_default(
      &subscriber, &node,
      ROSIDL_GET_MSG_TYPE_SUPPORT(geometry_msgs, msg, Twist), "cmd_vel"));

  // create executor
  RCCHECK(rclc_executor_init(&executor, &support.context, 1, &allocator));
  RCCHECK(rclc_executor_add_subscription(&executor, &subscriber, &msg,
                                         &subscription_callback, ON_NEW_DATA));

  // 2. Camera Initialization
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_UXGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }

  // 2. I2C Initialization (Master Mode)
  // SDA on D4 (GPIO 5), SCL on D5 (GPIO 6)
  Wire.begin(5, 6);

  Serial.println("XIAO ESP32S3: Initialized as Master (WiFi/Vision Hub)");
}

/**
 * Sends a validated control packet to the Thing Plus actuator.
 * Used for both autonomous logic and browser overrides.
 */
void sendCommand(uint16_t steering, uint16_t throttle) {
  byte packet[6];
  packet[0] = HEADER;
  packet[1] = (steering >> 8) & 0xFF;
  packet[2] = steering & 0xFF;
  packet[3] = (throttle >> 8) & 0xFF;
  packet[4] = throttle & 0xFF;
  packet[5] = packet[1] ^ packet[2] ^ packet[3] ^ packet[4];

  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write(packet, 6);
  Wire.endTransmission();
}

void loop() {
  // --- ROS2 Processing ---
  RCSOFTCHECK(rclc_executor_spin_some(&executor, RCL_MS_TO_NS(10)));

  // --- CV PROCESSING ---
  // [Insert computer vision logic here: lane follow, obstacle detection]

  // --- BROWSER / MANUAL OVERRIDE ---
  // [Future: Handle incoming WebSocket commands from Browser Dashboard]

  // --- ACTUATOR UPDATE ---
  // (Note: Command is already sent in subscription_callback)
}
