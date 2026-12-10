#pragma once

#include <Arduino.h>

#ifndef HALL_ADC_PIN
#define HALL_ADC_PIN 0
#endif
#ifndef HALL_BASELINE_SAMPLES
#define HALL_BASELINE_SAMPLES 200
#endif
#ifndef HALL_SAMPLE_INTERVAL_MS
#define HALL_SAMPLE_INTERVAL_MS 40
#endif
#ifndef HALL_OCCUPIED_DELTA
#define HALL_OCCUPIED_DELTA 400
#endif
#ifndef HALL_FREE_DELTA
#define HALL_FREE_DELTA 150
#endif
#ifndef HALL_DEBOUNCE_MS
#define HALL_DEBOUNCE_MS 400
#endif

// Lee un sensor Hall analógico 49E conectado directamente a un pin ADC.
// La ocupación se detecta por la desviación absoluta respecto al baseline
// calibrado al arrancar, sin importar el signo del campo magnético.
class HallSensor {
 public:
  void begin();
  void update();
  void recalibrate();

  int raw() const { return raw_; }
  int baseline() const { return baseline_; }
  int delta() const { return raw_ - baseline_; }
  bool occupied() const { return occupied_; }
  bool calibrated() const { return calibrated_; }

 private:
  int readAverage(uint8_t samples) const;

  int raw_ = 0;
  int baseline_ = 0;
  bool occupied_ = false;
  bool calibrated_ = false;
  int candidateState_ = -1;  // -1 sin candidato, 0 libre, 1 ocupado
  uint32_t candidateSince_ = 0;
  uint32_t lastSample_ = 0;
};
