"""Build Arduino sketches in isolated directories. No upload."""
import argparse
import base64
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import shutil
import subprocess

from tools.wokwi import split_diagram

ROOT = Path(__file__).resolve().parent
SRC = ROOT / "firmware"
OUT = ROOT / ".build"
ROLES = ("Remote", "Receiver")
DEMO = ROOT / "CargoDemo"


def write_changed(path, data):
    """Preserve Arduino's incremental build cache for unchanged sources."""
    if not path.is_file() or path.read_bytes() != data:
        path.write_bytes(data)


def demo_digest(wasm):
    digest = hashlib.sha256(wasm)
    for path in (SRC / "Control.h", DEMO / "control.cpp"):
        digest.update(path.read_text(encoding="utf8").encode("utf8"))
    return digest.hexdigest()


def build_demo():
    local = OUT / "tools" / "ziglang" / "zig.exe"
    zig = str(local) if local.exists() else shutil.which("zig")
    if not zig:
        raise SystemExit("Install Zig 0.13.0 to rebuild CargoDemo")
    OUT.mkdir(exist_ok=True)
    output = OUT / "cargo.wasm"
    exports = ("sample", "txMask", "status", "front", "rear")
    subprocess.run([zig, "cc", "-target", "wasm32-freestanding", "-x", "c++",
                    "-std=c++11", "-Wall", "-Wextra", "-Werror", "-Oz",
                    "-fno-exceptions", "-fno-rtti", "-nostdlib", "-Wl,--no-entry",
                    *["-Wl,--export=" + name for name in exports], "-Wl,--strip-all",
                    str(DEMO / "control.cpp"), "-o", str(output)], check=True)
    wasm = output.read_bytes()
    page = DEMO / "index.html"
    html, count = re.subn(r'<script id="firmware"[^>]*>[^<]*</script>',
                          f'<script id="firmware" type="application/wasm" data-digest="{demo_digest(wasm)}">'
                          + base64.b64encode(wasm).decode("ascii") + "</script>",
                          page.read_text(encoding="utf8"))
    if count != 1:
        raise SystemExit("Expected one firmware element in CargoDemo/index.html")
    write_changed(page, html.encode("utf8"))
    print(f"CargoDemo / embedded {len(wasm)} bytes of WebAssembly")


def pair(tx, rx):
    def parse(mac):
        if not re.fullmatch(r"(?:[0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}", mac):
            raise SystemExit("Expected STA MAC like 02:00:00:00:00:01")
        data = bytes.fromhex(mac.replace(":", ""))
        if data[0] & 1 or not any(data):
            raise SystemExit("Expected unicast STA MAC")
        return data
    a, b = parse(tx), parse(rx)
    if a == b:
        raise SystemExit("TX and RX must be different")
    with (ROOT / "Pairing.h").open("x", encoding="ascii") as f:
        for name, data in [("TX_MAC", a), ("RX_MAC", b),
                           ("PMK", secrets.token_bytes(16)), ("LMK", secrets.token_bytes(16))]:
            array = ", ".join(f"0x{v:02x}" for v in data)
            f.write(f"constexpr uint8_t {name}[] = {{{array}}};\n")
    print("Created private Pairing.h. Do not publish the keys or bench binaries.")


def prepare(mode, role):
    sketch = OUT / mode / role
    sketch.mkdir(parents=True, exist_ok=True)
    prefix = ""
    headers = ["Control.h"]
    if mode == "web":
        prefix = "#define GANTRY_WEB\n"
        if role == "Receiver":
            headers.append("Mock.h")
    else:
        headers.append("Radio.h")
        if mode in ("sim", "emu"):
            prefix = "#define GANTRY_SIM\n"
        if mode == "emu":
            write_changed(sketch / "Bridge.cpp", (DEMO / "emu" / "Bridge.cpp").read_bytes())
        elif mode == "bench":
            write_changed(sketch / "Pairing.h", (ROOT / "Pairing.h").read_bytes())
        elif mode == "check":
            write_changed(sketch / "Pairing.h",
                          b"constexpr uint8_t TX_MAC[6]={}, RX_MAC[6]={}, PMK[16]={}, LMK[16]={};\n")
    for name in headers:
        write_changed(sketch / name, (SRC / name).read_bytes())
    filename = role + ".ino"
    code = prefix + (SRC / filename).read_text(encoding="utf8")
    write_changed(sketch / filename, code.encode("utf8"))
    return sketch


