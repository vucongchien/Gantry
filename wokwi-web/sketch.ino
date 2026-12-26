// Gantry  |  https://github.com/vucongchien/Gantry
// Bản Wokwi Web gộp TX và RX trên một ESP32-S3, không dùng sóng ESP-NOW.
// Bấm ▶, thả hết nút rồi giữ Q/W (trước), A/S (sau) hoặc Z/X (cả hai).
// Chân LED 42, 41, 40, 39 chỉ dùng cho sơ đồ một bo này.
#include <Arduino.h>
#include "Control.h"

constexpr uint8_t buttons[] = {4, 5, 6, 7, 15, 16};
constexpr uint8_t leds[] = {42, 41, 40, 39};
gantry::Transmitter tx;
gantry::Receiver rx;

void setup() {
  for (auto pin : buttons) pinMode(pin, INPUT_PULLUP);
  for (auto pin : leds) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
}

void loop() {
  const uint32_t now = millis();
  uint8_t raw = 0;
  for (int i = 0; i < 6; ++i) {
    if (digitalRead(buttons[i]) == LOW) raw |= 1 << i;
  }

  gantry::Frame packet;
  if (tx.poll(raw, now, 1, packet)) {
    rx.accept(packet.bytes, sizeof(packet), now, now);
  }
  rx.tick(now);
  const auto motion = rx.motion();
  digitalWrite(leds[0], motion.front == gantry::LEFT);
  digitalWrite(leds[1], motion.front == gantry::RIGHT);
  digitalWrite(leds[2], motion.rear == gantry::LEFT);
  digitalWrite(leds[3], motion.rear == gantry::RIGHT);
  delay(2);
}
