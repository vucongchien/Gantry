#pragma once
// Minimal GPIO and UART for exercising the web sketches on a host.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
constexpr int OUTPUT = 1, INPUT_PULLUP = 2, LOW = 0, HIGH = 1;
static uint32_t nowMs;
static int input[49], output[49], modeTx[49], modeRx[49];
inline uint32_t millis() { return nowMs; }
inline void delay(unsigned) {}  // virtual time advances in the test
inline void pinMode(int pin, int mode) {
  if (mode == INPUT_PULLUP) modeTx[pin] = mode;
  else modeRx[pin] = mode;
}
inline int digitalRead(int pin) { return input[pin]; }
inline void digitalWrite(int pin, int value) { output[pin] = value; }
struct Port {
  const char *in = "";
  char line[128] = {};
  void begin(int) {}
  void println(const char *s) { snprintf(line, sizeof(line), "%s", s); }
  void printf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
  }
  int available() { return *in != 0; }
  int read() { return *in++; }
};
static Port Serial;
