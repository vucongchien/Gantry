"""Run CargoDemo on two local ESP-EMU ESP32-S3s. No hardware upload."""
import argparse
from hashlib import sha256
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import subprocess
import tarfile
from urllib.request import urlopen

from build import ROOT, SRC, DEMO, OUT, ROLES, compile_firmware

VERSION = "1.6.0"
DIST = f"esp-emu-{VERSION}-wasm"
URL = f"https://github.com/espressif/esp-emulator/releases/download/v{VERSION}/{DIST}.tar.gz"
SHA256 = "781d255ed43d25341c14ee420b4c8ee2d0d80e7c4a7a2287e4abdbd0567e568b"
PKG = OUT / DIST / "www" / "pkg"
BRIDGE = DEMO / "emu" / "Bridge.cpp"


def prepare_package():
    OUT.mkdir(exist_ok=True)
    archive = OUT / "emu.tar.gz"
    if not archive.is_file() or sha256(archive.read_bytes()).hexdigest() != SHA256:
        print(f"Downloading ESP-EMU {VERSION} from Espressif...", flush=True)
        with urlopen(URL, timeout=60) as response:
            data = response.read()
        if sha256(data).hexdigest() != SHA256:
            raise SystemExit("ESP-EMU archive checksum mismatch")
        archive.write_bytes(data)
    PKG.mkdir(parents=True, exist_ok=True)
    with tarfile.open(archive, "r:gz") as bundle:
        for name in ("esp_emu.js", "esp_emu_bg.wasm", "LICENSE", "package.json"):
            with bundle.extractfile(f"{DIST}/www/pkg/{name}") as source:
                (PKG / name).write_bytes(source.read())


def image(role):
    return OUT / "emu" / (role + "-out") / (role + ".ino.merged.bin")


def prepare_firmware(force):
    sources = [SRC / name for name in ("Control.h", "Radio.h", "Remote.ino", "Receiver.ino")]
    newest = max(p.stat().st_mtime_ns for p in [*sources, BRIDGE, ROOT / "build.py"])
    if force or any(not image(r).is_file() or image(r).stat().st_mtime_ns < newest for r in ROLES):
        compile_firmware("emu")


# Only public demo files and the dedicated simulation images. Never serve bench keys or the project root.
UI = {
    "/": (DEMO / "index.html", "text/html; charset=utf-8"),
    "/styles.css": (DEMO / "styles.css", "text/css"),
    "/app.js": (DEMO / "app.js", "text/javascript"),
    "/runtime.js": (DEMO / "runtime.js", "text/javascript"),
}
BOARDS = {
    **UI,
    "/runtime.js": (DEMO / "emu" / "client.js", "text/javascript"),
    "/boards.mjs": (DEMO / "emu" / "boards.mjs", "text/javascript"),
    "/worker.mjs": (DEMO / "emu" / "worker.mjs", "text/javascript"),
    "/esp_emu.js": (PKG / "esp_emu.js", "text/javascript"),
    "/esp_emu_bg.wasm": (PKG / "esp_emu_bg.wasm", "application/wasm"),
    "/LICENSE": (PKG / "LICENSE", "text/plain"),
    "/tx.bin": (image("Remote"), "application/octet-stream"),
    "/rx.bin": (image("Receiver"), "application/octet-stream"),
}


def export_site():
    """Mirror the public HTTP routes for a static host such as GitHub Pages."""
    site = OUT / "pages"
    site.mkdir(exist_ok=True)
    for route, (source, _) in BOARDS.items():
        filename = route.removeprefix("/") or "index.html"
        (site / filename).write_bytes(source.read_bytes())
    (site / ".nojekyll").touch()
    print(f"CargoDemo / static site / {site}")


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        path = self.path.split("?", 1)[0]
        if path not in self.server.files:
            self.send_error(404)
            return
        source, mime = self.server.files[path]
        try:
            data = source.read_bytes()
        except OSError:
            self.send_error(503, "Demo resources unavailable")
            return
        self.send_response(200)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int)
    parser.add_argument("--rebuild", action="store_true")
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument("--test", action="store_true")
    selection.add_argument("--export", action="store_true", help="Export the two-board site to .build/pages/")
    selection.add_argument("--offline", action="store_true", help="Serve the standalone logic demo")
    args = parser.parse_args()
    if not args.offline:
        prepare_package()
        prepare_firmware(args.rebuild)
    if args.export:
        export_site()
    elif args.test:
        subprocess.run(["node", "tests/boards.mjs", str(PKG)], cwd=ROOT, check=True)
    else:
        port = args.port if args.port is not None else (8786 if args.offline else 8787)
        with ThreadingHTTPServer(("127.0.0.1", port), Handler) as server:
            server.files = UI if args.offline else BOARDS
            mode = "Control.h" if args.offline else "2 x ESP32-S3"
            print(f"CargoDemo | {mode} | http://127.0.0.1:{server.server_port}/", flush=True)
            try:
                server.serve_forever()
            except KeyboardInterrupt:
                pass
