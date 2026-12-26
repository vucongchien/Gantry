#pragma once
#include "Control.h"
// Web-only serial test fixture. Never compiled into radio firmware.
inline void simulate(gantry::Receiver &rx) {
  static uint32_t seq = 0, sent = 0;
  static bool repeat = false, invalid = false;
  static int value = 0, digits = 0;
  static uint8_t mask = 0;
  bool fresh = false;
  for (int i = 0; i < 16 && Serial.available(); ++i) {
    int ch = Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') {
      repeat = !invalid && digits && value <= 63;
      if (repeat) { mask = value; fresh = true; }
      else Serial.println("Mock TX off");
      invalid = false;
      value = digits = 0;
      break;
    }
    if (ch < '0' || ch > '9' || digits >= 2) invalid = true;
    else { value = value*10 + ch - '0'; ++digits; }
  }
  const uint32_t now = millis();
  if (repeat && (fresh || now - sent >= gantry::PERIOD_MS)) {
    const auto f = gantry::encode(1, seq++, mask);
    rx.accept(f.bytes, sizeof(f), now, now);
    sent = now;
  }
}
