# Noeulim

[English](README.md) · 한국어

USB PID 신청과 비공개 시험을 위한 소스입니다. 앱의 VID 1209·PID 4601은 배정 전이고 업데이트 로더의 PID 0002는 시험 전용입니다. 설치 파일은 USB 번호 배정과 실기 검증 후 배포할 예정입니다.

노을림은 M-VAVE FM-1용 앰비언트 펌웨어입니다. 켜 두면 화면 속 수묵 풍경이 움직이고, 부서지는 파도와 내려앉는 눈송이, 별, 빗방울, 새, 댓잎이 음악이 됩니다. M-VAVE와 제휴 관계가 없는 독립 프로젝트입니다.

<p>
<img src="docs/img/gallery/sea.png" width="200" alt="노을 바다">
<img src="docs/img/gallery/snow.png" width="200" alt="설원">
<img src="docs/img/gallery/aurora.png" width="200" alt="오로라">
<img src="docs/img/gallery/rain.png" width="200" alt="비 오는 산골">
<img src="docs/img/gallery/willow.png" width="200" alt="봄 버들">
<img src="docs/img/gallery/grove.png" width="200" alt="대숲">
</p>

[대숲 데모 듣기 · 20초](web/site/field/grove.m4a?raw=true) — 펌웨어 시뮬레이터로 녹음했습니다.


## 첫 연주

**PRESETS**를 돌려 장면을 고르고 **PLAY**를 짧게 누르세요. **ALGORITHM**으로 분위기를 바꾸거나 **SELECT**로 음이 나는 빈도를 조절하세요. 흰 건반을 누르면 장면의 음계에 맞춰 함께 연주할 수 있습니다. [사용 설명서](docs/사용설명서.md)

## 주요 기능

- **여섯 장면** — 노을 바다, 설원, 오로라, 비 오는 산골, 김홍도의 그림에서 영감을 받은 봄 버들, 이정의 묵죽에서 영감을 받은 대숲을 담았습니다. 장면마다 다섯 가지 분위기와 두 가지 전용 조절 항목이 있습니다.
- **자동 연주** — 지휘 엔진이 장면 속에서 어떤 사건을 음으로 낼지 고릅니다. 음의 수와 쉼, 되풀이되는 짧은 선율, 숨 쉬듯 변하는 세 드론, 화음을 따라가는 베이스, 메아리와 밀물·썰물이 연주를 만듭니다. 5음계, 평조·계면조, 교회 선법과 순정률·배음렬·슬렌드로·펠로그 조율을 지원합니다.
- **악기 36개** — FM 패치 10개와 모달 공명·노이즈·포먼트·가상 아날로그·현 모델링·위상 왜곡 엔진의 악기 26개를 사용합니다.
- **본체 편집** — EDIT에서 트랙, LFO에서 리버브·그레인 딜레이·코러스·테이프 음색·드리프트, ENV에서 믹서, GLO에서 전체 설정을 조절합니다.
- **건반** — 장면의 음계로 연주하거나 한 손가락으로 코드를 누를 수 있습니다. ARP를 누른 채 흰 건반을 누르면 트랙을 음소거하고, 검은 건반을 누르면 이펙트를 우회합니다.
- **MIDI** — 장면 트랙 5개의 입출력, 재생·정지와 클록 동기화, 프로그램 체인지, CC를 지원합니다.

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
