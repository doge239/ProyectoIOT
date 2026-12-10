#include "hall_sensor.h"

namespace {
constexpr uint8_t kAverageSamples = 16;
constexpr uint8_t kBaselineDelayMs = 2;
constexpr uint32_t kBaselineSettleMs = 300;
}  // namespace

void HallSensor::begin() {
  analogReadResolution(12);
  analogSetPinAttenuation(HALL_ADC_PIN, ADC_11db);
  pinMode(HALL_ADC_PIN, INPUT);
  recalibrate();
}

void HallSensor::recalibrate() {
  delay(kBaselineSettleMs);
  long total = 0;
  for (uint16_t i = 0; i < HALL_BASELINE_SAMPLES; ++i) {
    total += analogRead(HALL_ADC_PIN);
    delay(kBaselineDelayMs);
  }
  baseline_ = static_cast<int>(total / HALL_BASELINE_SAMPLES);
  raw_ = baseline_;
  occupied_ = false;
  candidateState_ = -1;
  calibrated_ = true;
  lastSample_ = millis();
}

int HallSensor::readAverage(uint8_t samples) const {
  long total = 0;
  for (uint8_t i = 0; i < samples; ++i) {
    total += analogRead(HALL_ADC_PIN);
  }
  return static_cast<int>(total / samples);
}

void HallSensor::update() {
  if (!calibrated_) return;

  const uint32_t now = millis();
  if (now - lastSample_ < HALL_SAMPLE_INTERVAL_MS) return;
  lastSample_ = now;

  raw_ = readAverage(kAverageSamples);
  const int delta = abs(raw_ - baseline_);

  bool next = occupied_;
  if (!occupied_ && delta >= HALL_OCCUPIED_DELTA) {
    next = true;
  } else if (occupied_ && delta <= HALL_FREE_DELTA) {
    next = false;
  }

  // Solo cambia de estado cuando la nueva condición se mantiene estable.
  const int target = next ? 1 : 0;
  if (target == (occupied_ ? 1 : 0)) {
    candidateState_ = -1;
    return;
  }
  if (candidateState_ != target) {
    candidateState_ = target;
    candidateSince_ = now;
    return;
  }
  if (now - candidateSince_ >= HALL_DEBOUNCE_MS) {
    occupied_ = next;
    candidateState_ = -1;
  }
}
