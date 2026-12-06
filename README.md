# SlabBoard

ZMK firmware for the SlabBoard — a hand-wired wireless split keyboard built on two
nice!nano v2 halves.

| | |
|---|---|
| Matrix | 5 rows × 12 columns, 60 keys (full 5×6 grid per half) |
| Diode direction | `col2row` |
| Split | BLE, left half is central |
| Right half | DFRobot SEN0235 (EC11) rotary encoder, nice!view display, 5-way switch on its breakout board |
| Left half | Azoteq TPS65 trackpad (I²C) |
| Underglow | none, this board has no LEDs |

## Building

Pushes that touch `config/**` or `build.yaml` trigger the ZMK build in GitHub
Actions. Grab the `.uf2` files from the run's artifacts under the **Actions** tab.

Two targets are built, both on `nice_nano//zmk`:

| Shield | Extras |
|---|---|
| `slabboard_left` | ZMK Studio over USB (`studio-rpc-usb-uart`) |
| `slabboard_right` | `nice_view` display shield (ZMK built-in) |
| `settings_reset` | ZMK utility image — wipes stored Bluetooth bonds |

**Flash both halves from the same workflow run.** ZMK and its modules are pinned
to exact revisions in `config/west.yml` so that rebuilds stay compatible; a split
whose halves were built against different ZMK versions may refuse to pair, with
nothing in the build log to explain it.

If the halves will not pair, flash `settings_reset.uf2` to each one, then flash the
real firmware back.

To flash, double-tap reset on a half to mount it as a USB drive, then copy the
matching `.uf2` onto it.

## Pinout

Pins are named as they are silkscreened on the nice!nano v2 — raw nRF52840 port
names (`P0.22`, `P1.15`), not Pro Micro D-numbers. For the board itself, see
nicekeyboards' [official nice!nano v2 pinout](https://nicekeyboards.com/static/1788ac663060fd510f4894b286cd97b1/3c492/pinout-v2.png).

| Net | Pins |
|---|---|
| ROW 0–4 | `P0.22`, `P0.24`, `P1.00`, `P0.11`, `P1.04` |
| COL 0–5 (left) | `P0.31`, `P0.29`, `P0.02`, `P1.15`, `P0.09`, `P1.06` |
| COL 6–11 (right) | the same six **reversed**, with `col-offset = <6>` |
| SEN0235 encoder (right) | A `P0.17`, B `P0.20` |
| 5-way switch (right) | breakout hole C (common) → COL 12 `P1.13`; holes 0–4 (up/down/left/right/centre, through the on-board diodes) → ROW 0–4 |
| TPS65 trackpad (left) | SDA `P0.17`, SCL `P0.20`, RDY `P1.11`, RST `P1.13`, 3V3 → `VCC` |

\* `P1.01`, `P1.02` and `P1.07` are plated through-holes set inboard of the two edge
headers rather than on them — ordinary holes, same size, soldered the same way.
| nice!view | SCK `P0.10`, MOSI `P1.01`\*, CS `P1.11` |

The halves are **mirror images**: on each one `P1.06` is the inner (index) column
and `P0.31` the outer (pinky) column. Keymap columns run left to right across the
whole board, so the outer pinky is COL 0 on the left but COL 11 on the right —
which is why the **left** half's list is reversed and the right half's is not.
Verified on hardware, in both directions.

## Trackpad

The Azoteq TPS65 on the left half runs over I²C on `i2c0`, driven by
[AYM1607/zmk-driver-azoteq-iqs5xx](https://github.com/AYM1607/zmk-driver-azoteq-iqs5xx) — an external ZMK module pulled in by `config/west.yml`. Its README lists
the TPS65 as tested. Gesture and tuning options are documented in that module's
`dts/bindings/input/azoteq,iqs5xx-common.yaml`.

`P0.17` and `P0.20` do double duty: I²C on the left half, encoder A/B on the
right. Each half only enables its own.

## Not yet wired up

- **EC12 push switch.** The 5×6 grid is full, so the switch has no matrix position;
  it needs a `zmk,kscan-gpio-direct` plus `kscan-composite` and a 61st keymap entry.
  This table places it on `P1.02` with the rest of revision 1; revision 2 moves it to
  `P0.08`.

## `docs/` describes revision 2, not this firmware

The pin table above matches `config/`, which is **revision 1** — what is built and
working. [`docs/`](docs/) has moved on to **revision 2**: the nice!view relocates to
the left half (a split peripheral cannot show a layer indicator) and the encoder
switch to `P0.08`. The two disagree on purpose until revision 2 is built.

[`docs/`](docs/) has the full wiring reference — rendered pinout diagrams for both
halves, complete pin tables, and the standalone HTML page with the diode/matrix and
battery schematics.

See [`CLAUDE.md`](CLAUDE.md) for the nice!nano silkscreen mapping and build notes.

## Layout

`config/slabboard.keymap` — five layers (Base / Lower / Raise / Adjust / Mouse),
65 bindings each (the last five are the 5-way switch), with an encoder binding per layer.

[`docs/keymap.md`](docs/keymap.md) renders all four layers as grids.

## License

MIT — see [LICENSE](LICENSE).
