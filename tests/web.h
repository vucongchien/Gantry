#pragma once
#include "Arduino.h"
#define GANTRY_WEB
namespace remote {
#include "../firmware/Remote.ino"
}
namespace robot {
#include "../firmware/Receiver.ino"
}
#undef GANTRY_WEB
namespace singleBoard {
#include "../wokwi-web/sketch.ino"
}

static void webTest() {
  int pins[] = {4,5,6,7,15,16};
  for (int p : pins) input[p] = HIGH;
  remote::setup();
  robot::setup();
  singleBoard::setup();
  for (int p = 39; p <= 42; ++p) assert(modeRx[p] == OUTPUT);
  for (int p : pins) assert(modeTx[p] == INPUT_PULLUP);
  for (int p = 4; p <= 7; ++p) assert(modeRx[p] == OUTPUT);
  for (int mask = 0; mask < 64; ++mask) {
    for (int bit = 0; bit < 6; ++bit)
      input[pins[bit]] = (mask & (1<<bit)) ? LOW : HIGH;
    remote::loop();
    singleBoard::loop();
    nowMs += 20;
    remote::loop();
    singleBoard::loop();
    const char *printed = strstr(Serial.line, "mask=");
    int value = -1;
    assert(printed && sscanf(printed, "mask=%d", &value) == 1 && value == mask);
    char command[8];
    snprintf(command, sizeof(command), "%d\n", value);
    Serial.in = command;
    robot::loop();
    Serial.in = "";
    for (int step = 0; step < 8; ++step) {
      nowMs += 50;
      robot::loop();
      singleBoard::loop();
      auto m = gantry::decode(mask);
      assert(output[4] == (m.front == gantry::LEFT));
      assert(output[5] == (m.front == gantry::RIGHT));
      assert(output[6] == (m.rear == gantry::LEFT));
      assert(output[7] == (m.rear == gantry::RIGHT));
      for (int led = 0; led < 4; ++led) assert(output[42-led] == output[4+led]);
    }
  }
  Serial.in = "16\r\n"; robot::loop();
  assert(output[4] && output[6]);
  Serial.in = "x\n"; robot::loop();
  nowMs += 249; robot::loop(); assert(output[4] && output[6]);
  ++nowMs; robot::loop(); assert(!output[4] && !output[6]);
  Serial.in = "16\n"; robot::loop(); assert(!output[4] && !output[6]);
  Serial.in = "0\n"; robot::loop();
  Serial.in = "32\n"; robot::loop(); assert(output[5] && output[7]);
  Serial.in = "64\n"; robot::loop();
  nowMs += 250; robot::loop(); assert(!output[5] && !output[7]);
  puts("PASS | Wokwi single board and serial sketches: 64 masks, serial link loss");
}
