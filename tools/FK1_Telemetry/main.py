#!/usr/bin/env python3
"""BIN -> CSV for Testing_FK1 SD logs: python3 main.py -i FILE.bin [-o OUT_DIR]"""

import sys
from pathlib import Path

_SRC_DIR = Path(__file__).resolve().parent / "src"
if str(_SRC_DIR) not in sys.path:
    sys.path.insert(0, str(_SRC_DIR))

from FK1_Parser.main import main  # noqa: E402

if __name__ == "__main__":
    sys.exit(main())
