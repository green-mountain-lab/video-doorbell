#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>

#include "shared_config.h"

/**
 * Implemented in main.cpp to report whether the 10-second bell icon overlay
 * should currently be rendered in the top-right corner.
 */
bool isBellOverlayActive();

/**
 * Dual-core triple-buffered UDP video receiver & JPEGDEC renderer.
 * Core 0 pushes UDP packets into onUdpVideoPacket(); Core 1 runs renderLoopStep().
 */
class VideoDisplay {
 public:
  void begin();
  void showStatus(const char* title, const char* subtitle);
  void onUdpVideoPacket(const uint8_t* data, size_t len);
  void renderLoopStep(bool wifiConnected);

 private:
  void drawBellOnStatus();

  TFT_eSPI tft_;
  portMUX_TYPE frameMux_ = portMUX_INITIALIZER_UNLOCKED;

  uint8_t* slotBuf_[3] = {nullptr, nullptr, nullptr};
  size_t slotLen_[3] = {0, 0, 0};
  bool buffersReady_ = false;

  int rxIdx_ = 0;
  int readyIdx_ = 1;
  int drawIdx_ = 2;
  bool hasReadyFrame_ = false;
  volatile uint32_t lastFrameMs_ = 0;

  // Frame assembly state (accessed only on Core 0)
  uint16_t rxFrameId_ = 0;
  uint8_t rxTotalChunks_ = 0;
  uint32_t rxFrameSize_ = 0;
  uint32_t rxMask_ = 0;

  const char* lastTitle_ = nullptr;
  const char* lastSubtitle_ = nullptr;
  bool lastStatusBellDrawn_ = false;
};
