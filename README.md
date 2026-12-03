# fm1-lab

Ideas and experiments for the M-VAVE FM-1 and its open-source firmwares.

**The idea box is the [issues](https://github.com/phixofor/fm1-lab/issues).** One idea per issue.

| Label | Meaning |
|---|---|
| `feature` | Something to build |
| `research` | Something to find out |
| `hardware` | Needs physical mods or parts |
| `parked` | Good idea, not now |
| `h1` | Before the FM-1 arrives (no hardware) |
| `h2` | First week with the FM-1 |
| `h3` | Later, depends on earlier work |
| `type-1` | Hard to reverse: slow down, back up, ask Philip |

Code is built as standalone modules that fit any FM-1 firmware, offered upstream where it fits (#6). Work in progress: [phixofor/jiant](https://github.com/phixofor/jiant) (fork of JIANT, branch `capture`).

## Modules

Open (MIT), portable C99, each with a README on how to use it in your own firmware.

- **[Capture](modules/capture/)**: keep what was played without REC, take it afterwards (#1).

## Dock

A 3D-printed sofa dock for the FM-1 + TrimUI Brick, with device models: [dock/](dock/) (#30).

## Tools

- **[fm1-emu](https://joakimeriksson.github.io/fm1-emu/?fw=sloop&mhz=100)** ([source](https://github.com/joakimeriksson/fm1-emu)): browser emulator of the AC791N chip. Runs real `.fwsc` packages unchanged. Use it to test firmware before flashing. No USB in the browser; starts at 100 MHz vs 240 MHz on hardware.
- **[fm1-custom-fw](https://github.com/aroum/fm1-custom-fw)**: community hub. Catalog of firmwares, tools, reverse engineering and hardware mods.
- **[FM-1-RE](https://github.com/AL-255/FM-1-RE)**: reverse engineering of the stock firmware (USB, audio, boot, storage).
- **[m-vave/fm1_open](https://github.com/m-vave/fm1_open)**: official open SDK from M-VAVE.
