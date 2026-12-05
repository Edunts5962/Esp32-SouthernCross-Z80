#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
cc -O2 -c SouthernCross/z80.c -o "$T/z80.o"
for name in web_latency visual sd_workspace gzip; do
  for wifi in 0 1; do
    c++ -std=c++17 -O2 -DSC_WIFI_ENABLED=$wifi '-DSC_WIFI_SSID="host-test"' '-DSC_WIFI_PASSWORD="not-a-real-password"' -I tests/host_stubs -I SouthernCross tests/test_$name.cpp "$T/z80.o" -o "$T/$name"
    "$T/$name"
  done
done
