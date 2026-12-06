# Noeulim · 노을림

**M-VAVE FM-1용 앰비언트 펌웨어**  
스스로 연주하는 수묵 풍경 여섯: 화면 속 파도, 눈송이, 새가 음이 됩니다

[![Latest release](https://img.shields.io/github/v/release/Uendeligh/noeulim-fm1-source?label=release)](https://github.com/Uendeligh/noeulim-fm1-source/releases/latest) [![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE) ![Hardware: M-VAVE FM-1](https://img.shields.io/badge/hardware-M--VAVE%20FM--1-555)

[English](README.md) · 한국어

**1.1의 새 기능** · [릴리스 노트](https://github.com/Uendeligh/noeulim-fm1-source/releases/tag/v1.1)

- **장면을 다시 그림:** 연한 담채를 더한 수묵, 겹으로 나눠 그림, 분위기마다 색과 움직이는 주인공이 다름
- **새 악기 아홉**, 모두 45개
- **외부 MIDI 클록:** Start 없이도 템포를 따름
- **USB 이름 "NOEULIM FM-1"**: FM-1 도구가 기기를 찾음
- **재생 중 저장**해도 소리가 끊기지 않음
- **코드 리뷰 세 번의 고침:** 소리·MIDI·타이밍

<p><img src="docs/img/gallery/tour.gif" width="360" alt="여섯 장면이 차례로 움직이고, 다크 모드로 바뀌는 모습"></p>

<p>
<img src="docs/img/gallery/sea.png" width="200" alt="노을 바다">
<img src="docs/img/gallery/snow.png" width="200" alt="설원">
<img src="docs/img/gallery/aurora.png" width="200" alt="오로라">
<img src="docs/img/gallery/rain.png" width="200" alt="비 오는 산골">
<img src="docs/img/gallery/willow.png" width="200" alt="봄 버들">
<img src="docs/img/gallery/grove.png" width="200" alt="대숲">
</p>

**처음이신가요?** [사용법](https://uendeligh.github.io/noeulim-fm1-source/guide/index.ko.html): 첫 연주, 패널 조작, MIDI 입력. [첫 연주](#첫-연주)부터 시작하세요.  
**먼저 해 보기:** [브라우저에서 노을림](https://uendeligh.github.io/noeulim-fm1-source/emu/index.ko.html), 그림으로 그린 FM-1 위에서 펌웨어 그대로 돌아갑니다.  
**들어 보기:** [대숲 · 20초](web/site/field/grove.m4a?raw=true), 펌웨어 시뮬레이터로 녹음했습니다.  
**설치:** Chrome이나 Edge에서 [웹 설치기](https://uendeligh.github.io/noeulim-fm1-source/install/index.ko.html), 또는 [명령줄](#명령줄).

**[제 유튜브](https://www.youtube.com/@uendeligh)에서 노을림을 배워 보세요.**  
만든 사람: Uendeligh. M-VAVE와 제휴 관계가 없는 독립 프로젝트입니다.

## 첫 연주

**PRESETS**를 돌려 장면을 고르고 **PLAY**를 짧게 누르세요. **ALGORITHM**으로 분위기를 바꾸거나 **SELECT**로 음이 나는 빈도를 조절하세요. 흰 건반을 누르면 장면의 음계에 맞춰 함께 연주할 수 있습니다. [사용 설명서](docs/사용설명서.md)

## 주요 기능

- **여섯 장면** — 노을 바다, 설원, 오로라, 비 오는 산골, 김홍도의 그림에서 영감을 받은 봄 버들, 이정의 묵죽에서 영감을 받은 대숲을 담았습니다. 장면마다 다섯 가지 분위기와 두 가지 전용 조절 항목이 있습니다.
- **자동 연주** — 지휘 엔진이 장면 속에서 어떤 사건을 음으로 낼지 고릅니다. 음의 수와 쉼, 되풀이되는 짧은 선율, 숨 쉬듯 변하는 세 드론, 화음을 따라가는 베이스, 메아리와 밀물·썰물이 연주를 만듭니다. 5음계, 평조·계면조, 교회 선법과 순정률·배음렬·슬렌드로·펠로그 조율을 지원합니다.
- **악기 45개** — FM 패치 12개와 모달 공명·노이즈·포먼트·가상 아날로그·현 모델링·위상 왜곡 엔진의 악기 33개를 사용합니다.
- **본체 편집** — EDIT에서 트랙, LFO에서 리버브·그레인 딜레이·코러스·테이프 음색·드리프트, ENV에서 믹서, GLO에서 전체 설정을 조절합니다.
- **건반** — 장면의 음계로 연주하거나 한 손가락으로 코드를 누를 수 있습니다. ARP를 누른 채 흰 건반을 누르면 트랙을 음소거하고, 검은 건반을 누르면 이펙트를 우회합니다.
- **MIDI** — 장면 트랙 5개의 입출력, 재생·정지와 클록 동기화, 프로그램 체인지, CC를 지원합니다.

## 설치

교체 전에 현재 설정과 프로젝트, 샘플을 백업하세요. 노을림은 자체 프로젝트 형식을 사용하며 다른 펌웨어의 프로젝트나 샘플 라이브러리를 가져올 수 없습니다. 복구에 사용할 [M-VAVE 순정 V15 파일](https://raw.githubusercontent.com/m-vave/fm1_open/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41/sdk/firmware/FM-1_015.fwsc)도 내려받아 보관하세요.

### 브라우저

FM-1을 USB 데이터 케이블로 컴퓨터에 직접 연결하세요. Chrome이나 Edge에서 로컬 사이트의 **설치**를 열고 화면 안내를 따르세요.

### 명령줄

[릴리스](https://github.com/Uendeligh/noeulim-fm1-source/releases)에서 펌웨어와 같은 버전의 소스 압축 파일을 내려받으세요. 소스 압축을 풀고 그 폴더에 펌웨어 파일을 넣으세요. FM-1을 USB 데이터 케이블로 컴퓨터에 직접 연결한 뒤 해당 폴더에서 실행하세요. 1.1 기준 명령은 다음과 같습니다.

```sh
python3 -m pip install mido python-rtmidi
python3 tools/noeulim_install.py --info
python3 tools/noeulim_install.py noeulim-1.1.fwsc
```

**설치하는 동안 USB 케이블을 빼지 마세요.** 설치 완료 메시지가 표시되고 FM-1이 재시작할 때까지 연결해 두세요. 노을림의 식별자는 `FM-1_4XXYYZZ`이며, 1.1은 `FM-1_4010100`입니다.

### 순정 V15 복귀와 복구

**이 1.0 패키지(해시 앞 8자리 `1b5c3818`)의 실기 시험 결과입니다(2026-11-28, 기존 플래시 칩 FM-1 한 대).** 노을림 1.0 → [Felucca 1.8.2](https://github.com/hugelton/Felucca/releases/tag/v1.8.2) → 노을림 1.0 → 순정 V15 → 노을림 1.0을 차례로 설치했고, 매번 재시작 뒤 식별자를 확인했습니다. 이전 1.0 빌드로는 이 기기에서 처음 순정 V15로 직접 복귀할 때 쓰기 전에 중단됐고 기존 펌웨어가 그대로 남았습니다. [Felucca 웹 설치기](https://hugelton.github.io/Felucca/)로 V15를 한 번 설치한 뒤에는 직접 복귀도 성공했습니다. 새 플래시 칩 UC25HQ80 기기는 시험하지 않았습니다. 1.1은 같은 업데이트 로더와 설치기를 씁니다. 이 왕복 시험을 1.1 패키지로 다시 하지는 않았습니다.

- **신형 FM-1** — 2026년 가을부터 판매된 기기 중 UC25HQ80 플래시 칩을 탑재한 모델은 노을림 1.0부터 코드상 지원합니다. 해당 칩을 탑재한 실기에서의 동작은 확인 전입니다. 기존 펌웨어가 칩을 인식하지 못해 업데이트를 시작할 수 없다면 칩 자체의 업데이트 모드로 순정 펌웨어를 먼저 복구하세요.
- 두 번 연속 부팅에 실패하면 안전 모드로 진입합니다. 이때 소리는 꺼지고 USB는 활성화되어 펌웨어를 다시 설치할 수 있습니다. [설치 조건과 복구 안내(영어)](BUILDING.md#install)

커스텀 펌웨어 설치에 따른 위험은 사용자가 부담합니다.

## 빌드와 시험

준비 사항은 [빌드 안내(영어)](BUILDING.md)를 참고하세요.

```sh
. scripts/env.sh                       # Python 가상환경, Docker(OrbStack), 도구체인 경로
sh tests/run_tests.sh                  # 호스트 시뮬레이터, 웹 에뮬레이터, 업데이트 경로 시험
./build.sh --release X.Y               # build/noeulim-X.Y.fwsc
sh web/emu/build.sh                    # 웹 에뮬레이터(WebAssembly) 빌드
```

## 바탕과 고마운 분들

[ZEN-1](https://github.com/aceyprime/zen-1)을 바탕으로 합니다. 그 계보는 [FuMi-1](https://github.com/cartesive/fumi-1)(cartesive), [FoMni](https://github.com/charlesvestal/fm1-fomni)(Charles Vestal), [Felucca](https://github.com/hugelton/Felucca)(Leo Kuroshita, Hügelton Instruments)입니다. 6연산자 FM 코어는 msfa(Google, Pascal Gauthier, Apache-2.0)입니다. 모달 공명기는 DaisySP(MIT)에서 왔습니다.

자연음 녹음은 Freesound의 CC0 자료입니다. 사용한 자료와 출처는 [LICENSING.md](LICENSING.md)에 정리했습니다.

## 라이선스

GPL-3.0-only입니다. [LICENSE](LICENSE)와 [LICENSING.md](LICENSING.md)를 참고하세요. M-VAVE와 FM-1은 각 소유자의 상표이며, 노을림은 독립 펌웨어입니다. 기기의 블루투스와 Wi-Fi 무선 기능은 켜지 않습니다.

Copyright (C) 2026 Uendeligh 및 LICENSING.md에 기재된 저작자.
