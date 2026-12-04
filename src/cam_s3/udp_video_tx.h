#pragma once

#include <Arduino.h>
#include <WiFiUdp.h>

/**
 * Streams QVGA JPEG frames directly over UDP to the CYD display once it
 * announces itself via UDP "HELLO" on UDP_VIDEO_PORT.
 */
class UdpVideoTx {
 public:
  void begin();
  bool step();

 private:
  void pollHello();

  WiFiUDP udp_;
  IPAddress clientIp_;
  uint16_t clientPort_ = 0;
  bool hasClient_ = false;
  uint32_t lastHelloMs_ = 0;
  uint16_t frameId_ = 0;
};
