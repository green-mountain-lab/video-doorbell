#include "doorbell_tx.h"

#include <stdio.h>

#include "shared_config.h"

void DoorbellTx::begin(uint8_t buttonPin, uint8_t activeLevel) {
  buttonPin_ = buttonPin;
  activeLevel_ = activeLevel;
  pinMode(buttonPin_, activeLevel_ == HIGH ? INPUT_PULLDOWN : INPUT_PULLUP);
  broadcastIp_.fromString(UDP_BROADCAST_IP);
  udp_.begin(UDP_DOORBELL_PORT);

  bool initialPressed = (digitalRead(buttonPin_) == activeLevel_);
  lastRawPressed_ = initialPressed;
  debouncedPressed_ = initialPressed;
  lastDebounceChangeMs_ = millis();
}

void DoorbellTx::update() {
  uint32_t now = millis();
  bool rawPressed = (digitalRead(buttonPin_) == activeLevel_);

  if (rawPressed != lastRawPressed_) {
    lastRawPressed_ = rawPressed;
    lastDebounceChangeMs_ = now;
  }

  if ((now - lastDebounceChangeMs_) >= BUTTON_DEBOUNCE_MS &&
      rawPressed != debouncedPressed_) {
    debouncedPressed_ = rawPressed;

    if (debouncedPressed_ && (now - lastTriggerMs_) >= BUTTON_COOLDOWN_MS) {
      lastTriggerMs_ = now;
      eventId_++;
      burstRemaining_ = UDP_RING_BURST_COUNT;
      Serial.printf("[DOORBELL] Button pressed -> event #%lu\n",
                    static_cast<unsigned long>(eventId_));
      sendRingPacket();
      burstRemaining_--;
      lastBurstSentMs_ = now;
    }
  }

  if (burstRemaining_ > 0 &&
      (now - lastBurstSentMs_) >= UDP_RING_BURST_INTERVAL_MS) {
    sendRingPacket();
    burstRemaining_--;
    lastBurstSentMs_ = now;
  }
}

void DoorbellTx::sendRingPacket() {
  char payload[32];
  int len = snprintf(payload, sizeof(payload), "%s%lu", UDP_RING_PREFIX,
                     static_cast<unsigned long>(eventId_));
  if (len <= 0) {
    return;
  }

  udp_.beginPacket(broadcastIp_, UDP_DOORBELL_PORT);
  udp_.write(reinterpret_cast<const uint8_t*>(payload),
             static_cast<size_t>(len));
  udp_.endPacket();
}
