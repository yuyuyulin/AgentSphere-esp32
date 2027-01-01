#!/bin/sh
# Run from an ESP-IDF v6.1 shell. Keep the assistant's build and sdkconfig intact.
set -eu
cd "$(dirname "$0")/../.."
out="$PWD/build/planet"
mkdir -p "$out"
idf.py -B "$out" -DIDF_TARGET=esp32s3 -DSDKCONFIG="$out/sdkconfig" \
    "-DSDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.planet" build
grep -qx CONFIG_AS_POCKET_PLANET=y "$out/sdkconfig"
