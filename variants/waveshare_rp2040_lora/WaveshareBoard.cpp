#include "WaveshareBoard.h"

#include <Arduino.h>
#include <Wire.h>

#ifdef ENV_INCLUDE_MAX17048
// Read-only access to the MAX17048 VCELL register. No begin(): the sensor manager owns the chip
// (the Adafruit begin() soft-resets it, so it must happen only once).
static float max17048_read_volts() {
  Wire.beginTransmission(0x36);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return NAN;
  if (Wire.requestFrom((uint8_t)0x36, (uint8_t)2) != 2) return NAN;
  uint16_t raw = (uint16_t)Wire.read() << 8;
  raw |= Wire.read();
  return raw * 78.125e-6f;
}
#endif

void WaveshareBoard::begin() {
  // for future use, sub-classes SHOULD call this from their begin()
  startup_reason = BD_STARTUP_NORMAL;

#ifdef P_LORA_TX_LED
  pinMode(P_LORA_TX_LED, OUTPUT);
#endif

#ifdef PIN_VBAT_READ
  pinMode(PIN_VBAT_READ, INPUT);
#endif

#if defined(PIN_BOARD_SDA) && defined(PIN_BOARD_SCL)
  Wire.setSDA(PIN_BOARD_SDA);
  Wire.setSCL(PIN_BOARD_SCL);
#endif

  Wire.begin();

  delay(10); // give sx1262 some time to power up
}

bool WaveshareBoard::startOTAUpdate(const char *id, char reply[]) {
  return false;
}

uint16_t WaveshareBoard::getBattMilliVolts() {
#ifdef ENV_INCLUDE_MAX17048
  float v = max17048_read_volts();
  if (!isnan(v) && v > 0) return (uint16_t)(v * 1000.0f + 0.5f);
#endif
  // Fallback: external resistor divider on GPIO28 (see WaveshareBoard.h)
#if defined(PIN_VBAT_READ) && defined(ADC_MULTIPLIER)
  analogReadResolution(12);

  uint32_t raw = 0;
  for (int i = 0; i < BATTERY_SAMPLES; i++) {
    raw += analogRead(PIN_VBAT_READ);
  }
  raw = raw / BATTERY_SAMPLES;

  return (ADC_MULTIPLIER * raw) / 4096;
#else
  return 0;
#endif
}
