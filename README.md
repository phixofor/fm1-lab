# fm1-lab

Standalone, firmware-agnostic C99 modules and ideas for the **M-VAVE FM-1** and its open-source firmwares (JIANT, Sloop, etc.).

All code here is **MIT-licensed** — free to adopt, fork, or cherry-pick into any FM-1 firmware.

## Modules

Pure C99, no `libc`, no `malloc`, zero heap, strict sanitizer-verified host unit tests (`-std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined`).

| Module | RAM | What it does | Status |
| :--- | ---: | :--- | :--- |
| **[capture](modules/capture/)** | 2.25 KB | Retrospective MIDI capture ring — keep what you played without REC, take it afterwards | Reference integration host-tested in [phixofor/jiant#1](https://github.com/phixofor/jiant/pull/1) |
| **[markov](modules/markov/)** | 224 B | 1st-order pitch-class + quantized IOI Markov model for call-and-response replies | Reference integration host-tested in [phixofor/jiant#1](https://github.com/phixofor/jiant/pull/1) |
| **[takelink](modules/takelink/)** | 0 B | Compact Base64URL take serializer/deserializer (delta-time varint + running part) | Reference integration host-tested in [phixofor/jiant#1](https://github.com/phixofor/jiant/pull/1) |
| **[scenes](modules/scenes/)** | 16 B | Mute-Scenes (8 slots) with quantized bar-boundary launch and 1-step undo | Standalone module + host tests |
| **[mutate](modules/mutate/)** | 8 B | One-button musical loop variations (ghost hits, octave shifts, late-bar drops, velocity nudges) | Standalone module + host tests |
| **[chords](modules/chords/)** | 12 B | One-finger diatonic chords (`TRIAD`, `SEVENTH`, `SUS2`, `POWER`) with voice leading & strum | Standalone module + host tests |
| **[euclid](modules/euclid/)** | 16 B | 1..64 step Euclidean rhythm generator with pulses, rotation, and O(1) hit lookup | Standalone module + host tests |
| **[morph](modules/morph/)** | 64 B | Octatrack-style Scene A ↔ Scene B parameter crossfader (12 slots, rounded `int32_t` lerp) | Standalone module + host tests |
| **[follow](modules/follow/)** | 12 B | Auto-Follow Bass / Harmony Link (`FOLLOW_ROOT`, `FOLLOW_FIFTH`, `FOLLOW_CHORD`) | Standalone module + host tests |

> **Note on testing:** All 9 modules pass strict host unit tests with ASan + UBSan. The first 3 (`capture`, `markov`, `takelink`) have also been integrated and verified against JIANT's host test suite in [phixofor/jiant#1](https://github.com/phixofor/jiant/pull/1), but have **not** been flashed or tested on physical FM-1 hardware.

## Idea Box

Additional unbuilt ideas live in the **[issues](https://github.com/phixofor/fm1-lab/issues)** (one idea per issue).

| Label | Meaning |
|---|---|
| `feature` | Something to build |
| `research` | Something to find out |
| `hardware` | Needs physical mods or parts |
| `parked` | Good idea, not now |

## Tools

- **[fm1-emu](https://joakimeriksson.github.io/fm1-emu/?fw=sloop&mhz=100)** ([source](https://github.com/joakimeriksson/fm1-emu)): browser emulator of the AC791N chip. Runs real `.fwsc` packages unchanged. Use it to test firmware before flashing. No USB in the browser; starts at 100 MHz vs 240 MHz on hardware.
- **[fm1-custom-fw](https://github.com/aroum/fm1-custom-fw)**: community hub. Catalog of firmwares, tools, reverse engineering and hardware mods.
- **[FM-1-RE](https://github.com/AL-255/FM-1-RE)**: reverse engineering of the stock firmware (USB, audio, boot, storage).
- **[m-vave/fm1_open](https://github.com/m-vave/fm1_open)**: official open SDK from M-VAVE.
