#pragma once

// Standard ESP32-S3-WROOM-1 N16R8 CAM pinout
#define PWDN_GPIO_NUM  -1
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM  15
#define SIOD_GPIO_NUM  4
#define SIOC_GPIO_NUM  5

#define Y9_GPIO_NUM    16
#define Y8_GPIO_NUM    17
#define Y7_GPIO_NUM    18
#define Y6_GPIO_NUM    12
#define Y5_GPIO_NUM    10
#define Y4_GPIO_NUM    8
#define Y3_GPIO_NUM    9
#define Y2_GPIO_NUM    11

#define VSYNC_GPIO_NUM 6
#define HREF_GPIO_NUM  7
#define PCLK_GPIO_NUM  13

// Doorbell touch switch on GPIO 21 (HIGH for standard TTP223 touch module; set LOW if active-LOW)
constexpr uint8_t DOORBELL_BUTTON_PIN = 21;
constexpr uint8_t DOORBELL_BUTTON_ACTIVE_LEVEL = HIGH;

// OV3660 orientation adjustments (adjust if image is upside-down or mirrored)
constexpr int CAM_VFLIP = 0;
constexpr int CAM_HMIRROR = 0;
