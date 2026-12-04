# DIY ESP32-S3 Wireless Video Doorbell

Offline wireless video doorbell using an **ESP32-S3-WROOM-CAM (N16R8 + OV3660)** and an **ESP32 2.8" Cheap Yellow Display (CYD)** — direct Wi-Fi SoftAP + UDP streaming, no router or cloud needed.

📦 **3D-Printed Camera Enclosure:** [ESP32-S3-WROOM-CAM Compact Enclosure on MakerWorld](https://makerworld.com/en/models/3293024-esp32-s3-wroom-cam-compact-enclosure#profileId-3736717)

![System Overview](docs/wifi_connection.png)

## Hardware

- **Outdoor:** ESP32-S3-WROOM-CAM (N16R8, OV3660) + TTP223 touch switch
- **Indoor:** ESP32 2.8" CYD (2-USB, ST7789) + Active Buzzer

## Wiring

### 1. Outdoor Unit — ESP32-S3 CAM + TTP223 Touch Switch

| ESP32-S3 CAM | TTP223 |
| --- | --- |
| `3V3` | `VCC` |
| `GPIO 21` | `I/O` |
| `GND` | `GND` |

![ESP32-S3 CAM and TTP223 Wiring](docs/cam_s3_cong_tac.png)

### 2. Indoor Unit — CYD (CN1 / P3) + Active Buzzer

| CYD (`CN1` / `P3`) | Active Buzzer |
| --- | --- |
| `GPIO 22` | `+` |
| `GND` | `-` |

![CYD and Active Buzzer Wiring](docs/cyd_han_coi.png)

## Build & Flash (PlatformIO)

Requires [PlatformIO](https://platformio.org/) (CLI or VS Code extension).

```bash
git clone https://github.com/green-mountain-lab/video-doorbell.git
cd video-doorbell
```

**1. Flash Outdoor Camera (`cam_s3`):**
Connect the ESP32-S3 CAM via USB and run:
```bash
pio run -e cam_s3 -t upload
```

**2. Flash Indoor Display (`display_cyd`):**
Connect the ESP32 CYD via USB and run:
```bash
pio run -e display_cyd -t upload
```

Power both boards on — the CYD automatically connects to `DoorbellCam_AP` (`192.168.4.1`) and streams live video. Touching the TTP223 switch triggers the buzzer and a 3-second bell icon on screen.

## Quick Notes

- **Screen blank or inverted colors:** Switch `ST7789_DRIVER` to `ILI9341_2_DRIVER` or toggle `TFT_INVERSION_ON` in `platformio.ini`.
- **Image flipped / active-LOW button:** Adjust `CAM_VFLIP`, `CAM_HMIRROR`, or `DOORBELL_BUTTON_ACTIVE_LEVEL` in `src/cam_s3/camera_pins.h`.
- **Wi-Fi credentials / active-LOW buzzer:** Edit `include/shared_config.h`.
