// Linked only in the ESP-EMU build. Keep the application, ESP-NOW API calls,
// MAC checks, RX callback, FreeRTOS queue, and GPIO handling in the sketches.
// ESP-EMU exposes Ethernet, not a shared radio for ESP-NOW action frames.
#include <Arduino.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "Control.h"

namespace {
constexpr size_t header = 12; // source and destination MAC
constexpr size_t packetSize = header + sizeof(gantry::Frame);
constexpr char hexDigits[] = "0123456789abcdef";
esp_now_recv_cb_t receiverCallback;

void readPackets() {
  static uint8_t packet[packetSize];
  static size_t digits = 0;
  static bool started = false;
  while (Serial.available()) {
    int c = Serial.read();
    if (c == '@') {
      digits = 0;
      started = true;
    } else if (started && c == '\n' && digits == 2 * packetSize) {
      started = false;
      esp_now_recv_info_t info = {};
      info.src_addr = packet;
      info.des_addr = packet + 6;
      receiverCallback(&info, packet + header, sizeof(gantry::Frame));
    } else if (started) {
      const char *digit = c > 0 ? strchr(hexDigits, c) : nullptr;
      if (!digit || digits >= 2 * packetSize) {
        started = false;
        continue;
      }
      const uint8_t value = digit - hexDigits;
      if (digits % 2) packet[digits / 2] |= value;
      else packet[digits / 2] = value << 4;
      ++digits;
    }
  }
}
}

extern "C" esp_err_t __real_esp_now_send(const uint8_t*, const uint8_t*, size_t);
extern "C" esp_err_t __wrap_esp_now_send(const uint8_t *dest, const uint8_t *data, size_t len) {
  esp_err_t result = __real_esp_now_send(dest, data, len);
  if (result != ESP_OK || !dest || len != sizeof(gantry::Frame)) return result;
  uint8_t packet[packetSize];
  if (esp_wifi_get_mac(WIFI_IF_STA, packet) != ESP_OK) return ESP_FAIL;
  memcpy(packet + 6, dest, 6);
  memcpy(packet + header, data, len);
  char line[2 * packetSize + 2];
  line[0] = '@';
  for (size_t i = 0; i < packetSize; ++i) {
    line[1 + 2*i] = hexDigits[packet[i] >> 4];
    line[2 + 2*i] = hexDigits[packet[i] & 15];
  }
  line[sizeof(line)-1] = '\n';
  Serial.write(reinterpret_cast<const uint8_t*>(line), sizeof(line));
  return result;
}

extern "C" esp_err_t __real_esp_now_register_recv_cb(esp_now_recv_cb_t);
extern "C" esp_err_t __wrap_esp_now_register_recv_cb(esp_now_recv_cb_t cb) {
  esp_err_t result = __real_esp_now_register_recv_cb(cb);
  if (result == ESP_OK) {
    receiverCallback = cb;
    Serial.onReceive(readPackets);
  }
  return result;
}
