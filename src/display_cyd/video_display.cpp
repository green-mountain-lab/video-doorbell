#include "video_display.h"

#include <JPEGDEC.h>
#include <freertos/task.h>
#include <new>
#include <string.h>

#include "bell_icon.h"

namespace {

JPEGDEC* g_jpeg = nullptr;
TFT_eSPI* g_tftPtr = nullptr;

int jpegDrawCallback(JPEGDRAW* pDraw) {
  if (g_tftPtr == nullptr || pDraw->y >= g_tftPtr->height()) {
    return 0;
  }

  if (isBellOverlayActive()) {
    int16_t x0 = max<int16_t>(pDraw->x, BELL_ICON_X);
    int16_t y0 = max<int16_t>(pDraw->y, BELL_ICON_Y);
    int16_t x1 = min<int16_t>(pDraw->x + pDraw->iWidth, BELL_ICON_X + BELL_ICON_W);
    int16_t y1 = min<int16_t>(pDraw->y + pDraw->iHeight, BELL_ICON_Y + BELL_ICON_H);

    if (x0 < x1 && y0 < y1) {
      for (int16_t sy = y0; sy < y1; ++sy) {
        uint16_t iconRowOffset = (sy - BELL_ICON_Y) * BELL_ICON_W;
        uint16_t blockRowOffset = (sy - pDraw->y) * pDraw->iWidth;
        for (int16_t sx = x0; sx < x1; ++sx) {
          uint16_t px = bellIconPixelsBE[iconRowOffset + (sx - BELL_ICON_X)];
          if (px != BELL_TRANSPARENT_BE) {
            pDraw->pPixels[blockRowOffset + (sx - pDraw->x)] = px;
          }
        }
      }
    }
  }

  g_tftPtr->pushImage(pDraw->x, pDraw->y, pDraw->iWidth, pDraw->iHeight,
                      pDraw->pPixels);
  return 1;
}

bool isValidJpeg(const uint8_t* buf, size_t len) {
  if (buf == nullptr || len < 128 || buf[0] != 0xFF || buf[1] != 0xD8) {
    return false;
  }
  size_t scanWindow = min<size_t>(len, 16);
  size_t start = len - scanWindow;
  for (size_t i = start; i + 1 < len; ++i) {
    if (buf[i] == 0xFF && buf[i + 1] == 0xD9) {
      return true;
    }
  }
  return false;
}

}  // namespace

void VideoDisplay::begin() {
  g_tftPtr = &tft_;

  tft_.init();
  tft_.setRotation(3);  // 320x240 landscape (flipped 180 deg)
  // Zero-swap mode: JPEGDEC outputs RGB565_BIG_ENDIAN directly for fastest SPI FIFO burst
  tft_.setSwapBytes(false);
  tft_.fillScreen(TFT_BLACK);

#ifdef TFT_BL
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);
#endif

  g_jpeg = new (std::nothrow) JPEGDEC();
  buffersReady_ = (g_jpeg != nullptr);
  for (int i = 0; i < 3; ++i) {
    slotBuf_[i] = new (std::nothrow) uint8_t[UDP_MAX_FRAME_SIZE];
    if (slotBuf_[i] == nullptr) {
      buffersReady_ = false;
    }
  }

  Serial.printf("[SYS] Video buffers ready=%d, free heap=%u bytes\n",
                buffersReady_ ? 1 : 0, ESP.getFreeHeap());

  if (buffersReady_) {
    showStatus("Khoi dong...", WIFI_AP_SSID);
  } else {
    showStatus("Loi bo nho!", "Khong du RAM");
  }
}

void VideoDisplay::drawBellOnStatus() {
  for (uint16_t y = 0; y < BELL_ICON_H; ++y) {
    for (uint16_t x = 0; x < BELL_ICON_W; ++x) {
      uint16_t px = bellIconPixels[y * BELL_ICON_W + x];
      if (px != BELL_TRANSPARENT) {
        tft_.drawPixel(BELL_ICON_X + x, BELL_ICON_Y + y, px);
      }
    }
  }
}

