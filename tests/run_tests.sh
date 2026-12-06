#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# FuMi-1 host tests: the platform guard, the maths, the platform pieces kept from Felucca / X0X / FoMni,
# the pitch core, the FM6 core, the instrument, the click regression test (and its proof), the no-double
# check, flash storage, the update path against the package, the simulator scenarios (tests/scenarios/*.zen:
# screenshots and audio in build/scenarios/), the browser build, and the Python tools' self-tests.
#   tests/run_tests.sh
set -u
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
PY="${PYTHON:-python3}"
FAIL=0
SKIP=0
OUT=build/host
mkdir -p "$OUT" build/scenarios
run() {
    name="$1"; shift
    if "$@" > "$OUT/$name.log" 2>&1; then
        echo "  ok   $name"
    else
        echo "  FAIL $name (see $OUT/$name.log)"
        tail -15 "$OUT/$name.log" | sed 's/^/       /'
        FAIL=1
    fi
}
DSP="-O2 -ffp-contract=off -std=c99 -Wall -Wextra -Werror -Wno-unused-function -DFM_HOST -Ifirmware/src/dsp"
run guard sh tools/guard_platform.sh
run release-sdk sh -c '
    mkdir -p "$1/sdk-mismatch/cpu/wl82/tools" &&
    printf "test fixture" > "$1/sdk-mismatch/cpu/wl82/tools/uboot.boot" &&
    ! "$2" tools/build.py --release 1.0 --sdk "$1/sdk-mismatch" > "$1/sdk-mismatch.log" 2>&1 &&
    grep -Fq -- "--release: SDK uboot.boot differs" "$1/sdk-mismatch.log"
' sh "$OUT" "$PY"
# NOEULIM: no ZEN-1 name on the screen or the USB, and our product id
run identity sh -c "! grep -n '\"[^\"]*ZEN-1[^\"]*\"' firmware/src/app/*.c && ! grep -q \"'Z', 0, 'E', 0, 'N', 0\" firmware/src/usb.c && grep -q 'PRODUCT = \"FM-1_4000000\"' tools/build.py"
run fastmath sh -c "$CC -O2 -ffp-contract=off -Wall -Wextra -Werror -o $OUT/fastmath_test tests/host/fastmath_test.c -lm && $OUT/fastmath_test"
run encoder sh -c "$CC -O2 -w -Ifirmware/hal -o $OUT/encoder_test tests/host/encoder_test.c && $OUT/encoder_test"
run uac sh -c "$CC -O2 -w -Ifirmware/src -Ifirmware/hal -o $OUT/uac_test tests/host/uac_test.c -lm && $OUT/uac_test"
run trs sh -c "$CC -O2 -w -Ifirmware/src -Ifirmware/hal -o $OUT/trs_test tests/host/trs_test.c && $OUT/trs_test"
for t in tuning smooth bend fm6 zen click sc_clock eng; do
    run "$t" sh -c "$CC $DSP -o $OUT/${t}_test tests/host/${t}_test.c -lm && $OUT/${t}_test"
done
# the click test must fail with the smoothing bypassed, or it tests nothing
run click-proof sh -c "$CC $DSP -DFM_NO_SMOOTH -o $OUT/click_nosmooth tests/host/click_test.c -lm && ! $OUT/click_nosmooth"
# no double anywhere in the firmware's own code (the FPU is single precision)
run no-double sh -c "$CC -fsyntax-only -std=c99 -Wall -Wextra -Wdouble-promotion -Werror -Wno-unused-function -DFM_HOST -Ifirmware/src/dsp firmware/src/dsp/fumi.c && $PY tools/check_no_double.py firmware/src/dsp/*.c firmware/src/dsp/*.h firmware/src/app/*.c firmware/src/app/*.h"
run tables sh -c "$PY tools/gen_fm6_tables.py $OUT/fm6_tables.h >/dev/null && cmp $OUT/fm6_tables.h firmware/src/dsp/fm6_tables.h && $PY tools/fumi_patches.py $OUT/fumi_patches.h >/dev/null && cmp $OUT/fumi_patches.h firmware/src/dsp/fumi_patches.h && $PY tools/zen_patches.py $OUT/zen_patches.h >/dev/null && cmp $OUT/zen_patches.h firmware/src/dsp/zen_patches.h && $PY tools/gen_eng_tables.py $OUT/eng_tables.h >/dev/null && cmp $OUT/eng_tables.h firmware/src/dsp/eng_tables.h"
run storage sh -c "$CC -O2 -o $OUT/storage_test tests/storage_test.c && $OUT/storage_test"
# the update path, against the newest firmware package, a dev build or a release (Felucca's tests; needs
# ./build.sh). (NOEULIM: release builds are build/noeulim-X.Y.Z.fwsc, so build/noeulim.fwsc alone could be stale.)
PKG=${1:-}
if [ -n "$PKG" ] && [ ! -f "$PKG" ]; then
    echo "no such firmware package: $PKG" >&2
    exit 1
