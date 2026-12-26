import assert from "node:assert/strict";
import { readFileSync as read } from "node:fs";
import { join } from "node:path";
import { pathToFileURL } from "node:url";
import { Boards } from "../CargoDemo/emu/boards.mjs";

const pkg = process.argv[2];
const { WasmEmulator, initSync } = await import(pathToFileURL(join(pkg, "esp_emu.js")));
initSync({ module: read(join(pkg, "esp_emu_bg.wasm")) });
const flash = (role) => read(".build/emu/" + role + "-out/" + role + ".ino.merged.bin");
const boards = new Boards(WasmEmulator, flash("Remote"), flash("Receiver"));
assert(boards.tx.is_xtensa() && boards.rx.is_xtensa());

function run(ms) {
  let pins;
  for (let i = 0; i < ms; i += 2) pins = boards.step();
  return pins;
}
function expect(mask, pins, status = 2, ms = 64) {
  boards.setButtons(mask);
  assert.equal(run(ms), pins, "RX GPIO 4–7, mask " + mask);
  assert.equal(boards.status, status, "RX interlock, mask " + mask);
  assert.equal(boards.mask, mask, "TX GPIO inputs");
}

// Startup with both-left pressed must leave all LEDs off until a release.
expect(16, 0, 1, 400);
assert.equal(boards.tx.num_harts(), 2);
assert.equal(boards.rx.num_harts(), 2);
assert.equal(boards.rx.gpio_state()[2] & 0xf0, 0xf0);
expect(0, 0);
assert(boards.forwarded > 0);
console.log("PASS | 2 ESP32-S3 chips, boot with held buttons, release, RX pins enabled");

// Independent oracle expands both-left/right to the individual switches.
for (let mask = 0; mask < 64; mask++) {
  const bits = (mask & 15) | (mask & 16 ? 5 : 0) | (mask & 32 ? 10 : 0);
  const outputs = [0, 1, 2, 0];
  expect(mask, outputs[bits & 3] | (outputs[bits >> 2] << 2));
}
console.log("PASS | TX GPIO -> Remote.ino -> virtual UART -> Receiver.ino -> RX GPIO, 64 masks");

expect(0, 0);
boards.setButtons(32);
assert.equal(run(14), 0);
assert.equal(run(46), 10);
assert.equal(run(400), 10);
boards.link = false;
const count = boards.forwarded;
assert.equal(run(150), 10);
assert.equal(run(120), 0);
assert.equal(boards.status, 0);
assert.equal(boards.forwarded, count);
assert(boards.sent > count);
boards.link = true;
expect(32, 0, 1, 100);
expect(0, 0);
expect(18, 4);
expect(0, 0);
console.log("PASS | debounce, heartbeat, timeout, reconnect lockout, conflicting buttons");

// Change a frame in transit, after the TX has emitted it. A rejected frame must
// not move the load, even when TX reports a perfectly valid nonzero button mask.
const deliver = boards.line.bind(boards);
let packet;
boards.line = (index, line) => {
  if (index === 0 && line.startsWith("@")) packet = line;
  else deliver(index, line);
};
expect(16, 0);
assert.match(packet, /^@240ac4000110240ac4000111470110[0-9a-f]{18}$/);
deliver(0, packet.replace(/^@24/, "@26")); // Wrong source MAC.
assert.equal(run(14), 0);
deliver(0, packet.replace("470110", "470120")); // Changed mask with stale CRC.
assert.equal(run(14), 0);
deliver(0, packet);
assert.equal(run(14), 5);
console.log("PASS | output stays off until a valid TX frame reaches RX");
