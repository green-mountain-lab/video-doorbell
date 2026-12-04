#include <Arduino.h>
#include <WiFi.h>
#include <esp_camera.h>
#include <esp_wifi.h>

#include "camera_pins.h"
#include "doorbell_tx.h"
#include "shared_config.h"
#include "udp_video_tx.h"

namespace {

DoorbellTx g_doorbellTx;
UdpVideoTx g_udpVideoTx;

bool initCamera() {
  camera_config_t config = {};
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
  config.frame_size = FRAMESIZE_QVGA;  // 320x240 matching CYD native resolution
  config.jpeg_quality = 15;
  config.grab_mode = CAMERA_GRAB_LATEST;

  if (psramFound()) {
    config.fb_count = 3;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    Serial.printf("[SYS] PSRAM detected: %u bytes\n", ESP.getPsramSize());
  } else {
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;
    Serial.println("[SYS] PSRAM not found, falling back to DRAM");
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("[CAM] Init failed with error 0x%x\n", err);
    return false;
  }

  sensor_t* s = esp_camera_sensor_get();
  if (s != nullptr) {
    if (s->set_vflip) s->set_vflip(s, CAM_VFLIP);
    if (s->set_hmirror) s->set_hmirror(s, CAM_HMIRROR);
    if (s->set_exposure_ctrl) s->set_exposure_ctrl(s, 1);
    if (s->set_aec2) s->set_aec2(s, 1);
    if (s->set_gain_ctrl) s->set_gain_ctrl(s, 1);
    if (s->set_ae_level) s->set_ae_level(s, 2);
    if (s->set_gainceiling) s->set_gainceiling(s, GAINCEILING_32X);

    if (s->id.PID == OV3660_PID) {
      if (s->set_brightness) s->set_brightness(s, 2);
      if (s->set_saturation) s->set_saturation(s, -2);
      Serial.println("[CAM] OV3660 sensor detected and tuned");
    } else {
      Serial.printf("[CAM] Sensor PID: 0x%04x\n", s->id.PID);
    }
  }

  return true;
}

void initSoftAP() {
  WiFi.mode(WIFI_AP);
  WiFi.persistent(false);
  esp_wifi_set_ps(WIFI_PS_NONE);

  bool ok = WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS, WIFI_AP_CHANNEL, 0,
                        WIFI_AP_MAX_CONN);
  if (!ok) {
    Serial.println("[WIFI] Failed to start SoftAP");
    return;
  }

  Serial.printf("[WIFI] SoftAP ready: SSID=%s, IP=%s\n", WIFI_AP_SSID,
                WiFi.softAPIP().toString().c_str());
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== Doorbell Outdoor Camera (ESP32-S3 + OV3660 UDP) ===");

  if (!initCamera()) {
    Serial.println("[CAM] Halting due to camera init failure");
    while (true) {
      delay(1000);
    }
  }

  initSoftAP();
  g_udpVideoTx.begin();
  g_doorbellTx.begin(DOORBELL_BUTTON_PIN, DOORBELL_BUTTON_ACTIVE_LEVEL);
}

void loop() {
  g_doorbellTx.update();
  if (g_udpVideoTx.step()) {
    yield();
  } else {
    delay(5);
  }
}
