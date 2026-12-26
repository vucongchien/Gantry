// One pair per page. Node integration tests use the exact same CPU and pad path.
const inputs = [4, 5, 6, 7, 15, 16];
const uart = new TextEncoder();

function chip(Emulator, flash, lastByte) {
  const cpu = new Emulator("esp32s3");
  cpu.load_default_rom();
  cpu.load_firmware(flash);
  cpu.set_base_mac(Uint8Array.of(0x24, 0x0a, 0xc4, 0, 1, lastByte));
  return cpu;
}

export class Boards {
  constructor(Emulator, txImage, rxImage) {
    this.tx = chip(Emulator, txImage, 0x10);
    this.rx = chip(Emulator, rxImage, 0x11);
    this.link = true;
    this.mask = 255;
    this.status = 0;
    this.sent = this.forwarded = 0;
    this.pending = ["", ""];
    this.setButtons(0);
  }

  setButtons(raw) {
    inputs.forEach((pin, bit) => this.tx.gpio_set_input(pin, !(raw & (1 << bit))));
  }

  line(index, text) {
    if (text.startsWith("STOP:") || text.includes("Guru Meditation")) throw Error(text);
    if (index === 0) {
      if (/^@[0-9a-f]{48}$/.test(text)) {
        this.sent++;
        if (this.link) {
          this.rx.uart_input(uart.encode(text + "\n"));
          this.forwarded++;
        }
      } else {
        const match = text.match(/\| mask=(\d+)$/);
        if (match) this.mask = Number(match[1]);
      }
    } else {
      const match = text.match(/^(NO LINK|RELEASE ALL|READY) \| FRONT=/);
      if (match) this.status = ["NO LINK", "RELEASE ALL", "READY"].indexOf(match[1]);
    }
  }

  run(cpu, index) {
    const output = cpu.run_until(2000 * cpu.cycles_per_us());
    if (cpu.faulted() || cpu.needs_restart()) {
      throw Error((index ? "RX" : "TX") + " • " + (cpu.fault_report() || "CPU reset"));
    }
    if (!output) return;
    const lines = (this.pending[index] + output).split("\n");
    this.pending[index] = lines.pop();
    for (const line of lines) this.line(index, line.trim());
  }

  // One nominal 2 ms slice per chip. Only the four enabled output pads drive motion.
  step() {
    this.run(this.tx, 0);
    this.run(this.rx, 1);
    const [out, , enable] = this.rx.gpio_state();
    return ((out & enable) >>> 4) & 15;
  }
}
