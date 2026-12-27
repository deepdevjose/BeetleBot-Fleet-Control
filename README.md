# BeetleBot IoT Fleet

BeetleBot Fleet Control System (BFCS) is a local robotics teaching platform. An ESP32-S3 gateway hosts the Wi-Fi access point, browser dashboard and authenticated command router. Four ESP32 robots execute commands, report telemetry and enforce local motion timeouts.

## Hardware

| Component | Target and responsibility |
| --- | --- |
| Gateway | ESP32-S3, 16 MB flash, 8 MB OPI PSRAM; AP, sessions, dashboard and portal OTA |
| BB-001 through BB-004 | ESP32-WROOM-32; motors, sensors, servo, matrix, buzzer and external RGB |
| Gateway indicator | One NeoPixel on GPIO48 |
| Robot RGB | Four external pixels on GPIO14 |

The root sketch is robot firmware. The gateway sketch is `gateway/BFCS_Gateway/`. Do not interchange them. The standalone GPIO48 hardware test is `tools/neo_test/`.

## Setup and first installation

The local build uses Arduino CLI, Arduino-ESP32 3.3.12, Adafruit NeoPixel 1.15.5, ArduinoJson 7.4.3, IRremote 4.7.1 and the Keyestudio HT16K33 library. Python 3 generates embedded assets; host tests additionally use a C++17 compiler and Node.js. Check installed dependencies with `arduino-cli core list` and `arduino-cli lib list`.

For new installations, inspect `python3 tools/provision.py --help` and follow the [commissioning record](docs/bfcs/COMMISSIONING.md). Preserve existing identities. `config/local.json` and `src/fleet/ProvisionedConfig.h` are private and must not be committed.

```bash
# Build gateway firmware and embed the current web interface.
bash tools/build_firmware.sh gateway
arduino-cli board list

# Replace the port with the verified gateway port.
arduino-cli upload \
  --fqbn esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi \
  --port /dev/ttyUSB0 --input-dir build/gateway --verify gateway/BFCS_Gateway
```

Build individual robots with `bash tools/build_firmware.sh 1` (IDs 1–4). Upload the corresponding `build/BB-001` directory to its verified board with `--fqbn esp32:esp32:esp32` and the root sketch. Keep wheels raised during commissioning.

Join the configured gateway Wi-Fi and open `http://192.168.4.1`. Administrator access enables the maintenance panel.

## Administrator OTA

End demonstrations, release assignments and switch off all robots. In **Gateway firmware update**, select `build/gateway/BFCS_Gateway.ino.bin` and choose **Upload and restart gateway**. Keep power connected, then reconnect and sign in after reboot.

The server requires an enabled, unexpired administrator session and validates the request independently of the interface. There is no separate ArduinoOTA uploader. Only the gateway application and its embedded web assets are updated; robot firmware remains USB-based. See [OTA and recovery](docs/OTA.md).

## Gateway LED

| State | Indication |
| --- | --- |
| Boot/AP initialization or initialization fault | Solid red |
| Ready, zero confirmed robots | Pulsing red |
| One robot | Blue |
| Two robots | Blue with increasing white |
| Three robots | Pale blue |
| Four robots | White |

The count follows fresh, confirmed robot telemetry rather than Wi-Fi client count. Disconnections reduce the count.

## Repository structure

| Path | Purpose |
| --- | --- |
| `gateway/BFCS_Gateway/` | S3 entry point, HTTP, authorization, routing, OTA and LED |
| `src/` and `src/fleet/` | Robot controllers, protocol, sessions and demonstrations |
| `web/` and `web/assets/` | Dashboard, translations, OTA controls and media |
| `tools/` | Provisioning, builds, calibration consoles and hardware test |
| `config/` | Local deployment configuration and measured calibration |
| `tests/` and `tests/fakes/` | Host regressions, browser fixtures and hardware substitutes |
| `docs/` | Current architecture, OTA and repository documentation |
| `docs/bfcs/` | Protocol, commissioning and historical test records |
| `Codes/`, `Arduino Code/` | Vendor teaching examples, separate from production sketches |
| `Library/`, `Arduino_Library/` | Vendor libraries and archives |
| `build/`, `output/` | Generated binaries and local evidence |

Directory README files describe contents and subdirectories. Historical documents retain their original language and evidence; new maintenance guides and comments use formal English.

## Development

```bash
bash tests/run_tests.sh
bash tests/run_fleet_tests.sh
node --check web/ota.js
bash tools/build_firmware.sh gateway
```

Read [CONTRIBUTING.md](CONTRIBUTING.md) and [architecture and extensions](docs/ARCHITECTURE.md). Four robots are supported; a fifth requires coordinated provisioning, protocol, UI and calibration changes.

Host tests and compilation do not establish physical acceptance. Validate real OTA reboot, interruption recovery, LED states and robot operation before a release. Historical results apply only to their recorded revisions. The current laboratory HTTP/AP is unencrypted and firmware is unsigned; use a controlled network and keep deployment credentials private.
