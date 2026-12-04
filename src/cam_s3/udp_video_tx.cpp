#include "udp_video_tx.h"

#include <esp_camera.h>
#include <string.h>

#include "shared_config.h"

namespace {

bool isValidJpegFrame(const uint8_t* buf, size_t len) {
  if (buf == nullptr || len < 128 || len > UDP_MAX_FRAME_SIZE ||
      buf[0] != 0xFF || buf[1] != 0xD8) {
    return false;
  }
  size_t scanWindow = (len < 16) ? len : 16;
  size_t start = len - scanWindow;
  for (size_t i = start; i + 1 < len; ++i) {
    if (buf[i] == 0xFF && buf[i + 1] == 0xD9) {
      return true;
    }
  }
  return false;
}

}  // namespace

void UdpVideoTx::begin() {
  udp_.begin(UDP_VIDEO_PORT);
  Serial.printf("[UDP-VID] Listening for CYD HELLO on port %u\n",
                UDP_VIDEO_PORT);
}

void UdpVideoTx::pollHello() {
  char rxBuf[32];
  int packetSize = udp_.parsePacket();
  while (packetSize > 0) {
    int rd = udp_.read(rxBuf, sizeof(rxBuf) - 1);
    if (rd > 0) {
      rxBuf[rd] = '\0';
      if (strncmp(rxBuf, UDP_HELLO_MSG, strlen(UDP_HELLO_MSG)) == 0) {
        IPAddress remoteIp = udp_.remoteIP();
        uint16_t remotePort = udp_.remotePort();
        if (!hasClient_ || remoteIp != clientIp_ || remotePort != clientPort_) {
          Serial.printf("[UDP-VID] CYD client active: %s:%u\n",
                        remoteIp.toString().c_str(), remotePort);
        }
        clientIp_ = remoteIp;
        clientPort_ = remotePort;
        lastHelloMs_ = millis();
        hasClient_ = true;
      }
    }
    packetSize = udp_.parsePacket();
  }
}

bool UdpVideoTx::step() {
  pollHello();

  uint32_t now = millis();
  if (!hasClient_) {
    return false;
  }

  if ((now - lastHelloMs_) > UDP_CLIENT_TIMEOUT_MS) {
    hasClient_ = false;
    Serial.println("[UDP-VID] CYD client timed out, pausing stream");
    return false;
  }

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("[CAM] Frame capture failed");
    return true;
  }

  if (!isValidJpegFrame(fb->buf, fb->len)) {
    esp_camera_fb_return(fb);
    return true;
  }

  uint8_t totalChunks = static_cast<uint8_t>(
      (fb->len + UDP_CHUNK_PAYLOAD_MAX - 1) / UDP_CHUNK_PAYLOAD_MAX);
  if (totalChunks == 0 || totalChunks > UDP_MAX_CHUNKS) {
    esp_camera_fb_return(fb);
    return true;
  }

  frameId_++;
  static uint8_t pktBuf[sizeof(UdpVideoHeader) + UDP_CHUNK_PAYLOAD_MAX];

  for (uint8_t chunkIdx = 0; chunkIdx < totalChunks; ++chunkIdx) {
    size_t offset = static_cast<size_t>(chunkIdx) * UDP_CHUNK_PAYLOAD_MAX;
    size_t remain = fb->len - offset;
    uint16_t chunkLen = static_cast<uint16_t>(
        remain < UDP_CHUNK_PAYLOAD_MAX ? remain : UDP_CHUNK_PAYLOAD_MAX);

    UdpVideoHeader hdr = {};
    hdr.magic = UDP_VIDEO_MAGIC;
    hdr.frameId = frameId_;
    hdr.chunkIdx = chunkIdx;
    hdr.totalChunks = totalChunks;
    hdr.payloadLen = chunkLen;
    hdr.frameSize = static_cast<uint32_t>(fb->len);

    memcpy(pktBuf, &hdr, sizeof(hdr));
    memcpy(pktBuf + sizeof(hdr), fb->buf + offset, chunkLen);

    udp_.beginPacket(clientIp_, clientPort_);
    udp_.write(pktBuf, sizeof(hdr) + chunkLen);
    udp_.endPacket();

    if (chunkIdx + 1 < totalChunks) {
      delayMicroseconds(UDP_CHUNK_PACE_US);
    }
  }

  esp_camera_fb_return(fb);
  return true;
}
