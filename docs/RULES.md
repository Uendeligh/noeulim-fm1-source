<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 Uendeligh -->
# 칩 규칙 (4판, ZEN-1 바탕)

1. **실수는 단정밀도 `float`만.** 빌드 옵션 `-mcpu=r3 -mfprev1 -ffp-contract=off`(`tools/build.py` `FPU`). `double`은 금지: 소프트 `double` 루틴이 링크되면 빌드가 실패하고(`tools/build.py`), 시험(`tests/run_tests.sh`의 no-double 단계)이 `-Wdouble-promotion -Werror`와 `tools/check_no_double.py`로 미리 잡는다.
2. **수학 라이브러리 없음.** `sinf` 같은 것 대신 `firmware/src/dsp/fastmath.h`.
3. **`fm_render()`는 오디오 인터럽트에서 돈다.** 다른 곳은 명령을 넣고, 렌더가 블록 시작에 꺼낸다(`firmware/src/dsp/fumi.h`). 오디오 쪽에서 플래시·화면 금지.
4. **장면은 막히지 않고 모든 반복문은 끝이 정해져 있다**(감시 장치). `step`에 오는 시간은 50ms로 잘린다(`firmware/src/app/scene.h`).
5. **하드웨어 레지스터는 `firmware/hal/`에서만.** `tools/build.py`가 `src/`·`loader/`를 검사한다. 플래시가 바쁠 때 도는 코드는 `.ram_text`(`firmware/app.ld`)이고, 거기서 플래시 코드를 부르지 않는다.
6. **저장은 `firmware/src/app/project.c` 저널로만.** 읽은 값은 모두 범위 검사(`project_valid`), 다른 형식이면 기본값.
7. **자주 돌지 않는 함수는 `SC_SMALL`**(크기 최적화로 플래시 절약, `firmware/src/app/scene.h`).
8. **보호 파일은 고치지 않는다.** 목록은 `tools/guard_platform.sh`, 예외는 USB 제품 이름 한 줄(`STR2`)과 `usb.c` `get_desc`의 `NOEULIM_USB_DESC` 고리 3줄(앱이 장치 서술자와 일련번호 문자열을 답함). 검사는 시험(`tests/run_tests.sh`)에서만 돌고 `./build.sh`는 부르지 않으니, 빌드 전에 시험을 돌리거나 `sh tools/guard_platform.sh`를 따로 돌린다.
9. **용량 한도:** 앱 581,564 B(`tools/fm1pkg_make.py` `APP_SLOT`, 넘으면 `tools/build.py`가 빌드 실패), 램 `.data+.bss` 98,304 B, 풀 344,064 B. 2026-11-17 개발 빌드 앱 약 460KB(여유 약 120KB)·램 88,900 B(여유 약 9KB)·풀 327,764 B(여유 약 16KB): 램과 풀이 먼저 막히고, `tools/build.py`는 풀 여유가 8,192 B보다 작으면 빌드를 멈춘다. 보이스 계산을 올리는 램 코드 칸(24,576 B 중 약 22KB)도 따로 막는다.
