# SlabBoard wiring reference

Hand-wiring pinouts for the two nice!nano v2 halves, matching the board as built and
the firmware in [`config/`](../config). Pins are named as they are silkscreened on the
board: raw nRF52840 port names (`P0.22`, `P1.15`), not Pro Micro D-numbers.

[`wiring-diagram.html`](wiring-diagram.html) in this folder is the full interactive
page, with the diode/matrix schematic, the 5-way breakout wiring, a back-side drawing
of the encoder breakout, and the battery, switch and reset wiring. GitHub shows HTML as
source rather than rendering it, so download it and open it in a browser.

For the key layout rather than the wiring, see [`keymap.md`](keymap.md).
[`future-ano-build.md`](future-ano-build.md) holds research for a possible future
revision; it describes no part of this keyboard.

### 📌 Manufacturer's pinout

**[nice!nano v2 official pinout → `pinout-v2.png`](https://nicekeyboards.com/static/1788ac663060fd510f4894b286cd97b1/3c492/pinout-v2.png)**
is nicekeyboards' own drawing and the authority on what each pad is. The diagrams here
are redrawn to show *this keyboard's* signal assignments on top of that pinout; they do
not replace it. Open both side by side before soldering, and if they ever disagree, the
manufacturer's wins.

> **Both diagrams are drawn from the BOTTOM of the board.** The nice!nano prints its pin
> labels on the underside, so this is the face you read while soldering. To line a board
> up: labels facing you, USB-C pointing away. RAW then falls on the left and `P0.06` on
> the right. From the component side, mirror everything left-to-right.

## Legend

| Colour | Signal |
|---|---|
| 🔴 red | matrix row |
| 🔵 blue | matrix column |
| 🟣 purple | I²C, trackpad |
| 🟢 green | SPI, display |
| 🟠 orange | encoder |
| ⚫ dark | power / reset / ground |
| ⚪ grey (dashed) | spare, unused |

## Left half: BLE central, trackpad and display

![Left half pinout](pinout-left.svg)

## Right half: encoder and 5-way switch

![Right half pinout](pinout-right.svg)

## Pin tables

### Key matrix: 5 × 6 per half, `col2row`

Rows are the same five pins on both halves:

| Net | Silkscreen | ZMK devicetree |
|---|---|---|
| ROW 0 | `P0.22` | `&gpio0 22` |
| ROW 1 | `P0.24` | `&gpio0 24` |
| ROW 2 | `P1.00` | `&gpio1 0` |
| ROW 3 | `P0.11` | `&gpio0 11` |
| ROW 4 | `P1.04` | `&gpio1 4` |

Columns use the same six pins on both halves, as mirror images: `P1.06` is the outer
(pinky) column and `P0.09` the inner (index) column on each. Column numbers follow the
firmware, running left to right across the whole board:

| Position | Left half | Right half | ZMK devicetree |
|---|---|---|---|
| outer pinky | COL 0 | COL 11 | `P1.06` · `&gpio1 6` |
| | COL 1 | COL 10 | `P0.31` · `&gpio0 31` |
| | COL 2 | COL 9 | `P0.29` · `&gpio0 29` |
| | COL 3 | COL 8 | `P0.02` · `&gpio0 2` |
| | COL 4 | COL 7 | `P1.15` · `&gpio1 15` |
| inner index | COL 5 | COL 6 | `P0.09` · `&gpio0 9` |

If you wire your columns in a different order, nothing breaks: reorder `col-gpios` in
`slabboard_left.overlay` and `slabboard_right.overlay` to match, outer pinky first on
the left and inner index first on the right.

### nice!view display: left half

| Pad | Silkscreen |
|---|---|
| VCC | VCC |
| GND | GND |
| SCK | `P0.10` |
| MOSI | `P0.06` |
| CS | `P0.08` |

The display sits on the left because the left half is the BLE central, and a split
peripheral never learns the active layer, so it couldn't show one. This fills the left
half's last three free header pins: 18 of 18, with only the `P1.01`, `P1.02` and
`P1.07` inner through-holes left.

The nice!view is a Sharp memory-in-pixel LCD (`sharp,ls0xx`). It takes chip-select,
clock and data only: **there is no D/C line to wire.**

### Azoteq TPS65 trackpad: left half

Pads listed in silkscreen order, top to bottom, as they appear on the Azoteq board. It
has no pad called VCC: `3V3` **is** the supply, and the nice!nano's `VCC` pin is its
regulated 3.3 V rail, so those two connect together.

| Azoteq pad | nice!nano |
|---|---|
| RDY | `P1.11` |
| RST | `P1.13` |
| GND | any GND |
| **3V3** | **`VCC`** |
| SCL | `P0.20` |
| SDA | `P0.17` |

`SCL` and `SDA` are the last two pads and easy to transpose: **SDA is `P0.17`, SCL is
`P0.20`**. Swapped, the bus is simply dead with no other symptom. `GND` and `3V3` are
adjacent pads; check that continuity between them reads open before powering up.

The IQS5xx runs at 1.65–3.6 V, so nothing on this board should ever see 5 V. Confirm
the breakout has I²C pull-ups on SDA/SCL (Azoteq's own boards normally do); if not, fit
4.7 kΩ from each line to 3.3 V, since the bus runs at 400 kHz. The pad sits at I²C
address `0x74` on `i2c0`.

### DFRobot SEN0235 encoder: right half

The SEN0235 is an EC11 encoder on a small breakout with five pads. The board wires the
encoder's common and the button's return to its GND pad internally.

| SEN0235 pad | nice!nano |
|---|---|
| VCC | `VCC` (3.3 V, not `RAW`) |
| GND | any GND |
| A | `P0.17` |
| B | `P0.20` |
| C (push button) | `P0.08` |

`P0.08` sits three positions above `P0.17` in the same header column, so the whole
encoder harness lands in one contiguous run. It has 20 detents, so the firmware uses
`steps = <80>` and `triggers-per-rotation = <20>`. The push button is read directly on
`P0.08` and appears in the keymap as position 65.

If you mount the encoder knob-side up, you only see the back of the breakout while
wiring, where the pad order reads **C · B · A · GND · VCC** left to right.
`wiring-diagram.html` has a back-view drawing and a meter check for finding each pad
without the print. Swapping A and B only reverses the scroll direction; swapping VCC and
GND is the mistake to avoid.

### 5-way switch breakout board: right half

The Adafruit 504 5-way switch mounts on its own small breakout board, with its five
1N4148WS diodes on the underside, so no diodes are hand-wired for it. Board files, BOM
and ordering steps are in the
**[SlabBoard-5way-breakout](https://github.com/MasonBarney/SlabBoard-5way-breakout)**
repository. It connects through six plated holes along its bottom edge, printed
`0 1 2 3 4 C`:

| Hole | On the board | nice!nano | Direction (as built) |
|---|---|---|---|
| C | switch common (pin 4) | `P1.13`, its own wire (COL 12 in the firmware) | |
| 0 | pin 1 through D1 | ROW 0 `P0.22` | down |
| 1 | pin 2 through D2 | ROW 1 `P0.24` | right |
| 2 | pin 3 through D3 | ROW 2 `P1.00` | up |
| 3 | pin 5 through D4 | ROW 3 `P0.11` | left |
| 4 | pin 6 (centre press) through D5 | ROW 4 `P1.04` | centre |

Each row hole can join its row anywhere along the row wire; the nearest key's row joint
is usually the shortest run. Use 26–28 AWG stranded wire. The firmware reads the five
contacts as keymap positions 60–64. Directions depend on how the breakout is turned in
your case: if yours differ, fix them in the keymap rather than rewiring. After this the
right half uses 15 of 18 header pins and leaves `P1.11`, `P0.10` and `P0.06` spare.

### Power and reset: both halves

| Function | Pad |
|---|---|
| Battery +/− | `B+` / `B−` (small holes) |
| On/off switch | inline on the battery's positive lead |
| Reset button | RST → GND |

## Before you solder

- **Verify the silkscreen against your own boards** and against the
  [official pinout](https://nicekeyboards.com/static/1788ac663060fd510f4894b286cd97b1/3c492/pinout-v2.png).
  Clones and older revisions have shipped with shifted or mislabelled pads. Beep out a
  pin or two first.
- **`P0.09` and `P0.10` are the nRF52840's NFC pins.** They only work as GPIO with
  `CONFIG_NFCT_PINS_AS_GPIO=y`, which ZMK's nice!nano board definition sets. `P0.09` is
  the inner column and `P0.10` is the display clock, so both halves depend on it.
- **Everything is on edge-header pins.** `P1.01`, `P1.02` and `P1.07` stay spare. They
  are ordinary plated through-holes, the same size as the header ones, set inboard of
  the two edge rows; solder them like any other pin if you use them. The small square
  SWD/SWC contacts beside them *are* surface pads, for programming; leave them.
- **Test the 5-way breakout before wiring it in.** Multimeter in diode mode, red probe
  on hole C, black on a row hole: OL until you hold the matching direction, then about
  0.5–0.7. Note which direction lights which hole.
- **Thick battery wire will not fit `B+`/`B−`.** Those two holes are smaller than the
  header ones. Tin the ring around the hole and the lead, solder the wire flat against
  it, and anchor the wire so nothing tugs the joint. Cleaner still, solder a short thin
  pigtail to the hole and splice the thicker lead to that under heat-shrink. Current is
  small (the charger runs around 100 mA and the keyboard idles in the tens), so a thin
  conductor costs nothing.
- **Diode direction must be consistent across all 65 matrix switches** (60 keys plus the
  5-way's five contacts, whose diodes are on the breakout) and must match
  `diode-direction = "col2row"`: band (cathode) toward the row wire.
