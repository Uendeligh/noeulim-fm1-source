# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Uendeligh
# 맥 빌드·시험 환경. 저장소 맨 위에서 `. scripts/env.sh`로 읽는다.
export PATH="$PWD/build/venv/bin:/Applications/OrbStack.app/Contents/MacOS/xbin:$PATH"
# 이미 정해 둔 경로는 그대로 두고, 없을 때만 이 저장소의 build/ 아래를 씀
[ -x "$PWD/build/venv/bin/python3" ] && export PYTHON="${PYTHON:-$PWD/build/venv/bin/python3}"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$PWD/build/jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$PWD/build/ac79-sdk}"
