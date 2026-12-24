#!/bin/sh
# re-verify every function in src/matched (see tools/verify_all.py)
cd "$(dirname "$0")/.." && exec python3 tools/verify_all.py
