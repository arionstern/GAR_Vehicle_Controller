# Telemetry dashboard (ESP32)

The ESP32 creates a Wi-Fi network and shows the car's data on a web page.
**It only displays data. It cannot control the car.**

STM32 -> serial -> ESP32 -> Wi-Fi -> phone or laptop

It reads messages from the STM32 on **GPIO16** and ignores any that are damaged
or out of range. See the [STM32 sender demo](../telemetry_sender_demo/README.md)
for the wiring. Made-up data is labelled **DEMO DATA**.

To run the ESP32 alone with its own made-up data, set `STANDALONE_DEMO` to
`true` in `telemetry_dashboard.ino`.

## Status

- [x] PC tests of the state rules, JSON and demo data pass
- [x] All four page states checked in a browser with a stand-in server
- [x] Builds for the ESP32 (ESP32 Dev Module, add-on 4.0.0), uses 75% of program space
- [x] Standalone demo works on the ESP32 (2026-12-01): the upload was verified, its serial output showed the Wi-Fi and page address, and Arion confirmed that the demo dashboard works. Board: ESP32-D0WD-V3, revision 3.1
- [x] Version that reads the STM32 builds, and its decoder passes the PC tests
- [x] Shows demo data from the STM32 over the wire (2026-12-01)
- [ ] Shows real data from the remote

## Page states

| State | Meaning |
|---|---|
| REMOTE CONNECTED | Data is up to date and the STM32 has a good remote signal |
| SIGNAL LOST | The STM32 is sending data, but has lost the remote's signal |
| NO DATA | The ESP32 has had no update for 500 ms |
| DISCONNECTED | The page cannot reach the ESP32 |

Car data appears only when the state is **REMOTE CONNECTED**. The standalone demo repeats every 14 s:
8 s REMOTE CONNECTED, 3 s SIGNAL LOST, then 3 s without updates. NO DATA appears after the
first 0.5 s without updates.

When the remote is not connected, the main values show `--` and the slider dots
are hidden. Smaller gray text shows the last good readings and their age. These
are saved only by the open page, so reloading it clears them. They are for
display only and are never used for control.

## Set up

1. Install **esp32 by Espressif Systems** 4.0.0 in Arduino IDE.
2. Copy `config.example.h` to `config.h` and choose a Wi-Fi password. Git
   ignores `config.h`. **Never commit it.**
3. Open `telemetry_dashboard.ino`. Choose the **ESP32 Dev Module** board and the
   ESP32's COM port, then upload.
4. Join the **GAR-Telemetry** Wi-Fi and open `http://192.168.4.1`. This network
   has no internet.

Our board has an ESP-32D module and a CP2102 USB chip, which needs the Silicon
Labs CP210x driver on Windows.

## Radio note

This Wi-Fi and the car's ExpressLRS radio both use 2.4 GHz. The Wi-Fi power is
set low to reduce interference, but this has not been tested. Before driving,
test the remote's range and signal quality with the dashboard both on and off.

## Files

- `telemetry.h`: data, state rules and demo data (no ESP32 code)
- `telemetry_link.h`: reads and checks STM32 messages (no ESP32 code)
- `page.h`: the web page
- `telemetry_dashboard.ino`: Wi-Fi and web server
- `tests/`: PC tests
