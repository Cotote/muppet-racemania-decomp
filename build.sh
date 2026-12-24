#!/bin/sh
# Build SLUS_012.37, MEMORY.BIN and FMV.BIN from the C code and compare them with the originals. See tools/build.py.
exec python3 "$(dirname "$0")/tools/build.py" "$@"
