#pragma once
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_random.h>
#include <string.h>

// All profiles drive indicators only. No open fallback on the bench.
#ifdef GANTRY_SIM
constexpr uint8_t TX_MAC[] = {0x24, 0x0a, 0xc4, 0, 1, 0x10};
constexpr uint8_t RX_MAC[] = {0x24, 0x0a, 0xc4, 0, 1, 0x11};
#else
#include "Pairing.h"
#endif
constexpr uint8_t RADIO_CHANNEL = 1;

inline bool beginLink(bool transmitter) {
  if (!WiFi.mode(WIFI_STA) || !WiFi.setSleep(false)) return false;
  uint8_t local[6];
  if (esp_wifi_get_mac(WIFI_IF_STA, local) != ESP_OK) return false;
  Serial.printf("STA %02X:%02X:%02X:%02X:%02X:%02X\n",
                local[0], local[1], local[2], local[3], local[4], local[5]);
  if (memcmp(local, transmitter ? TX_MAC : RX_MAC, 6)) return false;
  if (esp_wifi_set_channel(RADIO_CHANNEL, WIFI_SECOND_CHAN_NONE) != ESP_OK ||
      esp_now_init() != ESP_OK) return false;
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, transmitter ? RX_MAC : TX_MAC, 6);
  peer.channel = RADIO_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
#ifndef GANTRY_SIM
  if (esp_now_set_pmk(PMK) != ESP_OK) return false;
  memcpy(peer.lmk, LMK, 16);
  peer.encrypt = true;
#endif
  return esp_now_add_peer(&peer) == ESP_OK;
}
inline void linkError() {
  for (;;) {
    Serial.println("STOP: check STA MAC, channel and ESP-NOW init");
    delay(2000);
  }
}
