#pragma once

#include <Arduino.h>
#include <WiFiUdp.h>

/**
 * Monitors the BOOT button with debounce + cooldown and sends a short
 * non-blocking UDP broadcast burst "RING:<eventId>" on each press.
 */
class DoorbellTx {
 public:
  void begin(uint8_t buttonPin, uint8_t activeLevel);
  void update();

 private:
  void sendRingPacket();

  WiFiUDP udp_;
  IPAddress broadcastIp_;
  uint8_t buttonPin_ = 21;
  uint8_t activeLevel_ = HIGH;

  bool lastRawPressed_ = false;
  bool debouncedPressed_ = false;
  uint32_t lastDebounceChangeMs_ = 0;
  uint32_t lastTriggerMs_ = 0;

  uint32_t eventId_ = 0;
  uint8_t burstRemaining_ = 0;
  uint32_t lastBurstSentMs_ = 0;
};
