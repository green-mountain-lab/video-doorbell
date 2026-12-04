#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdlib.h>
#include <string.h>

#include "bell_icon.h"
#include "buzzer.h"
#include "shared_config.h"
#include "video_display.h"

namespace {

ActiveBuzzer g_buzzer;
VideoDisplay g_videoDisplay;

volatile bool g_bellActive = false;
volatile uint32_t g_bellExpireMs = 0;

uint8_t g_videoPktBuf[sizeof(UdpVideoHeader) + UDP_CHUNK_PAYLOAD_MAX + 16];

void networkBellTask(void* /*pvParameters*/) {
  WiFiUDP videoUdp;
  WiFiUDP bellUdp;
  IPAddress camIp;
  camIp.fromString(CAM_HOST_IP);

  bool udpStarted = false;
  uint32_t lastReconnectAttemptMs = 0;
  uint32_t lastHelloMs = 0;
  uint32_t lastEventId = 0;
  uint32_t lastRingMs = 0;
  char bellBuf[64];

  while (true) {
    uint32_t now = millis();
    bool wifiOk = (WiFi.status() == WL_CONNECTED);

    if (!wifiOk) {
      if (udpStarted) {
        videoUdp.stop();
        bellUdp.stop();
        udpStarted = false;
      }
      if ((now - lastReconnectAttemptMs) >= 5000) {
        lastReconnectAttemptMs = now;
        Serial.println("[WIFI] Reconnecting to DoorbellCam_AP...");
        WiFi.reconnect();
      }
    } else {
      if (!udpStarted) {
        bool vOk = videoUdp.begin(UDP_VIDEO_PORT);
        bool bOk = bellUdp.begin(UDP_DOORBELL_PORT);
        if (vOk && bOk) {
          udpStarted = true;
          lastHelloMs = 0;  // Send HELLO immediately
          Serial.printf("[UDP] Video:%u & Bell:%u ready (IP=%s)\n",
                        UDP_VIDEO_PORT, UDP_DOORBELL_PORT,
                        WiFi.localIP().toString().c_str());
        } else {
          videoUdp.stop();
          bellUdp.stop();
        }
      }

      if (udpStarted) {
        if (lastHelloMs == 0 || (now - lastHelloMs) >= UDP_HELLO_INTERVAL_MS) {
          lastHelloMs = now;
          videoUdp.beginPacket(camIp, UDP_VIDEO_PORT);
          videoUdp.write(reinterpret_cast<const uint8_t*>(UDP_HELLO_MSG),
                         strlen(UDP_HELLO_MSG));
          videoUdp.endPacket();
        }

        // 1) Handle doorbell ring events immediately
        int bellSize = bellUdp.parsePacket();
        while (bellSize > 0) {
          int len = bellUdp.read(bellBuf, sizeof(bellBuf) - 1);
          if (len > 0) {
            bellBuf[len] = '\0';
            size_t prefixLen = strlen(UDP_RING_PREFIX);
            if (strncmp(bellBuf, UDP_RING_PREFIX, prefixLen) == 0) {
              uint32_t eventId =
                  static_cast<uint32_t>(strtoul(bellBuf + prefixLen, nullptr, 10));
              bool isNewEvent =
                  (eventId > 0) &&
                  (eventId != lastEventId ||
                   (eventId == 1 && (now - lastRingMs) > 1500));

              if (isNewEvent) {
                lastEventId = eventId;
                lastRingMs = now;
                g_bellExpireMs = now + BELL_DISPLAY_DURATION_MS;
                g_bellActive = true;
                g_buzzer.trigger();
                Serial.printf("[DOORBELL] Ring #%lu received -> 3s icon + 2x bip-bip\n",
                              static_cast<unsigned long>(eventId));
              }
            }
          }
          bellSize = bellUdp.parsePacket();
        }

        // 2) Drain queued UDP video chunks (capped per pass to keep Core 0 WDT happy)
        int processed = 0;
        int pktSize = videoUdp.parsePacket();
        while (pktSize > 0 && processed < 16) {
          int rd = videoUdp.read(g_videoPktBuf, sizeof(g_videoPktBuf));
          if (rd > 0) {
            g_videoDisplay.onUdpVideoPacket(g_videoPktBuf,
                                            static_cast<size_t>(rd));
          }
          processed++;
          pktSize = videoUdp.parsePacket();
        }
      }
    }

    if (g_bellActive && static_cast<int32_t>(now - g_bellExpireMs) >= 0) {
      g_bellActive = false;
      Serial.println("[DOORBELL] 3s bell icon timeout");
    }

    g_buzzer.update();
    vTaskDelay(pdMS_TO_TICKS(1));
  }
}

}  // namespace

bool isBellOverlayActive() {
  if (!g_bellActive) {
    return false;
  }
  return static_cast<int32_t>(millis() - g_bellExpireMs) < 0;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== Doorbell Indoor Display (ESP32 CYD 2.8\" UDP) ===");

  g_buzzer.begin(BUZZER_PIN, BUZZER_ACTIVE_LEVEL);
  initBellIcon();
  g_videoDisplay.begin();

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  esp_wifi_set_ps(WIFI_PS_NONE);
  WiFi.begin(WIFI_AP_SSID, WIFI_AP_PASS);

  xTaskCreatePinnedToCore(networkBellTask, "net_bell", 6144, nullptr, 2,
                          nullptr, 0);
}

void loop() {
  g_videoDisplay.renderLoopStep(WiFi.status() == WL_CONNECTED);
}
