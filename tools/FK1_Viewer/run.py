#!/usr/bin/env python3
"""FK1 Telemetry Viewer: python3 run.py [--port 8050] [--host 127.0.0.1] [--logs DIR] [--no-browser]"""

import argparse
import platform
import subprocess
import sys
import threading
import webbrowser
from pathlib import Path

_HERE = Path(__file__).resolve().parent
for extra in (_HERE / "src", _HERE.parent / "FK1_Telemetry" / "src"):
    if str(extra) not in sys.path:
        sys.path.insert(0, str(extra))

import uvicorn  # noqa: E402

from FK1_Viewer.app import create_app  # noqa: E402

DEFAULT_LOGS = _HERE.parents[1] / "logs"   # Testing_FK1/logs


def open_browser(url: str) -> None:
    """Windows browser also from WSL."""
    if "microsoft" in platform.release().lower():
        subprocess.Popen(["cmd.exe", "/c", "start", url], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    else:
        webbrowser.open(url)


def main() -> None:
    parser = argparse.ArgumentParser(description="FK1 Telemetry Viewer (localhost)")
    parser.add_argument("--host", default="127.0.0.1", help="127.0.0.1 = only this PC (default)")
    parser.add_argument("--port", type=int, default=8050)
    parser.add_argument("--logs", type=Path, default=DEFAULT_LOGS, help=f"sessions folder (default {DEFAULT_LOGS})")
    parser.add_argument("--no-browser", action="store_true", help="do not open the browser")
    args = parser.parse_args()

    url = f"http://localhost:{args.port}"
    print("=" * 64)
    print(" FK1 TELEMETRY VIEWER")
    print(f"   {url}")
    print(f"   sesiones en {args.logs.resolve()}")
    print("   Ctrl+C para parar")
    print("=" * 64)
    if not args.no_browser:
        threading.Timer(1.2, open_browser, args=(url,)).start()
    uvicorn.run(create_app(args.logs), host=args.host, port=args.port, log_level="warning")


if __name__ == "__main__":
    main()
