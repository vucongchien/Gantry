"""Run the native firmware tests and verify the browser artifacts."""
import base64
import json
import os
import re
import shutil
import subprocess

from build import DEMO, OUT, ROOT, demo_digest
from tools.wokwi import split_diagram


def check_browser_assets():
    html = (DEMO / "index.html").read_text(encoding="utf8")
    embedded = re.search(
        r'<script id="firmware" type="application/wasm" data-digest="([0-9a-f]+)">([^<]+)</script>',
        html,
    )
    if not embedded or demo_digest(base64.b64decode(embedded[2])) != embedded[1]:
        raise SystemExit("Stale CargoDemo firmware. Run python build.py demo")

    source = ROOT / "diagram.json"
    diagram = json.loads(source.read_text(encoding="utf8"))
    tx, rx = (split_diagram(source, board) for board in ("tx", "rx"))
    if sorted(p["id"] for p in tx["parts"] + rx["parts"]) != sorted(p["id"] for p in diagram["parts"]):
        raise SystemExit("Check for disconnected parts in diagram.json")

    def connected(project, a, b):
        return any({start, end} == {a, b} for start, end, *_ in project["connections"])

    parts = {p["id"]: p for p in tx["parts"]}
    for key, pin, name in zip("QWASZX", (4, 5, 6, 7, 15, 16), ("fl", "fr", "rl", "rr", "bl", "br")):
        if parts[name]["attrs"]["key"] != key or not connected(tx, f"tx:{pin}", f"{name}:1.r"):
            raise SystemExit(f"Check Wokwi button {key} on TX GPIO {pin}")
    for i, led in enumerate(("FL", "FR", "RL", "RR")):
        if not (connected(rx, f"rx:{4+i}", f"r{i}:2") and connected(rx, f"r{i}:1", f"led{led}:A")):
            raise SystemExit(f"Check Wokwi LED {led} on RX GPIO {4+i}")


def run_native():
    OUT.mkdir(exist_ok=True)
    exe = OUT / ("test.exe" if os.name == "nt" else "test")
    local = OUT / "tools" / "ziglang" / "zig.exe"
    compiler = shutil.which("g++") or shutil.which("clang++")
    if compiler:
        cmd = [compiler]
    elif local.exists() or shutil.which("zig"):
        cmd = [str(local) if local.exists() else "zig", "cc", "-x", "c++", "-fno-exceptions"]
    else:
        raise SystemExit("Install g++, clang++ or Zig")
    tests = ROOT / "tests"
    subprocess.run(cmd + ["-std=c++11", "-Wall", "-Wextra", "-Werror", "-I", str(tests),
                          "-I", str(ROOT / "firmware"), str(tests / "control.cpp"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    check_browser_assets()
    run_native()
    if shutil.which("node"):
        subprocess.run(["node", str(ROOT / "tests" / "demo.cjs")], check=True)
    else:
        print("SKIP | Install Node.js to execute the CargoDemo WebAssembly tests")
