#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -u
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
PY="${PYTHON:-python3}"
if [ -x "../.fm1-venv/bin/python3" ]; then
    PY="../.fm1-venv/bin/python3"
fi
FAIL=0
OUT=build/host
mkdir -p "$OUT" build/scenarios/showcase

run() {
    name="$1"; shift
    if "$@" > "$OUT/$name.log" 2>&1; then
        echo "  ok   $name"
    else
        echo "  FAIL $name (see $OUT/$name.log)"
        tail -20 "$OUT/$name.log" | sed 's/^/       /'
        FAIL=1
    fi
}

run no-double sh -c "$CC -fsyntax-only -std=c99 -O2 -ffp-contract=off -Wall -Wextra -Wdouble-promotion -Werror -Wno-unused-function -DFM_HOST -Ifirmware/src/dsp firmware/src/dsp/club_dsp.c && $PY tools/check_no_double.py firmware/src/dsp/club_dsp.c firmware/src/dsp/club_dsp.h firmware/src/app/club_theory.c firmware/src/app/club_theory.h firmware/src/app/club_seq.c firmware/src/app/club_seq.h firmware/src/app/club_song.c firmware/src/app/club_song.h firmware/src/app/club_gfx.c firmware/src/app/club_ui.c firmware/src/app/club_project.c firmware/src/app/main_fm1.c firmware/src/main.c"

run unit-tests sh -c "$CC -O2 -ffp-contract=off -std=c99 -Wall -Wextra -Werror -Wno-unused-function -Ifirmware/src/dsp tests/host/club_unit_test.c -lm -o $OUT/club_unit_test && $OUT/club_unit_test"

run host-build sh host/build_host.sh
run showcase build/host/club_host tests/scenarios/showcase.club build/scenarios/showcase

[ $FAIL -eq 0 ] && echo "all tests passed" || echo "TESTS FAILED"
exit $FAIL
