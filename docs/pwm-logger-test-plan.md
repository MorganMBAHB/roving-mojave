# Test Plan: PWM Logger

This plan details the step-by-step process to verify the functionality of the `pwm-logger` project using PlatformIO and manual hardware checks.

## Phase 1: Environment & Hardware Prep

### 1.1 SD Card Preparation

- **Format:** Ensure your micro-SD card is formatted to **FAT32** or **exFAT** (FAT32 is most reliable for ESP32).
- **Insert:** Slide the card into the slot on the bottom of the SparkFun Thing Plus.

### 1.2 Physical Connection

- Verify wiring according to the [Wiring-Guide.md](file:///home/michael/.gemini/antigravity/scratch/self-driving-rc-mod/docs/Wiring-Guide.md).
- Ensure the RC Receiver is powered (either by the car battery via the ESC or by a separate 5V source).
- **DANGER:** Double-check that you have used voltage dividers if your receiver signal is 5V.

---

## Phase 2: Software Deployment (PlatformIO)

### 2.1 Build & Upload

1. Open the project folder in VS Code: `/pwm-logger`.
2. Click the **PlatformIO: Build** icon (Checkmark) in the bottom status bar.
    - *Expected Result:* Console shows `[SUCCESS]`.
3. Connect the SparkFun Thing Plus to your computer via USB-C.
4. Click the **PlatformIO: Upload** icon (Right Arrow).
    - *Expected Result:* Console shows `[SUCCESS]` and `Leaving... Hard resetting via RTS pin...`.

---

## Phase 3: Live Verification (Serial Monitor)

### 3.1 Initial Boot Check

1. Click the **PlatformIO: Serial Monitor** icon (Plug) or use the shortcut `Ctrl+Alt+M`.
2. Observe the output at **115200 baud**.
    - *Success Criteria:*
        - [ ] "PWM Logger Initializing..." appears.
        - [ ] "SD Card initialized." appears.
        - [ ] "Logging started to: /pwm_log.csv" appears.

### 3.2 Signal Test

1. Turn on your RC Transmitter.
2. Move the steering wheel and throttle trigger.
3. Observe the Serial Monitor values (e.g., `T: 1510 us (0.02) | S: 1495 us (-0.01)`).
    - *Success Criteria:*
        - [ ] Pulse width values change when you move the controls.
        - [ ] Values are roughly **1500us** at neutral.
        - [ ] Normalized values (in parentheses) are between **-1.0** and **1.0**.

---

## Phase 4: Data Integrity (SD Card Retrieval)

### 4.1 Log File Check

1. Power down the car and disconnect the USB-C cable from the SparkFun Thing Plus.
2. Remove the micro-SD card and insert it into your computer.
3. Open `pwm_log.csv` in a text editor or Excel/Google Sheets.
    - *Success Criteria:*
        - [ ] File contains a header row.
        - [ ] Timestamp column shows increasing millisecond values.
        - [ ] Throttle and Steering columns contain the measured pulse widths.
        - [ ] There are no corrupted lines or missing data points.

---

## Phase 5: Calibration (Advanced)

### 5.1 Defining Limits

- Note the pulse widths at:
  - **Full Throttle Forward:** ________ us
  - **Full Brake/Reverse:** ________ us
  - **Full Left Steering:** ________ us
  - **Full Right Steering:** ________ us
- Update the `translateToSpeed` and `translateToTurningRadius` functions in `src/main.cpp` if your specific hardware range differs significantly from the default 1000-2000us.
