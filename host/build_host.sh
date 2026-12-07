#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -e
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
PY="${PYTHON:-python3}"
if [ -x "../.fm1-venv/bin/python3" ]; then
    PY="../.fm1-venv/bin/python3"
fi
mkdir -p build/gen build/host
"$PY" tools/gen_font.py build/gen/felucca_font.h >/dev/null
$CC -O2 -ffp-contract=off -std=c99 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wno-unused-function -Wno-unused-parameter \
    -DOM_HOST -DFM_HOST -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen \
    -o build/host/club_host host/club_host.c firmware/src/dsp/club_dsp.c -lm
echo "host: build/host/club_host"
