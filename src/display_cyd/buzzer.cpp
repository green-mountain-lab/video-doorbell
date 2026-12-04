#include "buzzer.h"

#include "shared_config.h"

void ActiveBuzzer::begin(uint8_t pin, uint8_t activeLevel) {
  pin_ = pin;
  activeLevel_ = activeLevel;

  // Write inactive level before configuring OUTPUT to avoid a boot beep.
  digitalWrite(pin_, activeLevel_ == HIGH ? LOW : HIGH);
  pinMode(pin_, OUTPUT);
  state_ = State::IDLE;
  remainingCycles_ = 0;
}

void ActiveBuzzer::trigger() {
  remainingCycles_ = BUZZER_CYCLES;
  state_ = State::BEEP1;
  stateEnteredMs_ = millis();
  setOutput(true);
}

void ActiveBuzzer::stop() {
  setOutput(false);
  state_ = State::IDLE;
  remainingCycles_ = 0;
}

void ActiveBuzzer::update() {
  if (state_ == State::IDLE) {
    return;
  }

  uint32_t now = millis();
  uint32_t elapsed = now - stateEnteredMs_;

  switch (state_) {
    case State::BEEP1:
      if (elapsed >= BEEP_ON_MS) {
        setOutput(false);
        state_ = State::SHORT_GAP;
        stateEnteredMs_ = now;
      }
      break;

    case State::SHORT_GAP:
      if (elapsed >= BEEP_SHORT_GAP_MS) {
        setOutput(true);
        state_ = State::BEEP2;
        stateEnteredMs_ = now;
      }
      break;

    case State::BEEP2:
      if (elapsed >= BEEP_ON_MS) {
        setOutput(false);
        if (remainingCycles_ > 1) {
          remainingCycles_--;
          state_ = State::CYCLE_PAUSE;
          stateEnteredMs_ = now;
        } else {
          remainingCycles_ = 0;
          state_ = State::IDLE;
        }
      }
      break;

    case State::CYCLE_PAUSE:
      if (elapsed >= BEEP_CYCLE_PAUSE_MS) {
        setOutput(true);
        state_ = State::BEEP1;
        stateEnteredMs_ = now;
      }
      break;

    case State::IDLE:
    default:
      break;
  }
}

void ActiveBuzzer::setOutput(bool on) {
  uint8_t level = on ? activeLevel_ : (activeLevel_ == HIGH ? LOW : HIGH);
  digitalWrite(pin_, level);
}
