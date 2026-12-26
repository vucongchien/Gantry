#pragma once
#include <stdint.h>
#include <stddef.h>

namespace gantry {
constexpr uint32_t DEBOUNCE_MS = 20, PERIOD_MS = 50, TIMEOUT_MS = 250;
constexpr uint8_t BTN_FL = 1, BTN_FR = 2, BTN_RL = 4, BTN_RR = 8, BTN_BL = 16, BTN_BR = 32;
enum Direction { STOP, LEFT, RIGHT };
struct Motion { Direction front, rear; };
inline Direction resolve(bool left, bool right) {
  if (left == right) return STOP;
  return left ? LEFT : RIGHT;
}
inline Motion decode(uint8_t m) {
  if (m > 63) return {STOP, STOP};
  return {resolve(m & (BTN_FL | BTN_BL), m & (BTN_FR | BTN_BR)),
          resolve(m & (BTN_RL | BTN_BL), m & (BTN_RR | BTN_BR))};
}

// Every input has its own debounce timer. Never transmit a fictitious
// neutral sample while a key is held during startup.
class Buttons {
  uint8_t candidate = 0, stable = 0, ready = 0;
  uint32_t changed[6] = {};
  bool first = true;
 public:
  bool sample(uint8_t raw, uint32_t now, uint8_t &mask) {
    for (int i = 0; i < 6; ++i) {
      const uint8_t bit = 1 << i;
      if (first || ((candidate ^ raw) & bit)) {
        changed[i] = now;
      } else if (now - changed[i] >= DEBOUNCE_MS) {
        stable = (stable & ~bit) | (raw & bit);
        ready |= bit;
      }
    }
    first = false;
    candidate = raw;
    mask = stable;
    return ready == 63;
  }
};

struct Frame { uint8_t bytes[12]; };
inline void put32(uint8_t *p, uint32_t v) {
  for (int i = 0; i < 4; ++i) p[i] = uint8_t(v >> (8*i));
}
inline uint32_t get32(const uint8_t *p) {
  uint32_t v = 0;
  for (int i = 0; i < 4; ++i) v |= uint32_t(p[i]) << (8*i);
  return v;
}
inline uint8_t crc8(const uint8_t *p, size_t n) {
  uint8_t c = 0;
  while (n--) {
    c ^= *p++;
    for (int i = 0; i < 8; ++i) c = (c << 1) ^ ((c & 128) ? 0x07 : 0);
  }
  return c;
}
inline Frame encode(uint32_t session, uint32_t seq, uint8_t mask) {
  Frame f = {{0x47, 1, mask}};
  put32(f.bytes + 3, session);
  put32(f.bytes + 7, seq);
  f.bytes[11] = crc8(f.bytes, 11);
  return f;
}

// The physical remote and the offline demo share the same send schedule.
class Transmitter {
  Buttons buttons;
  uint8_t previous = 255;
  uint32_t sentAt = 0, sequenceNo = 0;

 public:
  bool poll(uint8_t raw, uint32_t now, uint32_t session, Frame &frame) {
    uint8_t mask;
    if (!buttons.sample(raw, now, mask)) return false;
    if (mask == previous && now - sentAt < PERIOD_MS) return false;
    frame = encode(session, sequenceNo++, mask);
    previous = mask;
    sentAt = now;
    return true;
  }

  uint8_t mask() const { return previous; }
};

class Receiver {
  bool seen = false, live = false, armed = false;
  uint32_t session = 0, seq = 0, last = 0;
  Motion state = {STOP, STOP};
 public:
  void tick(uint32_t now) {
    if (live && now - last >= TIMEOUT_MS) {
      live = armed = false;
      state = {STOP, STOP};
    }
  }
  bool accept(const uint8_t *p, size_t n, uint32_t at, uint32_t now) {
    tick(now);
    if (!p || n != sizeof(Frame) || now - at >= TIMEOUT_MS ||
        p[0] != 0x47 || p[1] != 1 || p[2] > 63 ||
        p[11] != crc8(p, 11)) return false;
    const uint32_t incoming = get32(p + 3), number = get32(p + 7);
    if (seen && incoming == session) {
      const uint32_t delta = number - seq;
      if (!delta || delta >= 0x80000000u) return false;
    } else {
      armed = false;
    }
    session = incoming;
    seq = number;
    last = at;
    live = seen = true;
    if (p[2] == 0) armed = true;
    state = armed ? decode(p[2]) : Motion{STOP, STOP};
    return true;
  }
  Motion motion() const { return state; }
  bool connected() const { return live; }
  bool enabled() const { return armed; }
};
} // namespace gantry
