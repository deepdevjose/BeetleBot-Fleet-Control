#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/REMOTE_KEYMAP.md"
# IR remote key map

The remote protocol is NEC. The Keyestudio tutorials document the direction keys and OK as follows:

| Key | Raw code |
|---|---|
| Up | `B946FF00` |
| Down | `EA15FF00` |
| Left | `BB44FF00` |
| Right | `BC43FF00` |
| OK | `BF40FF00` |

The numeric and function-key map currently configured is the common 17-key NEC remote layout:

| Key | Raw code |
|---|---|
| 1 | `E916FF00` |
| 2 | `E619FF00` |
| 3 | `F20DFF00` |
| 4 | `F30CFF00` |
| 5 | `E718FF00` |
| 6 | `A15EFF00` |
| 7 | `F708FF00` |
| 8 | `E31CFF00` |
| 9 | `A55AFF00` |
| 0 | `AD52FF00` |
| * | `BD42FF00` |
| # | `B54AFF00` |

The KE3059 tutorial recommends reading and recording the raw code from each physical remote. The firmware prints received codes so that the map can be confirmed. If a remote variant reports different codes, update `RobotConfig.h`.

Only configured NEC/NEC2 codes are accepted as commands. `[IR FILTER]` logs aggregate rejected frames once per second when noise or unmapped input is received, including the last rejected raw code to help check unmapped keys. Such a log alone does not identify its source.

Keys 1–3 select the original movement shows. The wheels stay stopped in scenes 4 and 5, and in broadcast scene 6. Individually selected robots do two brief pivots at the start of scene 6. While `*` selection is pending, 1–4 select a robot and do not start shows. See [SHOWCASE.md](SHOWCASE.md).
