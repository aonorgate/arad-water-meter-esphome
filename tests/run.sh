#!/bin/sh
# Needs g++. Takes the decoder straight from the YAML, so the tested code is the flashed code.
set -e
cd "$(dirname "$0")"
sed -n '/DECODE-BEGIN/,/DECODE-END/p' ../arad-water-meter.yaml > decode.inc
g++ -O2 -std=c++17 -o decoder_test decoder_test.cpp
./decoder_test
