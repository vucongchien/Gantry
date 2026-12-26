import init, { WasmEmulator } from "./esp_emu.js";
import { Boards } from "./boards.mjs";

let boards,
  buttons = 0,
  link = true,
  paused = false;
let lastTime,
  pending = 0,
  timer;

async function image(path) {
  const response = await fetch(path);
  if (!response.ok) throw Error(path + " HTTP " + response.status);
  return new Uint8Array(await response.arrayBuffer());
}

function fail(error) {
  clearTimeout(timer);
  postMessage({ error: String(error.message || error) });
}

function pump() {
  if (paused) return;
  try {
    const now = performance.now();
    // Slow hosts slow down virtual time instead of replaying seconds of stale input.
    pending = Math.min(32, pending + now - lastTime);
    lastTime = now;
    const samples = [];
    while (pending >= 2) {
      samples.push(boards.step());
      pending -= 2;
    }
    if (samples.length) {
      const { mask, status, sent, forwarded } = boards;
      postMessage({ samples, mask, status, sent, forwarded });
    }
    timer = setTimeout(pump, Math.max(1, 14 - (performance.now() - now)));
  } catch (error) {
    fail(error);
  }
}

onmessage = ({ data }) => {
  const resume = paused && !data.paused;
  ({ buttons, link, paused } = data);
  if (!boards) return;
  boards.setButtons(buttons);
  boards.link = link;
  if (paused) clearTimeout(timer);
  if (resume) {
    lastTime = performance.now();
    pump();
  }
};

async function boot() {
  const [tx, rx] = await Promise.all([image("./tx.bin"), image("./rx.bin"), init()]);
  boards = new Boards(WasmEmulator, tx, rx);
  boards.setButtons(buttons);
  boards.link = link;
  lastTime = performance.now();
  pump();
}
boot().catch(fail);
