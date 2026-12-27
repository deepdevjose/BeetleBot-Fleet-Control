# Historical project overview

Archived reference. Use the root README for current build and maintenance instructions.

Shared Arduino firmware for:

- 2 × Keyestudio KS5002 Beetlebot ESP32 (BB-001 y el reemplazo actual BB-004)
- 2 × Keyes KE3059 Beetlebot ESP32 (BB-002 y BB-003)

The firmware targets the ESP32-WROOM-32 and uses the same documented pin assignment for both kits. Verify each robot's physical board and peripherals before deploying to the whole fleet.

## BFCS: gateway y control Wi-Fi (2026-11-16)

Se añadió una integración Wi-Fi optativa al firmware existente y un firmware independiente para la **placa central adicional**, con dashboard público, sesiones automáticas por navegador administradas por bloqueo/desbloqueo de dispositivos, acceso admin ligero, propiedad exclusiva y seguridad UDP. La asignación actual es BB-001 y BB-004 = KS5002; BB-002 y BB-003 = KE3059. BB-004 fue sustituido el 2026-11-21; su servo en GPIO4 quedó calibrado el 2026-11-23 con pulsos izquierda/centro/derecha de 1831/1430/1023 µs, según la [puesta en marcha](docs/bfcs/COMMISSIONING.md). Los pines y funciones IR originales se conservan.

El gateway actual usa **ESP32-S3-WROOM-1**, flash de 16 MB y PSRAM OPI de 8 MB. Sus LED verde y rojo van a GPIO4 y GPIO5. El script de compilación selecciona este destino para el gateway. La revisión gateway-1.3.0-s3 confirma las reservas, protege contra estados atrasados y recupera conexiones con la misma sesión.

Empiece por la [guía BFCS](docs/bfcs/README.md), la [puesta en marcha](docs/bfcs/COMMISSIONING.md) y el [informe de pruebas](docs/bfcs/TEST_REPORT.md). Credenciales privadas en `config/local.json`; compilación con `bash tools/build_firmware.sh all`. Sin `BFCS_ENABLE_WIFI=1`, el sketch sigue funcionando como firmware IR.

**Estado:** pruebas host aprobadas. Gateway adicional cargado y verificado con sesiones automáticas por navegador, galería con fotografía real, logos transparentes por tema y acceso admin. La verificación física de los cuatro robots y de nueve estaciones permanece pendiente.

## Features

- **Calibrador de ruedas por USB:** mide izquierda/derecha a 45° y 90°, avance y reversa por robot; exporta tiempos y centímetros confirmados para importarlos en Demo. [Abrir y utilizar la herramienta](tools/motion_calibrator/README.md).

