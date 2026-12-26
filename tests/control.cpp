#include "../firmware/Control.h"
#include <assert.h>
#include <stdio.h>
#include "web.h"
using namespace gantry;

static void expect(Receiver &r, Direction front, Direction rear) {
  assert(r.motion().front == front && r.motion().rear == rear);
}
static bool feed(Receiver &r, uint32_t n, uint8_t mask, uint32_t now, uint32_t id=7) {
  Frame f = encode(id, n, mask);
  return r.accept(f.bytes, sizeof(f), now, now);
}
static void combinations() {
  // Independent oracle: expand both buttons as individual switches.
  const uint8_t inputs[] = {1,2,4,8,5,10};
  const Direction table[] = {STOP, LEFT, RIGHT, STOP};
  for (int bits = 0; bits < 64; ++bits) {
    int expanded = 0;
    for (int i=0; i<6; ++i) if (bits & (1<<i)) expanded |= inputs[i];
    Receiver r;
    assert(feed(r, 0, 0, 0));
    assert(feed(r, 1, bits, 10));
    expect(r, table[expanded&3], table[expanded>>2]);
    for (int i=2; i<=22; ++i) {
      assert(feed(r, i, bits, i*50));
      expect(r, table[expanded&3], table[expanded>>2]);
    }
    assert(feed(r, 23, 0, 1110));
    expect(r, STOP, STOP);
  }
  Receiver r;
  assert(feed(r, 1, 0, 0));
  assert(feed(r, 2, 9, 10)); expect(r, LEFT, RIGHT);
  assert(feed(r, 3, 8, 20)); expect(r, STOP, RIGHT);
  assert(feed(r, 4, 18, 30)); expect(r, STOP, LEFT);
  assert(feed(r, 5, 17, 40)); expect(r, LEFT, LEFT);
  assert(feed(r, 6, 1, 50)); expect(r, LEFT, STOP);
}
static void faults() {
  Receiver r;
  expect(r, STOP, STOP);
  assert(!r.connected());
  assert(feed(r, 10, 16, 0));
  assert(!r.enabled()); expect(r, STOP, STOP);
  assert(feed(r, 11, 0, 1));
  assert(feed(r, 12, 32, 5));
  assert(!feed(r, 12, 1, 100));
  assert(!feed(r, 11, 0, 101));
  Frame f = encode(7, 13, 1);
  assert(!r.accept(nullptr, 12, 200, 200));
  assert(!r.accept(f.bytes, 11, 200, 200));
  assert(!r.accept(f.bytes, 13, 200, 200));
  for (int i=0; i<96; ++i) {
    Frame bad = f;
    bad.bytes[i/8] ^= 1 << (i%8);
    assert(!r.accept(bad.bytes, 12, 220, 220));
  }
  for (int i=0; i<2; ++i) {
    Frame bad = f;
    bad.bytes[i] ^= 1;
    bad.bytes[11] = crc8(bad.bytes, 11);
    assert(!r.accept(bad.bytes, 12, 225, 225));
  }
  for (int m=64;m<=255;++m) assert(!feed(r, 13, m, 230));
  r.tick(254); expect(r, RIGHT, RIGHT);
  r.tick(255); expect(r, STOP, STOP); assert(!r.connected());
  assert(!r.accept(f.bytes, 12, 10, 260));
  assert(feed(r, 13, 32, 300)); expect(r, STOP, STOP);
  assert(feed(r, 14, 0, 305));
  assert(feed(r, 15, 1, 310)); expect(r, LEFT, STOP);
  assert(feed(r, 0, 1, 315, 8)); expect(r, STOP, STOP);
  assert(feed(r, 1, 48, 320, 8)); assert(!r.enabled());
  assert(feed(r, 2, 0, 325, 8)); assert(r.enabled());
  assert(feed(r, 3, 32, 600, 8)); expect(r, STOP, STOP);
}
static void rollover() {
  Receiver r;
  assert(feed(r, 0xffffffff, 0, 0xffffffc0));
  assert(feed(r, 0, 16, 0xfffffff0));
  assert(!feed(r, 0xffffffff, 0, 23));
  r.tick(233); expect(r, LEFT, LEFT);
  r.tick(234); expect(r, STOP, STOP);
}
static void debounce() {
  Buttons b;
  uint8_t m;
  assert(!b.sample(1, 0, m));
  assert(!b.sample(1, 19, m));
  assert(b.sample(1, 20, m) && m==1);
  assert(b.sample(0, 21, m) && m==1);
  assert(b.sample(1, 24, m) && m==1);
  assert(b.sample(5, 26, m) && m==1);
  assert(b.sample(4, 31, m) && m==1);
  assert(b.sample(4, 46, m) && m==5);
  assert(b.sample(4, 51, m) && m==4);
}
static void transmission() {
  Transmitter tx;
  Frame f;
  // Start the heartbeat just before millis() wraps.
  const uint32_t start = 0xffffffd0u;
  assert(!tx.poll(16, start, 42, f));
  assert(!tx.poll(16, start + 19, 42, f));
  assert(tx.poll(16, start + 20, 42, f));
  assert(tx.mask() == 16 && f.bytes[2] == 16);
  assert(get32(f.bytes + 3) == 42 && get32(f.bytes + 7) == 0);
  assert(!tx.poll(16, start + 69, 42, f));
  assert(tx.poll(16, start + 70, 42, f));
  assert(get32(f.bytes + 7) == 1);
  // A release is sent immediately after debounce, ahead of the next heartbeat.
  assert(!tx.poll(0, start + 71, 42, f));
  assert(tx.poll(0, start + 91, 42, f));
  assert(tx.mask() == 0 && f.bytes[2] == 0 && get32(f.bytes + 7) == 2);
}
int main() {
  combinations(); faults(); rollover(); debounce(); transmission();
  puts("PASS | 64 masks, hold/release, debounce, 96 bit flips, invalid frames, timeout, restart, rollover");
  webTest();
  return 0;
}
