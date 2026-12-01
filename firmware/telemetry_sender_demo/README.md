# Telemetry sender demo (STM32)

Sends made-up data from the NUCLEO-G474RE to the
[ESP32 dashboard](../telemetry_dashboard/README.md), so the connection can be
tested without the remote. **It does not use the receiver, servo or motor.**

STM32 -> wire -> ESP32 -> Wi-Fi -> phone

## Status

- [x] PC tests pass: STM32 messages read by the ESP32's decoder, including
      every single-bit error, cut-off messages, out-of-range values and noise
- [x] STM32 and ESP32 programs build
- [x] Tested with both boards connected (2026-12-01): D6 to the ESP32 pin labelled P16 (GPIO16), with shared ground. Arion confirmed moving values on a phone, and that the blue button switches between REMOTE CONNECTED, SIGNAL LOST and NO DATA

## Wiring

| Nucleo | ESP32 |
|---|---|
| D6 (PB10, USART3 TX) | GPIO16 (**P16** on our board; others may say 16, D16, G16, IO16 or RX2) |
| GND | GND |

- Unplug **both** boards before changing wires.
- Power each board from its own USB cable. **Never connect their 5V or 3.3V
  pins together.** Both use 3.3 V signals.
- While they are connected, plug the ESP32 in first and unplug it last, so the
  Nucleo does not drive a pin on an unpowered ESP32. A 1 kOhm resistor in the
  data wire gives extra protection.

## Use

Press the Nucleo's blue button to move to the next state:

| State | LD2 | Dashboard |
|---|---|---|
| 1 (at start-up) | On | REMOTE CONNECTED, moving values |
| 2 | Blinking | SIGNAL LOST |
| 3 (stops sending) | Off | NO DATA |

Messages go out 20 times a second at 115200 baud, 8N1. They also appear on the
ST-LINK USB serial port. The format is described in
`../telemetry_dashboard/telemetry_link.h`. Each one has a CRC-8 checksum and is
marked as demo data, so the dashboard shows **DEMO DATA**.

Run `make` to build and `make test` for the PC tests. See the
[receiver test README](../rc_receiver_test/README.md) for the tools. This
program shares that program's start-up code, registers and CRC.
