"use strict";

// Local file mode. Provide the same 2 ms output samples as the board worker.
class GantryRuntime {
  static boards = false;
  static module;

  constructor(update) {
    if (!GantryRuntime.module) {
      const source = document.getElementById("firmware").textContent;
      const bytes = Uint8Array.from(atob(source), (c) => c.charCodeAt(0));
      GantryRuntime.module = new WebAssembly.Module(bytes);
    }
    this.fw = new WebAssembly.Instance(GantryRuntime.module).exports;
    this.update = update;
    this.time = Math.floor(performance.now());
    this.input = { buttons: 0, link: true, paused: false };
    this.fw.sample(this.time, 0, true);
    this.frame = requestAnimationFrame(this.animate);
  }

  setInputs(input) {
    this.advance();
    this.input = input;
  }

  advance() {
    const now = Math.floor(performance.now());
    if (this.input.paused || now - this.time >= 250) this.time = now - 2;
    const samples = [];
    const { fw, input } = this;
    while (this.time + 2 <= now) {
      this.time += 2;
      fw.sample(this.time, input.buttons, input.link);
      samples.push(fw.front() | (fw.rear() << 2));
    }
    if (samples.length) this.update({ samples, mask: fw.txMask(), status: fw.status() });
  }

  animate = () => {
    this.advance();
    this.frame = requestAnimationFrame(this.animate);
  };

  close() {
    cancelAnimationFrame(this.frame);
  }
}
