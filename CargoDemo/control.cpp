#include "../firmware/Control.h"

// Offline mode uses a fixed boot ID and delivers frames without radio delay.
namespace {
gantry::Transmitter transmitter;
gantry::Receiver receiver;
}

extern "C" {
void sample(uint32_t now, uint32_t raw, int link) {
  gantry::Frame frame;
  if (transmitter.poll(raw & 63, now, 1, frame) && link)
    receiver.accept(frame.bytes, sizeof(frame), now, now);
  receiver.tick(now);
}

int txMask() { return transmitter.mask(); }
int status() { return receiver.enabled() ? 2 : receiver.connected() ? 1 : 0; }
int front() { return receiver.motion().front; }
int rear() { return receiver.motion().rear; }
}