fi
[ -n "$PKG" ] || PKG=$(ls -t build/noeulim.fwsc build/noeulim-*.fwsc 2>/dev/null | head -1)
export PKG
if [ -n "$PKG" ]; then
    echo "  (update path: $PKG)"
    run ota-entry sh -c "$CC -o $OUT/ota_test tests/ota_test.c && $OUT/ota_test \"\$PKG\""
    if [ -z "${AC79_SDK:-}" ]; then
        echo "  skip update-loader (needs AC79_SDK, as the build)"; SKIP=$((SKIP + 1))
    else
    run update-loader sh -c "head -c 100000 build/noeulim.bin > $OUT/old_app.bin && \
        $PY tools/fm1pkg_make.py $OUT/old_app.bin build/loader/ota.bin $OUT/old.fwsc >/dev/null && \
        $CC -o $OUT/ldr_test tests/ldr_test.c && $OUT/ldr_test $OUT/old.fwsc \"\$PKG\""
    fi
    run installer "$PY" tests/install_test.py "$PKG"
else
    echo "  skip update-path tests (no build/noeulim.fwsc: run ./build.sh)"; SKIP=$((SKIP + 3))
fi
run host-build sh host/build_host.sh
# .. nor in the app's (ui.c and what it takes in, through the host build: its own code is the host's, not checked). After
# host-build (build/gen), and the compile must succeed: a failed one printed no warning and passed
run no-double-app sh -c "${CC:-cc} -fsyntax-only -std=c99 -D_POSIX_C_SOURCE=200809L -Wdouble-promotion -Wno-unused-function -DOM_HOST -DFM_HOST -DZN_HUD=1 -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen host/zen_host.c > $OUT/no_double_app.log 2>&1 && ! grep 'firmware/src/app/.*warning' $OUT/no_double_app.log"
if command -v emcc >/dev/null 2>&1; then
    run emu sh -c "sh web/emu/build.sh >/dev/null && node tests/host/emu_test.mjs build/emu/zen1.wasm"
else
    echo "  skip emu (needs emcc)"; SKIP=$((SKIP + 1))
fi
if command -v node >/dev/null 2>&1; then
    run page-scripts $PY tests/page_script_test.py
else
    echo "  skip page-scripts (needs node)"; SKIP=$((SKIP + 1))
fi
for s in tests/scenarios/*.zen; do
    n=$(basename "$s" .zen)
    mkdir -p "build/scenarios/$n"
    run "scenario-$n" build/host/zen_host "$s" "build/scenarios/$n"
done
# the release configuration (ZN_HUD=0, as ./build.sh --release): it builds and runs the scenes and saving; and a release
# with the USB testing tools in does not build at all (app.h #error)
REL="-O2 -ffp-contract=off -std=c99 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wno-unused-function -Wno-unused-parameter -DOM_HOST -DFM_HOST -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen"
run release-host sh -c "${CC:-cc} $REL -DZN_HUD=0 -DFM_VERSION='\"1.0\"' -o build/host/zen_host_rel host/zen_host.c firmware/src/dsp/fumi.c -lm && \
    for s in sea snow aurora rain willow bamboo reset savefail persist; do build/host/zen_host_rel tests/scenarios/\$s.zen $OUT/rel-\$s >/dev/null || exit 1; done"
run release-no-tools sh -c "! ${CC:-cc} $REL -DZN_HUD=1 -DFM_VERSION='\"1.0\"' -fsyntax-only host/zen_host.c 2>/dev/null"
# the scene buffers' guard bytes (every script above is looked at when it ends) must catch a write past a buffer
run r8guard-proof sh -c "build/host/zen_host tests/guardproof.zen $OUT | grep -q 'FAIL expect r8guard == 0, got 2'"
run loadtest-analyse $PY tools/fm1_loadtest.py --selftest
run loadtest-auto $PY tests/loadtest_auto_test.py
[ $SKIP -gt 0 ] && echo "$SKIP test(s) skipped: not run, not passed"
[ $FAIL -eq 0 ] && echo "all tests passed" || echo "TESTS FAILED"
exit $FAIL
