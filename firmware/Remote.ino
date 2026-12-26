#include <Arduino.h>
#include "Control.h"
#ifndef GANTRY_WEB
#include "Radio.h"
#endif
using namespace gantry;

constexpr uint8_t BUTTON_PINS[] = {4,5,6,7,15,16};
Transmitter transmitter;
uint32_t bootId = 0;

void setup() {
  Serial.begin(115200);
  for (auto pin : BUTTON_PINS) pinMode(pin, INPUT_PULLUP);
#ifndef GANTRY_WEB
  if (!beginLink(true)) linkError();
  bootId = esp_random();
#endif
  Serial.println("TX | FL FR RL RR BL BR | 1=pressed");
}

void loop() {
  const uint32_t now = millis();
  uint8_t raw = 0;
  for (int i = 0; i < 6; ++i)
    if (digitalRead(BUTTON_PINS[i]) == LOW) raw |= 1 << i;
  Frame f;
  const uint8_t previous = transmitter.mask();
  if (transmitter.poll(raw, now, bootId, f)) {
#ifndef GANTRY_WEB
    if (esp_now_send(RX_MAC, f.bytes, sizeof(f)) != ESP_OK)
      Serial.println("TX queue error");
#endif
    const uint8_t mask = transmitter.mask();
    if (mask != previous) {
      Serial.printf("FL=%d FR=%d RL=%d RR=%d BL=%d BR=%d | mask=%d\n",
        mask&1, (mask>>1)&1, (mask>>2)&1, (mask>>3)&1,
        (mask>>4)&1, (mask>>5)&1, mask);
    }
  }
  delay(2);
}
