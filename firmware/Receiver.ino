#include <Arduino.h>
#include "Control.h"
#ifdef GANTRY_WEB
#include "Mock.h"
#else
#include "Radio.h"
#endif
using namespace gantry;

constexpr uint8_t LEDS[] = {4,5,6,7};  // FL, FR, RL, RR
Receiver receiver;

#ifndef GANTRY_WEB
struct Sample { Frame frame; uint32_t at; };
QueueHandle_t inbox;
void onFrame(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (!info || !info->src_addr || !info->des_addr || !data || len != sizeof(Frame) ||
      memcmp(info->src_addr, TX_MAC, 6) || memcmp(info->des_addr, RX_MAC, 6)) return;
  Sample s;
  s.at = millis();
  memcpy(s.frame.bytes, data, sizeof(Frame));
  xQueueOverwrite(inbox, &s);
}
#endif

void setup() {
  for (auto pin : LEDS) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
  Serial.begin(115200);
#ifdef GANTRY_WEB
  Serial.println("Mock only. Enter 0 to arm, 1..63 to hold, 0 to release, x to lose link.");
#else
  inbox = xQueueCreate(1, sizeof(Sample));
  if (!inbox || !beginLink(false) || esp_now_register_recv_cb(onFrame) != ESP_OK)
    linkError();
#endif
}

void loop() {
#ifdef GANTRY_WEB
  simulate(receiver);
#else
  Sample s;
  if (xQueueReceive(inbox, &s, 0) == pdTRUE)
    receiver.accept(s.frame.bytes, sizeof(Frame), s.at, millis());
#endif
  receiver.tick(millis());
  Motion m = receiver.motion();
  int status = receiver.enabled() ? 2 : (receiver.connected() ? 1 : 0);
  int current = status*9 + m.front*3 + m.rear;
  static int last = -1;
  if (last != current) {
    for (auto pin : LEDS) digitalWrite(pin, LOW);
    if (m.front != STOP) digitalWrite(LEDS[m.front == LEFT ? 0 : 1], HIGH);
    if (m.rear != STOP) digitalWrite(LEDS[m.rear == LEFT ? 2 : 3], HIGH);
    const char *names[] = {"STOP", "LEFT", "RIGHT"};
    Serial.printf("%s | FRONT=%s REAR=%s\n",
      status == 2 ? "READY" : status == 1 ? "RELEASE ALL" : "NO LINK",
      names[m.front], names[m.rear]);
    last = current;
  }
  delay(2);
}
