#pragma once

#include <Arduino.h>

/**
 * Non-blocking active buzzer controller.
 * Plays BUZZER_CYCLES bursts of "bip bip" then stops automatically.
 */
class ActiveBuzzer {
 public:
  void begin(uint8_t pin, uint8_t activeLevel);
  void trigger();
  void update();
  void stop();

 private:
  enum class State {
    IDLE,
    BEEP1,
    SHORT_GAP,
    BEEP2,
    CYCLE_PAUSE
  };

  void setOutput(bool on);

  uint8_t pin_ = 22;
  uint8_t activeLevel_ = HIGH;
  State state_ = State::IDLE;
  uint8_t remainingCycles_ = 0;
  uint32_t stateEnteredMs_ = 0;
};
