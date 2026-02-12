# Build Workarounds & Fixes

This document details the specific workarounds implemented to resolve the `cmake` and dependency issues encountered while building the **XIAO ESP32S3 Vision Hub** with `micro-ROS`.

## 1. System Dependency Workaround (Non-Sudo)

The `micro-ROS` build system requires `ninja` and `colcon` extensions. When `sudo apt install` is not an option, these can be installed directly into the PlatformIO virtual environment.

**Command:**

```bash
~/.platformio/penv/bin/python -m pip install ninja colcon-common-extensions catkin-pkg lark-parser empy==3.3.4
```

> [!NOTE]
> Installing these via `pip` inside the `penv` allows the `micro_ros_platformio` scripts (which run via the same Python environment) to find the tools without needing system-wide installation.

## 2. Micro-ROS Library Patch (Kilted/Rolling Distro)

The standard `micro_ros_platformio` library contains a bug in the `kilted` (rolling) distribution where it attempts to build host-side test fixtures (`rmw_test_fixture`) that depend on MCU-only packages. This results in a `Findrmw.cmake` missing error.

**File:** `.pio/libdeps/seeed_xiao_esp32s3/micro_ros_platformio/microros_utils/library_builder.py`

**Fix:**
Add `rmw_test_fixture` to the `COLCON_IGNORE` list in the `build_dev_environment` method.

```python
# Before
if self.distro in ('rolling', 'kilted'):
    touch_command = 'touch src/ament_cmake_ros/rmw_test_fixture_implementation/COLCON_IGNORE && '

# After (Fix)
if self.distro in ('rolling', 'kilted'):
    touch_command = 'touch src/ament_cmake_ros/rmw_test_fixture_implementation/COLCON_IGNORE && touch src/ament_cmake_ros/rmw_test_fixture/COLCON_IGNORE && '
```

> [!WARNING]
> This patch is local to the `.pio` directory. If you delete the `.pio` folder and rebuild from scratch, you will need to re-apply this fix until the upstream library handles it.

## 3. C++ Compatibility Fixes (`main.cpp`)

Several C++ issues were resolved to ensure compilation on the latest Espressif 32 platform:

| Issue | Resolution |
| :--- | :--- |
| **Ambiguous IPAddress** | Used `agent_ip.fromString(AGENT_IP)` instead of passing the string literal directly. |
| **Deprecated Camera Pins** | Renamed `pin_sscb_sda` to `pin_sccb_sda` and `pin_sscb_scl` to `pin_sccb_scl`. |
| **Missing Declarations** | Added forward declarations for `sendCommand` and `error_loop`. |

---

## 4. Cleaning the Build Environment

If the build is stuck or showing stale errors, run:

```bash
rm -rf .pio/build
rm -rf .pio/libdeps/seeed_xiao_esp32s3/micro_ros_platformio/build
~/.platformio/penv/bin/pio run
```
