#!/bin/bash
# the emulator without a window: tools/run.sh IMAGE [options] commands ... See tools/psxemu/psx.cpp. LIMIT: seconds it may take
cd "$(dirname "$0")/.."; exec perl -e 'alarm shift; exec @ARGV' "${LIMIT:-55}" nice -n 10 build/psx "$@"
