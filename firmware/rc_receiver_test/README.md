# RC receiver test

First program for the NUCLEO-G474RE. It reads CRSF from the ER4 receiver and
prints the channels over USB. **It does not control the servo or the motor.**

## Status

- [x] PC tests pass (made-up frames, every single-bit error, noise, lost signal)
- [x] Both versions build with the compiler from STM32CubeIDE 2.2.0
- [x] Self-test run on the Nucleo, 2026-12-01: D8 to D2 at 420000 baud, 415 good frames with no checksum, serial or buffer errors. Switched between `OK` and `SIGNAL LOST` as expected
- [ ] Live CRSF data from the T8L and ER4. First try, 2026-12-01, with the T8L on USB power and no batteries: the T8L kept beeping and restarting, and the ER4 reportedly blinked slowly and then went into Wi-Fi mode. 0 frames, 0 checksum errors and 267 serial errors, all before the first recorded line (probably startup text). Retry with batteries; if it still does not connect, check the pairing ("Overridden" on the Options tab)
- [ ] `SIGNAL LOST` appears when the remote is turned off

## Versions

| Version | Wiring | What it does |
|---|---|---|
| Self-test: `make SELFTEST=1` | Receiver disconnected, D8 (PA9) to D2 (PA10) | Sends itself made-up data for 3 s, stops for 2 s, and repeats |
| Receiver test: `make` | Receiver output 2 (Serial TX) to D2 (PA10), with shared ground | Reads the real receiver; PA9 is not used |

Change wires only while the Nucleo is unplugged. **Never run the self-test with
the receiver's signal wires connected.**

Run the decoder tests on a PC with `make test` (needs `gcc`). `make` and the Arm
compiler come with STM32CubeIDE, in the `tools\bin` folders of its `make` and
`gnu-tools-for-stm32` plugins. Add both to `PATH`. Built files go in `build/`.

## Output

Open the ST-LINK serial port at 115200 baud, 8N1. A new line appears about 10
times a second, showing either:

- `OK ch1=1500 ... ch10=1500`: valid data, in microseconds (about 988 to 2011).
  Signal quality and strength (`LQ`, `RSSI` in dBm) appear once received.
- `SIGNAL LOST`: no valid channel data for 250 ms, or signal quality is 0. Old
  stick values are never shown.

Each line also counts good channel frames (`frames`), failed checksums (`crc`),
serial errors (`uart`) and bytes lost to a full buffer (`dropped`). A few errors
are normal at start-up, because the receiver sends startup text at another speed.

LD2 is on when data is valid and blinks when the signal is lost. The 250 ms limit
is only for bench testing. Choose and test the final limit before driving.

## Design notes

- `crsf.c` has no hardware code, so it can be reused and tested on a PC.
- Only valid channel frames count as a live signal. Signal-quality frames do
  not, because the receiver can keep sending those after losing the remote.
- The chip runs from its internal 16 MHz clock. 420000 baud becomes 421053 (+0.25%).
- Start-up sets `UCPD1_DBDIS` so PA9 / PA10 cannot turn on the PB6 / PB4
  pull-downs (DS12288 p72, note 6).
- It uses registers directly, so ST's G4 firmware library is not needed.
