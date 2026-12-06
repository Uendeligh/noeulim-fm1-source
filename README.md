# Noeulim

**Ambient firmware for the M-VAVE FM-1**  
six ink-wash landscapes that play themselves: a wave, a snowflake or a bird on the screen becomes a note

[![Latest release](https://img.shields.io/github/v/release/Uendeligh/noeulim-fm1-source?label=release)](https://github.com/Uendeligh/noeulim-fm1-source/releases/latest) [![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE) ![Hardware: M-VAVE FM-1](https://img.shields.io/badge/hardware-M--VAVE%20FM--1-555)

English · [한국어](README.ko.md)

**New in 1.1** · [the release notes](https://github.com/Uendeligh/noeulim-fm1-source/releases/tag/v1.1)

- **Repainted scenes:** ink with light colour washes, drawn in layers, each mood with its own colours and moving figure
- **Nine new instruments**, 45 in all
- **External MIDI clock:** the tempo follows it, even without Start
- **USB name "NOEULIM FM-1"**, so FM-1 tools find the unit
- **Saving while playing** no longer pauses the sound
- **Fixes** from three code reviews: sound, MIDI and timing

<p><img src="docs/img/gallery/tour.gif" width="360" alt="The six scenes playing, then the dark theme"></p>

<p>
<img src="docs/img/gallery/sea.png" width="200" alt="Sunset sea">
<img src="docs/img/gallery/snow.png" width="200" alt="Snowfield">
<img src="docs/img/gallery/aurora.png" width="200" alt="Aurora">
<img src="docs/img/gallery/rain.png" width="200" alt="Rain in a mountain village">
<img src="docs/img/gallery/willow.png" width="200" alt="Spring willows">
<img src="docs/img/gallery/grove.png" width="200" alt="Bamboo grove">
</p>

**New to Noeulim?** [The guide](https://uendeligh.github.io/noeulim-fm1-source/guide/): first notes, the panel controls and MIDI input. Start with [first notes](#first-notes).  
**Try it first:** [Noeulim in your browser](https://uendeligh.github.io/noeulim-fm1-source/emu/), the firmware itself on a drawn FM-1.  
**Listen:** [Bamboo Grove · 20 seconds](web/site/field/grove.m4a?raw=true), recorded in the firmware simulator.  
**Install:** [the web installer](https://uendeligh.github.io/noeulim-fm1-source/install/) in Chrome or Edge, or the [command line](#command-line).

**Check out [my YouTube](https://www.youtube.com/@uendeligh) to learn Noeulim.**  
By Uendeligh. An independent project, not affiliated with M-VAVE.

## First notes

Turn **PRESETS** to choose a scene, then tap **PLAY**. Turn **ALGORITHM** to change the mood or **SELECT** to change how often notes sound. Play the white keys to join in. See the [playing guide (Korean)](docs/사용설명서.md).

## Features

- **Six scenes** in ink and light colour washes on paper: Sunset (a sea at dusk), Snow, Aurora, Rain (a mountain village), Willow
  (spring willows, after Kim Hong-do) and Grove (wind in bamboo, after Yi Jeong). Each has five moods and its
  own pair of knobs.
- **A conductor** decides which events are heard: a note budget, motifs that come back, three breathing drones,
  a bass that follows the chords, echoes, tides and rests. Scales include pentatonic, Korean Pyeongjo and
  Gyemyeon, the church modes, and just, overtone, slendro and pelog tunings.
- **45 instruments:** 12 FM patches and 33 from other engines (modal resonators, noise, formant, virtual
  analog, plucked string, phase distortion).
- **Editing on the unit:** track mode (EDIT), effects (LFO: reverb, delay with grains, chorus, tape colour,
  drift), mixer (ENV), global menu (GLO).
- **The keys:** play along in the scene's scale, one-finger chords, track mutes (ARP + white key), effect
  bypass (ARP + black key).
- **MIDI:** five scene tracks in and out, transport and clock, program change, CC.

## Install

Back up your settings, projects and samples before switching. Noeulim uses its own project format and cannot import another firmware’s projects or sample libraries. Download and keep [M-VAVE’s stock V15 package](https://raw.githubusercontent.com/m-vave/fm1_open/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41/sdk/firmware/FM-1_015.fwsc) for recovery.

### Browser

Connect the FM-1 directly to your computer with a USB data cable. Open **Install** on the local site in Chrome or Edge and follow the prompts.

### Command line

Download the firmware and matching source archive from [Releases](https://github.com/Uendeligh/noeulim-fm1-source/releases). Extract the source, put the firmware file in that folder and run the following commands there. Connect the FM-1 directly with a USB data cable. For version 1.1:

```sh
python3 -m pip install mido python-rtmidi
python3 tools/noeulim_install.py --info
python3 tools/noeulim_install.py noeulim-1.1.fwsc
```

**Do not unplug the USB cable during installation.** Keep it connected until the installer reports completion and the FM-1 restarts. Noeulim reports `FM-1_4XXYYZZ` (version 1.1 reports `FM-1_4010100`).

### Stock V15 and recovery

**Hardware test of this 1.0 package (SHA-256 prefix `1b5c3818`), 2026-11-28, one FM-1 with the original flash chip:** Noeulim 1.0 → [Felucca 1.8.2](https://github.com/hugelton/Felucca/releases/tag/v1.8.2) → Noeulim 1.0 → stock V15 → Noeulim 1.0, each identity confirmed after the restart. With an earlier 1.0 build, the first direct return to V15 on that unit stopped before writing and the unit kept its firmware; it succeeded after V15 had once been installed through Felucca 1.8.2 with [Felucca's web installer](https://hugelton.github.io/Felucca/). Units with the newer UC25HQ80 flash chip are untested. 1.1 carries the same update loader and installer; this round trip was not repeated with the 1.1 package.

- **Newer FM-1 units** (sold from autumn 2026, flash chip UC25HQ80) are supported from Noeulim 1.0, but this
  has not yet been tested on such a unit. If your unit has that chip and runs older firmware that does not
  recognise it, an update may not start: put the stock firmware back through the chip's own update mode first.
- Two failed boots in a row start a safe mode (no audio, USB on, installable). Recovery and the details are in
  [BUILDING.md](BUILDING.md#install).

Installing custom firmware is at your own risk.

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
