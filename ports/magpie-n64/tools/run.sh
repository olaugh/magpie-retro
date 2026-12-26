#!/bin/bash
# the emulator without a window, with the drawing chip's own pictures: tools/run.sh IMAGE [options] commands ... See tools/ares/n64.cpp. LIMIT: seconds it may take
cd "$(dirname "$0")/.."; export GRANITE_VULKAN_LIBRARY=${GRANITE_VULKAN_LIBRARY:-/opt/homebrew/lib/libMoltenVK.dylib}
exec perl -e 'alarm shift; exec @ARGV' "${LIMIT:-55}" nice -n 10 build/n64 "$@"