void VideoDisplay::showStatus(const char* title, const char* subtitle) {
  bool bellNow = isBellOverlayActive();
  bool textChanged = (title != lastTitle_ || subtitle != lastSubtitle_);

  if (!textChanged && bellNow == lastStatusBellDrawn_) {
    return;
  }

  lastTitle_ = title;
  lastSubtitle_ = subtitle;

  tft_.fillScreen(0x1082);  // Dark slate background
  tft_.setTextDatum(MC_DATUM);
  tft_.setTextColor(TFT_WHITE, 0x1082);
  tft_.drawString(title, 160, 102, 4);

  if (subtitle != nullptr && subtitle[0] != '\0') {
    tft_.setTextColor(0xBDF7, 0x1082);
    tft_.drawString(subtitle, 160, 138, 2);
  }

  if (bellNow) {
    drawBellOnStatus();
  }
  lastStatusBellDrawn_ = bellNow;
}

void VideoDisplay::onUdpVideoPacket(const uint8_t* data, size_t len) {
  if (!buffersReady_ || data == nullptr || len < sizeof(UdpVideoHeader)) {
    return;
  }

  UdpVideoHeader hdr;
  memcpy(&hdr, data, sizeof(hdr));

  if (hdr.magic != UDP_VIDEO_MAGIC || hdr.totalChunks == 0 ||
      hdr.totalChunks > UDP_MAX_CHUNKS || hdr.chunkIdx >= hdr.totalChunks ||
      hdr.frameSize < 128 || hdr.frameSize > UDP_MAX_FRAME_SIZE) {
    return;
  }

  if (sizeof(UdpVideoHeader) + hdr.payloadLen > len) {
    return;
  }

  size_t offset = static_cast<size_t>(hdr.chunkIdx) * UDP_CHUNK_PAYLOAD_MAX;
  if (offset + hdr.payloadLen > hdr.frameSize) {
    return;
  }

  if (hdr.frameId != rxFrameId_) {
    rxFrameId_ = hdr.frameId;
    rxTotalChunks_ = hdr.totalChunks;
    rxFrameSize_ = hdr.frameSize;
    rxMask_ = 0;
  } else if (hdr.totalChunks != rxTotalChunks_ || hdr.frameSize != rxFrameSize_) {
    return;
  }

  memcpy(slotBuf_[rxIdx_] + offset, data + sizeof(UdpVideoHeader), hdr.payloadLen);
  rxMask_ |= (1UL << hdr.chunkIdx);

  uint32_t completeMask = (1UL << rxTotalChunks_) - 1UL;
  if (rxMask_ == completeMask) {
    if (isValidJpeg(slotBuf_[rxIdx_], rxFrameSize_)) {
      portENTER_CRITICAL(&frameMux_);
      int tmp = readyIdx_;
      readyIdx_ = rxIdx_;
      rxIdx_ = tmp;
      slotLen_[readyIdx_] = rxFrameSize_;
      hasReadyFrame_ = true;
      lastFrameMs_ = millis();
      portEXIT_CRITICAL(&frameMux_);
    }
    rxMask_ = 0;
  }
}

void VideoDisplay::renderLoopStep(bool wifiConnected) {
  if (!buffersReady_) {
    vTaskDelay(pdMS_TO_TICKS(100));
    return;
  }

  if (!wifiConnected) {
    showStatus("Dang ket noi WiFi...", WIFI_AP_SSID);
    vTaskDelay(pdMS_TO_TICKS(50));
    return;
  }

  size_t frameLen = 0;
  bool gotFrame = false;

  portENTER_CRITICAL(&frameMux_);
  if (hasReadyFrame_) {
    int tmp = drawIdx_;
    drawIdx_ = readyIdx_;
    readyIdx_ = tmp;
    frameLen = slotLen_[drawIdx_];
    hasReadyFrame_ = false;
    gotFrame = true;
  }
  portEXIT_CRITICAL(&frameMux_);

  if (gotFrame) {
    lastTitle_ = nullptr;
    lastSubtitle_ = nullptr;

    if (g_jpeg->openRAM(slotBuf_[drawIdx_], static_cast<int>(frameLen),
                       jpegDrawCallback)) {
      g_jpeg->setPixelType(RGB565_BIG_ENDIAN);
      tft_.startWrite();
      g_jpeg->decode(0, 0, 0);
      tft_.endWrite();
      g_jpeg->close();
    }
    return;
  }

  uint32_t lastMs = lastFrameMs_;
  if (lastMs == 0 || (millis() - lastMs) > UDP_VIDEO_TIMEOUT_MS) {
    showStatus("Dang cho Camera...", CAM_HOST_IP);
  }
  vTaskDelay(pdMS_TO_TICKS(1));
}