- **Demo test individual en Administración:** selecciona un carrito, prueba giros y fases reales de la Demo, ajusta sus tiempos y guarda el perfil por identidad. Los demás pueden estar apagados. [Guía de calibración](docs/bfcs/DEMO.md#demo-test-preparar-un-carrito-cada-vez).
- **Demo de administrador:** presentación coordinada de las cuatro unidades, saludos por parejas, solos con música distinta y cierre I/O/T/♥ con respiración. Incluye modo sin movimiento y tiempos de giro medidos por unidad. [Uso y puesta en marcha](docs/bfcs/DEMO.md).

- Individual control: press `*`, then `1`, `2`, `3`, or `4`.
- Broadcast control: press `#`.
- Manual drive: hold an arrow key; the robot stops automatically when IR repeat frames stop.
- Left/right arrows use a gentler pivot with a 40 ms pause, a 200 ms ramp, and an effective drive limit of 90/255 on each wheel. Straight drive and timed-show motor settings are preserved.
- `OK`: stop motors and cancel a running routine.
- `1`–`6`: showcase scenes with animated matrix, RGB chase, and short original buzzer motifs.
- `1`–`3` keep the original GREETING, SPIN, and DANCE motor steps. `4` and `5` keep the wheels stopped. `6` adds two brief pivots in individual mode and a head-servo wave in broadcast mode.
- `7`, `8`, `9`, `0`: display I, O, T, and heart.
- Matrix reveal animation and heartbeat effect.
- Letter frames are rotated 90° counterclockwise to match the robot's display mounting; the heart keeps its original orientation.
- Symbol persistence using ESP32 NVS (`Preferences`).
- Four SK6812 RGB LEDs and passive buzzer feedback.
- Scene 5 head-servo scan on GPIO4, limited to ±30° nominal from the calibrated forward center, with smooth return on completion or interruption.
- Non-blocking motion and animation state machines.
- NEC/NEC2 protocol, frame-shape, error, key-map, and repeat-context filtering.

Guía de uso para el laboratorio y prueba con el teléfono: [docs/SHOWCASE.md](docs/SHOWCASE.md).

## 1. Arduino IDE prerequisites

Recommended versions:

- Arduino IDE 2.x
- Espressif ESP32 Arduino core **3.3.12** / ESP-IDF5.5.5 for the validated BFCS builds. The vendor lessons use3.1.3; their examples were adapted to this project rather than downgrading the working gateway.
- Board: **ESP32 Dev Module**
- Port: `/dev/ttyUSB0` on the Fedora machine used during setup

Install these libraries through Arduino IDE Library Manager:

1. **IRremote** by Armin Joachimsmeyer (4.x; provides `IRremote.hpp`)
2. **Adafruit NeoPixel**
3. **HT16K33_Lib_For_ESP32** from the Keyestudio resource package

`Arduino.h` and `Preferences.h` are included with the ESP32 Arduino core.

Keyestudio library resources:
- KS5002: https://docs.keyestudio.com/projects/KS5002/en/latest/docs/home.html
- KE3059: https://www.keyesrobot.cn/projects/KE3059/zh-cn/latest/docs/产品介绍.html

## 2. Configure the robot ID

Open `RobotConfig.h` and change:

```cpp
#define ROBOT_ID 1
```

Use one value per physical ESP32:

| Robot | ROBOT_ID | Default display |
|---|---:|---|
| Robot 1 | 1 | I en cada encendido |
| Robot 2 | 2 | O en cada encendido |
| Robot 3 | 3 | T en cada encendido |
| Robot 4 | 4 | Heart |

Compile and upload separately to each robot. Each ESP32 stores its chosen symbol in its own NVS flash. BB-001 starts with **I on every boot**, BB-002 with **O on every boot**, and BB-003 with **T on every boot**, even if another symbol was saved; symbol changes still work during use. BB-004 retains its saved-symbol startup behavior.

## 3. Remote control

| Remote key | Action |
|---|---|
| `*` then `1` | Select robot 1 |
| `*` then `2` | Select robot 2 |
| `*` then `3` | Select robot 3 |
| `*` then `4` | Select robot 4 |
| `#` | Broadcast mode: all four robots respond |
| Up | Forward while held |
| Down | Reverse while held |
| Left | Pivot left while held |
| Right | Pivot right while held |
| OK | Stop motors, cancel show, and silence buzzer (also during selection/standby) |
| 1 | GREETING: original motion + identity reveal, sparkle, melody (4 s) |
| 2 | SPIN: original motion + orbit around identity, melody (4.48 s) |
| 3 | DANCE: original motion + equalizer and bouncing symbols, melody (7.68 s) |
| 4 | IoT signature with scrolling symbols, a double heartbeat, and an ID-ordered fleet reveal (10.88 s) |
| 5 | Forward radar with a ±30° nominal head sweep, animated lock, and winking robot face (12 s) |
| 6 | Factory conveyor intro, scrolling lab name, and fleet finale. Solo mode adds two gentle pivots. Broadcast mode cues the head servos in ID order (30.08 s) |
| 7 | I |
| 8 | O |
| 9 | T |
| 0 | Heart |

After pressing `*`, enter the robot ID within 1.5 seconds. In individual mode, only the selected ID responds. In broadcast mode, every robot that receives the IR frame responds.

Shows run once and restore the manually chosen symbol without writing animation frames to NVS. Arrows, symbol keys, a new show, `*`, `#`, and `OK` interrupt a show. Holding a numeric key does not restart it. Use `#` then `4`, `5`, or `6` for group shows with the wheels stopped. Place the robots in ID order so the reveal spells I / O / T / ♥. IR delivery is best effort. Each robot times its cues from the received command.

`ShowcaseTuning::LAB_MESSAGE` in `RobotConfig.h` contains `SMART MANUFACTURING & AUTONOMOUS SYSTEMS LAB   IOT`. At 80 ms per column, this message lasts about 24 s on the 8×8 display.

The first firmware boot starts in standby: no robot is selected. This avoids unintended motion immediately after power-up.

## 4. Pin map

| Function | ESP32 GPIO |
|---|---:|
| IR receiver | 19 |
| Left motor DIR | 33 |
| Left motor PWM | 26 |
| Right motor DIR | 32 |
| Right motor PWM | 25 |
| HT16K33 SDA | 21 |
| HT16K33 SCL | 22 |
| SK6812 RGB data | 14 |
| Passive buzzer | 2 |
| Head servo (S1) | 4 |

Motor PWM runs at 1200 Hz with 8-bit resolution. Straight drive and the pivots in scenes 1 to 3 use the original raw PWM settings of 150. The left/right arrows and solo scene 6 use `MotorTuning::MANUAL_TURN_PWM = 90` as effective drive on each wheel, reached gradually over 200 ms after a 40 ms stop. Repeated arrow frames continue the same ramp. OK or the manual release timeout cancels it immediately. If a robot's motors differ mechanically, tune `MotorTuning` in `RobotConfig.h` after checking it on the actual floor.

For the manual pivot, reverse raw PWM is `255 - effort`, following the IN/IN behavior explained in [Keyestudio's motor-control tutorial](https://docs.keyestudio.com/projects/KS5002/en/latest/docs/Arduino_C%20Tutorial/Arduino_C_Tutorial.html#project-05-motor-driving-and-speed-control). Reducing raw PWM with direction HIGH would increase reverse drive; the manual ramp uses effective drive instead. The existing forward/reverse and show outputs are preserved.

Head servo uses native LEDC at 50 Hz / 16 bits on reserved channel 6. BB-001 uses the user's measured left/center/right pulses of 1995/1205/500 µs. Every boot commands the center and waits two seconds. Subsequent motion changes at most 11 µs per 40 ms. Normal commands retain a ±30° nominal limit inside the measured pulse bounds. Ultrasonic readings are invalid during startup centering, motion and settling. The servo does not expose physical position feedback, so arrival is estimated by timing. `RadarServoTuning` holds the per-robot defaults and NVS can store a compatible calibration record.

## 5. Important: verify the actual remote codes

Keyestudio documents the NEC protocol and the arrow / OK codes. The numeric/function-key values in `RobotConfig.h` are the common 17-key NEC remote mapping. Remote variants can differ.

The firmware prints accepted raw codes in the Serial Monitor at 115200 baud. Rejected/unmapped frames are counted once per second with the last rejected raw code. Before deploying to all four units:

1. Upload to the KS5002 first.
2. Open Serial Monitor at 115200.
3. Press every key used by this project.
4. Compare the printed hexadecimal values with `IRCode` in `RobotConfig.h`.
5. If a key differs, update only that constant and test again.

Do not assume the remote's plastic colour proves that its internal code table is identical.

## 6. First test procedure

1. Test the KS5002 alone, with its wheels raised or the robot on a clear floor.
2. Select robot 1 with `*` then `1`.
3. Press `7`, `8`, `9`, and `0`; verify the matrix animations and saved identity.
4. Hold each arrow and verify that the robot stops after releasing the key.
5. Press `OK` while moving; verify immediate stop.
6. Test scenes 4 and 5 and broadcast scene 6 for display orientation, sound, and head movement. For the two solo pivots in scene 6, start with wheels raised and verify OK during each pivot. Test scenes 1, 2, and 3 on a clear floor and interrupt each with OK.
7. Power-cycle the robot and verify that its selected symbol persists.
8. Only after the KS5002 passes, upload IDs 2, 3, and 4 to the KE3059 robots.

## 7. Safety and limitations

- The 320 ms manual-motion watchdog assumes the remote sends NEC repeat frames while a key is held. Verify this on the actual remote. If necessary, adjust `MANUAL_RELEASE_TIMEOUT_MS`.
- Repeats must follow an accepted command, match its decoded address/command, and arrive no more than 220 ms apart. Rejected frames disarm repeat continuation; release and press the arrow again if noise interrupts a hold.
- Filtering prevents malformed/foreign frames from refreshing movement. It cannot recover IR commands hidden by optical saturation, nor distinguish interference that exactly mimics valid NEC traffic. See the phone test in the showcase guide.
- Infrared is line-of-sight and one-to-many. In broadcast mode, all robots in range can execute the same command.
- Individual selection is a software filter, not a hardware pairing mechanism.
- There are no wheel encoders in this control loop. Routine distances and rotations are time-based and must be calibrated on the actual floor.
- The firmware does not provide collision avoidance or coordinated trajectory planning.
- Use the correct 18650 battery polarity and the robot's intended power path. Avoid repeated abrupt direction reversals at high speed.
- Test one robot at a time before enabling broadcast mode.

## 8. Validation status

The source is based on Keyestudio's documented ESP32 pin assignments, DRV8833 motor control, HT16K33 matrix API, SK6812 RGB, buzzer, and NEC IR receiver examples.

The current showcase firmware compiled on 2026-11-09 for **ESP32 Dev Module** with Arduino-ESP32 **3.3.12**, IRremote **4.7.1**, Adafruit NeoPixel **1.15.5**, and the installed Keyestudio HT16K33 library.

The sketch-local `arduino.h` compatibility header fixes the Keyestudio library's lowercase include on Linux. Its integer-type macros are contained in `MatrixController.h`; system libraries were not edited.

Run software checks and compile without uploading:

```bash
bash tests/run_tests.sh
arduino-cli compile --fqbn esp32:esp32:esp32 .
```

Host tests exercise the sketch with simulated peripherals for IDs 1–4. They cover selection, broadcast, all six scenes, solo pivots and their cancellation, broadcast servo slots and stationary wheels, the motion watchdog, identity persistence, servo limits and return, and `millis()` rollover.

The previous version was uploaded to robot 1 on 2026-11-06. This revision is pending upload and a physical run with the fleet.