def export_web(role, sketch):
    dest = OUT / "wokwi" / role
    dest.mkdir(parents=True, exist_ok=True)
    diagram = split_diagram(ROOT / "diagram.json", "tx" if role == "Remote" else "rx")
    (dest / "diagram.json").write_text(json.dumps(diagram, indent=2) + "\n", encoding="utf8")
    shutil.copyfile(sketch / (role + ".ino"), dest / "sketch.ino")
    shutil.copyfile(sketch / "Control.h", dest / "Control.h")
    if role == "Receiver":
        shutil.copyfile(sketch / "Mock.h", dest / "Mock.h")
    print(f"Wokwi / {dest}")


def arduino_cli():
    cli = shutil.which("arduino-cli")
    if cli:
        return cli
    ide = Path(os.getenv("LOCALAPPDATA", "")) / "Programs/arduino-ide"
    bundled = ide / "resources/app/lib/backend/resources/arduino-cli.exe"
    if bundled.is_file():
        return str(bundled)
    raise SystemExit("Install Arduino CLI and the esp32:esp32@3.3.1 board package.")


def compile_firmware(mode):
    cli = arduino_cli()
    board = "esp32:esp32:esp32s3"
    flags = []
    if mode in ("bench", "check"):
        board += ":FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
    if mode == "emu":
        flags = ["--build-property", "compiler.c.elf.extra_flags="
                 "-Wl,--wrap=esp_now_send -Wl,--wrap=esp_now_register_recv_cb"]
    for role in ROLES:
        sketch = prepare(mode, role)
        if mode == "web":
            export_web(role, sketch)
        print(f"{mode} / {role}", flush=True)
        subprocess.run([cli, "compile", "-j", "4", "-b", board, *flags,
                        "--build-path", str(sketch.parent / (role + "-out")),
                        str(sketch)], check=True)


def bundle_demo():
    page = (DEMO / "index.html").read_text(encoding="utf8")
    for name in ("styles.css", "runtime.js", "app.js"):
        content = (DEMO / name).read_text(encoding="utf8")
        if name.endswith(".css"):
            tag = f'<link rel="stylesheet" href="{name}">'
            replacement = f"<style>\n{content}</style>"
        else:
            tag = f'<script src="{name}"></script>'
            replacement = f"<script>\n{content}</script>"
        if page.count(tag) != 1:
            raise SystemExit(f"Expected one reference to {name}")
        page = page.replace(tag, replacement)
    OUT.mkdir(exist_ok=True)
    dest = OUT / "CargoDemo.html"
    dest.write_text(page, encoding="utf8")
    print(f"Offline demo / {dest}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = ("sim", "web", "export", "bench", "pair", "check", "demo", "bundle", "emu")
    parser.add_argument("mode", choices=modes)
    parser.add_argument("macs", nargs="*")
    args = parser.parse_args()
    if args.mode == "pair":
        if len(args.macs) != 2:
            parser.error("pair TX_STA_MAC RX_STA_MAC")
        pair(*args.macs)
    elif args.macs:
        parser.error("MAC arguments are only valid with pair")
    elif args.mode == "bench" and not (ROOT / "Pairing.h").is_file():
        parser.error("Run pair first")
    elif args.mode == "demo":
        build_demo()
    elif args.mode == "bundle":
        bundle_demo()
    elif args.mode == "export":
        for role in ROLES:
            export_web(role, prepare("web", role))
        single = OUT / "wokwi" / "Gantry"
        single.mkdir(exist_ok=True)
        for name in ("diagram.json", "sketch.ino"):
            shutil.copyfile(ROOT / "wokwi-web" / name, single / name)
        shutil.copyfile(SRC / "Control.h", single / "Control.h")
        print(f"Wokwi / {single}")
    else:
        compile_firmware(args.mode)


if __name__ == "__main__":
    main()
