# Building NOEULIM

The build makes three files in `build/`:

| File | What |
| --- | --- |
| `noeulim.bin` | the firmware app |
| `loader/ota.bin` | the update loader |
| `noeulim.fwsc` | the installable package (app + loader) |

## Prerequisites (macOS)

- Python 3.10+ with Pillow (with raqm), numpy and scipy. On macOS the system Python's Pillow lacks raqm;
  use a venv from Homebrew's Python (`docs/dev-environment.md`) and put its `bin` first on `PATH`
- Docker Desktop. The JieLi toolchain is Linux x86-64 only; the build runs each tool in a
  `linux/amd64` `debian:bookworm-slim` container (Rosetta on Apple silicon). Keep the source
  tree in a folder Docker can share, e.g. under `/Users`.
- The JieLi Linux toolchain (clang 4.0.1 for pi32v2, from JieLi's package server):

  ```
  tools/get_toolchain.sh            # installs to ~/.jieli/toolchain
  ```

- The pinned JieLi AC79 SDK. See [LICENSING.md](LICENSING.md#jieli-package-inputs) for the vendor revision, checksums and license information. The package uses three of its files
  (`cpu/wl82/tools/uboot.boot`, `cfg_tool.bin`, `cfg/eq_cfg_hw.bin`); they are not part of this tree.

  ```
  git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 \
      https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
  ```

- Node.js (optional, for the web tests).
- Emscripten (optional: the browser emulator). The official emsdk works; it needs
  Python 3.10+ on PATH.

On Linux x86-64 the toolchain runs natively and Docker is not needed.

## Build

```
./build.sh
```

`JIELI_TOOLCHAIN` and `AC79_SDK` override the default locations
(`~/.jieli/toolchain`, `~/fw-AC79_AIoT_SDK`).

`./build.sh --release 1.2` makes a release build; the package is `build/noeulim-1.2.fwsc` (identity
`FM-1_4010200`; dev builds are `FM-1_4000000`). Release builds leave out the USB testing tools: `--release`
refuses `ZN_HUD=1`, a release configuration with them does not compile, and it runs `tools/guard_platform.sh` first.

On macOS with podman instead of Docker, put a `docker` script that runs `exec podman "$@"` first
on your PATH. `OM_JOBS` (default 4) limits parallel compiles: a podman machine drops
connections when many containers start at once.

Build option: `OM_CDC=1` adds Felucca's USB serial function (off by default: one plain
MIDI interface).

The build also generates `build/gen/` (the font). It fails if a soft-double routine is linked
(a `double` crept in) and checks the image, RAM and pool sizes.

## Tests

```
tests/run_tests.sh
```

Runs, on the build machine: the platform guard (`tools/guard_platform.sh`); the maths library against
libm; the pitch core (`tuning`, `smooth`, `bend`); the FM6 core; the instrument; the click regression test
and the proof that it fails without smoothing; the no-double check; flash storage; Felucca's update-path
tests against the package; the whole app in the simulator (`tests/scenarios/*.zen`: every scene, mood, knob,
key and save path, with screenshots and audio in `build/scenarios/`); the browser build and the bench exports
in Node; and the Python tools' self-tests.

The platform guard compares the protected platform files with FoMni's commit recorded in `docs/upstream.md`, so
it needs a Git index and the upstream commit objects. From the root of a freshly extracted source archive, first run `git init` and `git add .`. In a clone the index already exists. Fetch the upstream objects before running the release build or tests:

```
git remote add fomni https://github.com/charlesvestal/fm1-fomni
git fetch fomni
```

`host/build_host.sh` builds the simulator alone; `build/host/zen_host SCRIPT OUTDIR` runs one
script (the command list is at the top of `host/zen_host.c`).

## Install

**Before the first flash of your own build**, read FuMi-1's
[flashing-safety notes](https://github.com/cartesive/fumi-1/blob/main/docs/research/03-flashing-safety.md). The
short form:

- The unit reports a known-good identity: `python3 tools/noeulim_install.py --info` (stock V15 is `FM-1_015`;
  NOEULIM is `FM-1_4XXYYZZ`, release X.Y.Z; development builds `FM-1_4000000`; builds before 2026-11-17 `FM-1_971`). Custom firmware expects the unit to have been on stock V15.
- You have the official `FM-1.fwsc` (V15) on your computer; its SHA-256 is
  `db1642b2b6fa5c2cccb11ffd13878068bb28601678d3644049f99dc40e7edb8a`. It is the way home; the installer
  page's "Back to the stock firmware" takes exactly that file.
- For your first build of your own: install an unmodified FoMni build and do one round trip, custom → V15 →
  custom. That proves the toolchain and the packaging before any NOEULIM code is involved.
- Battery charged; a direct USB data cable, no hub; Chrome or Edge; no DAW or other MIDI app open.
- The package comes from a clean tree with `tests/run_tests.sh` green, including the update-path tests
  (`ota-entry`, `update-loader`, `installer`, which need `AC79_SDK`).

The web installer is the `install/` page of the local site (`tools/make_pages.py`).
From the command line
(needs `pip3 install mido python-rtmidi`):

```
python3 tools/noeulim_install.py build/noeulim-1.2.fwsc
python3 tools/noeulim_install.py --info          # identity of the connected FM-1
```

Do not unplug until the installer says Done and the unit has restarted. Then: check the identity, hold
OCT− and OCT+ for 3 s to see the update-mode countdown appear (release before 5 s), and play.

Installing firmware is at your own risk. Hold OCT− and OCT+ for 5 seconds for Felucca's update
mode. Two failed boots in a row put NOEULIM in safe mode (no audio, USB on, installable). If the FM-1 no
longer starts but reaches the chip's update mode (4C4A:8057 on USB), `tools/fm1_rescue.sh` puts stock
firmware back from a Mac; otherwise recovery needs
[FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).

## Releases

`./build.sh --release X.Y` makes `build/noeulim-X.Y.fwsc` with the identity `FM-1_4XXYY00` (1.0 is `FM-1_4010000`).
Run `sh tests/run_tests.sh build/noeulim-X.Y.fwsc` to test that exact package. Ship the matching source archive or source tag and the SHA-256 checksums.
USB IDs: the application enumerates as `1209:4601`. This number is not registered with pid.codes; it was unassigned when chosen, but another device could be given it later. The update loader keeps `1209:0002`, the pid.codes test PID that the FM-1 firmware family's shared update loader uses, so installers that know that loader keep working. Neither ID is universally unique. [pid.codes test PID terms](https://pid.codes/1209/0002/)

Always release a `--release` build: development builds carry the USB test hooks.

## Web tools

From a configured checkout, build the emulator, supply the verified 1.0 release package and serve the generated site on loopback. Open the printed URLs in Chrome or Edge. Installing firmware requires MIDI SysEx permission.

```sh
sh web/emu/build.sh
NOEULIM_REPO=https://github.com/Uendeligh/noeulim-fm1-source python3 tools/make_pages.py build/noeulim-1.0.fwsc 1.0 build/site
PORT=8776 sh tools/serve_site.sh
```

Use `/install/` for installation and `/emu/` to try the firmware in a browser.
