#pragma once

#include <Arduino.h>

// WiFi SoftAP (hosted by ESP32-S3 outdoor camera)
constexpr char WIFI_AP_SSID[] = "DoorbellCam_AP";
constexpr char WIFI_AP_PASS[] = "12345678";
constexpr uint8_t WIFI_AP_CHANNEL = 6;
constexpr uint8_t WIFI_AP_MAX_CONN = 4;

// Network endpoints
constexpr char CAM_HOST_IP[] = "192.168.4.1";
constexpr char UDP_BROADCAST_IP[] = "192.168.4.255";
constexpr uint16_t UDP_VIDEO_PORT = 5000;
constexpr uint16_t UDP_DOORBELL_PORT = 5001;

// Direct UDP video protocol
constexpr char UDP_HELLO_MSG[] = "HELLO";
constexpr uint32_t UDP_HELLO_INTERVAL_MS = 1000;
constexpr uint32_t UDP_CLIENT_TIMEOUT_MS = 4000;
constexpr uint32_t UDP_VIDEO_TIMEOUT_MS = 3000;
constexpr uint16_t UDP_VIDEO_MAGIC = 0xCAFE;
constexpr size_t UDP_CHUNK_PAYLOAD_MAX = 1400;
constexpr size_t UDP_MAX_FRAME_SIZE = 20480;
constexpr uint8_t UDP_MAX_CHUNKS = 15;
constexpr uint32_t UDP_CHUNK_PACE_US = 700;

struct __attribute__((packed)) UdpVideoHeader {
  uint16_t magic;        // UDP_VIDEO_MAGIC (0xCAFE)
  uint16_t frameId;      // Wrapping frame sequence number
  uint8_t chunkIdx;      // 0 .. totalChunks - 1
  uint8_t totalChunks;   // 1 .. UDP_MAX_CHUNKS
  uint16_t payloadLen;   // JPEG bytes in this chunk
  uint32_t frameSize;    // Total JPEG frame bytes
};

// Doorbell UDP event protocol
constexpr char UDP_RING_PREFIX[] = "RING:";
constexpr uint8_t UDP_RING_BURST_COUNT = 5;
constexpr uint32_t UDP_RING_BURST_INTERVAL_MS = 50;

// Timing & button debounce
constexpr uint32_t BELL_DISPLAY_DURATION_MS = 3000;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 50;
constexpr uint32_t BUTTON_COOLDOWN_MS = 800;

// Active buzzer configuration on CYD (CN1/P3 header GPIO 22)
constexpr uint8_t BUZZER_PIN = 22;
// Set to LOW for active-LOW buzzer modules
constexpr uint8_t BUZZER_ACTIVE_LEVEL = HIGH;

// 2 "bip bip" bursts (4 beeps total) then stop
constexpr uint8_t BUZZER_CYCLES = 2;
constexpr uint32_t BEEP_ON_MS = 130;
constexpr uint32_t BEEP_SHORT_GAP_MS = 90;
constexpr uint32_t BEEP_CYCLE_PAUSE_MS = 420;
