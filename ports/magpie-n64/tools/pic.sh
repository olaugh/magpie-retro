#!/bin/bash
# FILE.ppm of the emulator to FILE.png
cd "$(dirname "$0")/.."; for f in "$@"; do python3 tools/ppm2png.py "$f" "${f%.ppm}.png" && rm "$f"; done
