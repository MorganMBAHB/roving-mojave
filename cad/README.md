# CAD and Mounting Hardware Documentation

This folder is a placeholder for CAD files (e.g., STL, STEP, DXF) for mounting hardware to secure the electronics on the Arrma Grom Mojave.

## Hardware Dimension Summaries

Based on the documentation in `docs/` and standard specifications:

### 1. SparkFun Thing Plus (ESP32-WROOM-C)

- **Form Factor:** Adafruit Feather compatible
- **Dimensions:** 2.0" x 0.9" (50.8mm x 22.86mm)
- **Mounting Holes:** 4x holes, typically 2.5mm diameter.
- **Key Features for Clearance:**
  - USB-C port on one end.
  - µSD card slot on the bottom/side.
  - JST PH 2-pin connector for battery.
  - Qwiic (JST SH 4-pin) connector for I2C.
- **Reference:** [Board Dimensions PNG](file:///home/michael/.gemini/antigravity/scratch/self-driving-rc-mod/docs/SparkFunThinkPlusC_BoardDimensions.png)

### 2. Seeed Studio XIAO ESP32S3 Sense

- **Dimensions:** 21mm x 17.5mm x 15mm (with camera board)
- **Camera Module:** OV2640, typically mounts on top via ribbon cable or shield.
- **Reference:** [XIAO Series Datasheet](file:///home/michael/.gemini/antigravity/scratch/self-driving-rc-mod/docs/Seeed-Studio-XIAO-Series-SOM-Datasheet.pdf)

### 3. Arrma Grom Mojave (Base Car)

- **Scale:** 1/18
- **Mounting Area:** Limited space under the body shell. Consider piggybacking on the existing ESC/Receiver mount or replacing the battery strap.
- **Reference:** [Exploded View PDF](file:///home/michael/.gemini/antigravity/scratch/self-driving-rc-mod/docs/ARA2304S_EXPLODED_VIEW.pdf)

## Mounting Considerations

- **Vibration:** The RC car experiences high vibration; mounts should be rigid or include dampening.
- **Wiring:** Ensure paths for the 4-pin Qwiic cables and PWM headers are clear.
- **Camera View:** The ESP32-CAM needs a clear forward view, ideally centered and slightly elevated.
- **SD Access:** Ensure the SD card slot on the Thing Plus is accessible without complete disassembly for easy log retrieval.

## Future Plans

- [ ] 3D printable mount for Thing Plus.
- [ ] 3D printable mount for XIAO ESP32S3 (Vision).
- [ ] Cable management clips.
