# fm1-lab

Ideas and experiments for the M-VAVE FM-1 and its open-source firmwares.

**The idea box is the [issues](https://github.com/phixofor/fm1-lab/issues).** One idea per issue.

| Label | Meaning |
|---|---|
| `feature` | Something to build |
| `research` | Something to find out |
| `hardware` | Needs physical mods or parts |
| `next` | Picked to work on next |
| `parked` | Good idea, not now |

Code lands in a fork of the chosen base firmware, with PRs upstream where it fits.

## Tools

- **[fm1-emu](https://joakimeriksson.github.io/fm1-emu/?fw=sloop&mhz=100)** ([source](https://github.com/joakimeriksson/fm1-emu)): browser emulator of the AC791N chip. Runs real `.fwsc` packages unchanged. Use it to test firmware before flashing. No USB in the browser; starts at 100 MHz vs 240 MHz on hardware.
