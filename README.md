# Noeulim

English · [한국어](README.ko.md)

This source preview is for USB PID review and private testing. The application uses the unassigned PID 4601 under VID 1209. The loader uses test PID 0002. Public firmware distribution is pending USB allocation and hardware verification.

Ambient firmware for the M-VAVE FM-1. Leave it on: small ink-wash landscapes move on the screen, and what
happens in them (a wave breaking, a snowflake landing, a star, a raindrop, a bird, a bamboo leaf) becomes the
music. It is an independent project, not affiliated with M-VAVE.

<p>
<img src="docs/img/gallery/sea.png" width="200" alt="Sunset sea">
<img src="docs/img/gallery/snow.png" width="200" alt="Snowfield">
<img src="docs/img/gallery/aurora.png" width="200" alt="Aurora">
<img src="docs/img/gallery/rain.png" width="200" alt="Rain in a mountain village">
<img src="docs/img/gallery/willow.png" width="200" alt="Spring willows">
<img src="docs/img/gallery/grove.png" width="200" alt="Bamboo grove">
</p>

[Listen to Bamboo Grove · 20 seconds](web/site/field/grove.m4a?raw=true) — Recorded in the firmware simulator.


## First notes

Turn **PRESETS** to choose a scene, then tap **PLAY**. Turn **ALGORITHM** to change the mood or **SELECT** to change how often notes sound. Play the white keys to join in. See the [playing guide (Korean)](docs/사용설명서.md).

## Features

- **Six scenes** in ink and paper: Sunset (a sea at dusk), Snow, Aurora, Rain (a mountain village), Willow
  (spring willows, after Kim Hong-do) and Grove (wind in bamboo, after Yi Jeong). Each has five moods and its
  own pair of knobs.
- **A conductor** decides which events are heard: a note budget, motifs that come back, three breathing drones,
  a bass that follows the chords, echoes, tides and rests. Scales include pentatonic, Korean Pyeongjo and
  Gyemyeon, the church modes, and just, overtone, slendro and pelog tunings.
- **36 instruments:** 10 FM patches and 26 from other engines (modal resonators, noise, formant, virtual
  analog, plucked string, phase distortion).
- **Editing on the unit:** track mode (EDIT), effects (LFO: reverb, delay with grains, chorus, tape colour,
  drift), mixer (ENV), global menu (GLO).
- **The keys:** play along in the scene's scale, one-finger chords, track mutes (ARP + white key), effect
  bypass (ARP + black key).
- **MIDI:** five scene tracks in and out, transport and clock, program change, CC.

## Build and test

See [BUILDING.md](BUILDING.md).

```sh
. scripts/env.sh                       # paths: Python venv, Docker (OrbStack), toolchain
sh tests/run_tests.sh                  # all tests: host simulator scripts, web emulator, update path
./build.sh --release X.Y               # build/noeulim-X.Y.fwsc
sh web/emu/build.sh                    # the firmware in a browser (WebAssembly)
```

## Credits

Noeulim is built on [ZEN-1](https://github.com/aceyprime/zen-1), which comes from
[FuMi-1](https://github.com/cartesive/fumi-1) (cartesive), [FoMni](https://github.com/charlesvestal/fm1-fomni)
(Charles Vestal) and [Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita, Hügelton Instruments).
The 6-operator FM core is msfa (Google, Pascal Gauthier; Apache-2.0); the modal resonator comes from DaisySP
(MIT). The nature recordings are CC0 (Freesound). Everything borrowed, and where, is listed in
[LICENSING.md](LICENSING.md).

## License

GPL-3.0-only; see [LICENSE](LICENSE) and [LICENSING.md](LICENSING.md). M-VAVE and FM-1 are trademarks of their
respective owners; Noeulim is independent firmware and is affiliated with none of them. The unit's Bluetooth
and Wi-Fi radios are never turned on.

Copyright (C) 2026 Uendeligh and the authors listed in LICENSING.md.
