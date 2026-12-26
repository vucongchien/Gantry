"use strict";

// run_emu.py serves this adapter instead of the offline runtime.js.
class GantryRuntime {
  static boards = true;

  constructor(update, fail) {
    this.worker = new Worker("./worker.mjs", { type: "module" });
    this.worker.onerror = (event) => fail(event.message || "Không tải được bộ giả lập ESP32-S3.");
    this.worker.onmessage = ({ data }) => {
      if (data.error) fail(data.error);
      else update(data);
    };
  }

  setInputs(input) {
    this.worker.postMessage(input);
  }

  close() {
    this.worker.onmessage = this.worker.onerror = null;
    this.worker.terminate();
  }
}
