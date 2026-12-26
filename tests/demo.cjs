// Exercise the shipped bytes directly, without browser, npm dependencies or a server.
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const html = fs.readFileSync(path.join(__dirname, "../CargoDemo/index.html"), "utf8");
const wasm = html.match(/<script id="firmware"[^>]*>([^<]+)<\/script>/)[1];
const binary = new WebAssembly.Module(Buffer.from(wasm, "base64"));
function boot() {
  return new WebAssembly.Instance(binary).exports;
}

function check(fw, mask, front, rear, status = 2) {
  assert.deepEqual([fw.txMask(), fw.front(), fw.rear(), fw.status()], [mask, front, rear, status]);
}

for (let mask = 0; mask < 64; mask++) {
  const fw = boot();
  fw.sample(0, 0, true);
  fw.sample(20, 0, true);
  fw.sample(22, mask, true);
  fw.sample(41, mask, true);
  check(fw, 0, 0, 0);
  // Expand BL/BR into pairs of switches independently of the firmware.
  const switches = (mask & 15) | (mask & 16 ? 5 : 0) | (mask & 32 ? 10 : 0);
  const direction = [0, 1, 2, 0];
  for (let t = 42; t <= 1042; t += 2) {
    fw.sample(t, mask, true);
    check(fw, mask, direction[switches & 3], direction[switches >> 2]);
  }
  fw.sample(1044, 0, true);
  fw.sample(1064, 0, true);
  check(fw, 0, 0, 0);
}

const fw = boot();
fw.sample(0, 32, true);
fw.sample(20, 32, true);
check(fw, 32, 0, 0, 1);
fw.sample(22, 0, true);
fw.sample(42, 0, true);
fw.sample(44, 16, true);
fw.sample(64, 16, true);
check(fw, 16, 1, 1);
fw.sample(114, 16, true); // Last good heartbeat
for (let t = 116; t <= 362; t += 2) fw.sample(t, 16, false);
fw.sample(363, 16, false);
check(fw, 16, 1, 1);
fw.sample(364, 16, false);
check(fw, 16, 0, 0, 0);
fw.sample(414, 16, true);
check(fw, 16, 0, 0, 1);
fw.sample(416, 0, true);
fw.sample(436, 0, true);
check(fw, 0, 0, 0);
fw.sample(438, 32, true);
fw.sample(458, 32, true);
check(fw, 32, 2, 2);
console.log(
  "PASS | CargoDemo WebAssembly: 64 masks, debounce, heartbeat, startup, timeout, release to re-arm",
);
