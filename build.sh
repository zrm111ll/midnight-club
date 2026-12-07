#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build Midnight Club firmware (.fwsc) for M-VAVE FM-1.
set -e
cd "$(dirname "$0")"
ROOT_PARENT="$(cd .. && pwd)"

if [ -z "${JIELI_TOOLCHAIN:-}" ]; then
    if [ -d "$ROOT_PARENT/.fm1-tools/jieli/toolchain" ]; then
        JIELI_TOOLCHAIN="$ROOT_PARENT/.fm1-tools/jieli/toolchain"
    else
        JIELI_TOOLCHAIN="$HOME/.jieli/toolchain"
    fi
fi
if [ -z "${AC79_SDK:-}" ]; then
    if [ -d "$ROOT_PARENT/.fm1-tools/ac79-sdk" ]; then
        AC79_SDK="$ROOT_PARENT/.fm1-tools/ac79-sdk"
    else
        AC79_SDK="$HOME/fw-AC79_AIoT_SDK"
    fi
fi
if [ -z "${PYTHON:-}" ] && [ -x "$ROOT_PARENT/.fm1-venv/bin/python3" ]; then
    PYTHON="$ROOT_PARENT/.fm1-venv/bin/python3"
fi
export JIELI_TOOLCHAIN AC79_SDK
PY="${PYTHON:-python3}"

"$PY" -c 'import PIL' 2>/dev/null || { echo "build.sh: $PY has no Pillow (pip3 install Pillow)"; exit 1; }
[ -x "$JIELI_TOOLCHAIN/pi32v2/bin/clang" ] || { echo "build.sh: no toolchain in $JIELI_TOOLCHAIN"; exit 1; }
[ -f "$AC79_SDK/cpu/wl82/tools/uboot.boot" ] || { echo "build.sh: no JieLi AC79 SDK in $AC79_SDK"; exit 1; }
exec "$PY" tools/build.py "$@"
