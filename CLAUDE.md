# SlabBoard — ZMK config

ZMK firmware for the SlabBoard, a hand-wired wireless split keyboard on two
nice!nano v2 halves. One shield, `slabboard`, built as `slabboard_left` and
`slabboard_right`.

## Branch `revision-2`

This branch builds **revision 2** (the wiring in `docs/`): nice!view on the
LEFT half (SCK `P0.10`, MOSI `P0.06`, CS `P0.08`, built as
`slabboard_left nice_view`), no display on the right, the 5-way switch on
`P1.13` (from `five-way-switch`), and the SEN0235 push button on the right's
`P0.08` as keymap position 65 via `zmk,kscan-gpio-direct` + `kscan-composite`
(transform row 5). The revision 2 build's column wiring differs from the
guide, measured 2026-12-07: outer pinky to inner index is P1.06, P0.31, P0.29,
P0.02, P1.15, P0.09 on both halves (the left lists it in that order, the right
reversed). The sections below still describe revision 1 where they
differ. First flashed for a wiring test with the left trackpad and display not
yet connected; the iqs5xx driver fails init cleanly when the pad is absent.

## The shield

Source of truth is `slabboard.dtsi` + `slabboard_{left,right}.overlay`. It matches
the published wiring diagram exactly.

- **Matrix**: 5 rows × 12 cols, **60 keys**, full 5×6 grid per half, no gaps
- **Diode direction**: `col2row` — columns are driven, rows are read with pull-downs
- **Rows** (both halves): `P0.22`, `P0.24`, `P1.00`, `P0.11`, `P1.04`
- **Cols left** (COL 0 outer pinky → COL 5 inner index):
  `P0.31`, `P0.29`, `P0.02`, `P1.15`, `P0.09`, `P1.06`
- **Cols right** (COL 6 inner index → COL 11 outer pinky): the same six pins
  **reversed** relative to the left, plus `col-offset = <6>`.

  The halves are **mirror images**: `P1.06` is the inner column and `P0.31` the outer
  column on both. Keymap columns run left to right across the board, so the outer
  pinky is COL 0 on the left and COL 11 on the right — hence the reversal sits on the
  **left** half. Both directions verified on hardware: reversing the right instead
  made the right hand type backwards, and leaving neither reversed made the left do
  the same.
- **5-way navigation switch** (right only, Adafruit 504): a 7th column, COL 12 on
  `P1.13`, wired to the switch's common; each of the five contacts goes through its
  own diode to one of the shared rows (ROW 0 up, 1 down, 2 left, 3 right, 4 centre).
  One GPIO instead of five, and `P1.13` is spare on the right in both revision 1 and
  revision 2. Keymap positions **60-64**, appended after the 60 keys so existing
  indices did not move; transform is `columns = <13>`. Not yet verified on hardware.
- **Split**: BLE, **left half is central**
- **Encoder** (right only): EC12, A `P0.17` / B `P0.20`; `disabled` in the dtsi,
  enabled in `slabboard_right.overlay`
- **nice!view** (right only): SPI3 — SCK `P0.10`, MOSI `P1.01` (inner through-hole),
  CS `P1.11`. Sharp `ls0xx` memory LCD: chip-select/clock/data only, **no D/C line**
- **Trackpad** (left only): Azoteq TPS65 on `i2c0` — SDA `P0.17`, SCL `P0.20`,
  RDY `P1.11`, RST `P1.13` (active low), address `0x74`,
  `compatible = "azoteq,iqs5xx"`. The Azoteq board has no VCC pad: its `3V3` pad is
  the supply and connects to the nice!nano's `VCC` pin. **No axis flags are set on
  the trackpad node** — the axis is corrected in ZMK instead; see "Trackpad axes"
  below before touching this.
  Free header pins remaining on the left: `P0.06`, `P0.08`, `P0.10`. Driver is the
  external module `AYM1607/zmk-driver-azoteq-iqs5xx`, pinned in `config/west.yml`.
  `P0.17`/`P0.20` are I²C on the left and encoder A/B on the right; each half
  only enables its own.
- **RGB underglow**: none. This board has no LEDs.
- **Keymap**: `config/slabboard.keymap` — 5 layers (Base / Lower / Raise / Adjust /
  Mouse), 65 bindings each (60 keys + the 5-way switch), encoder sensor-binding per layer

## Pinned revisions

`config/west.yml` pins ZMK to `641514a9` and the Azoteq driver to `27321f02` —
the revisions behind the first fully green build. This is deliberate: the two
halves of a split must be built against the same ZMK, and `revision: main`
resolves differently on every build, so rebuilding one half later could pair a
new split protocol against an old one. Bump the pins on purpose, and reflash
**both** halves from the same run when you do.

`build.yaml` also builds ZMK's `settings_reset` utility image. Flash it to a half
to wipe stored Bluetooth bonds, then flash the real firmware back — the standard
fix when split halves will not pair.

### Not yet wired up

- **EC12 push switch.** Revision 1 documents it on the `P1.02` inner hole,
  revision 2 (`docs/`) on `P0.08`. Either way the 5×6 grid is full, so the switch
  cannot live in the existing columns. Cheapest route now: a second extra column
  (one more GPIO, one diode), the same trick the 5-way switch uses on COL 12.

## Other shields here

The right half uses ZMK's **built-in `nice_view` shield**. It attaches to the
`nice_view_spi` label that `slabboard_right.overlay` defines, ships its own
`CONFIG_ZMK_DISPLAY=y`, and — unlike the vendored alternative — has a real peripheral
code path (`widgets/peripheral_status.c`), which matters because the right half is the
BLE peripheral.

Two vendored display shields are still in the tree but **unused**:

- `nice_view_gem` — a custom status screen. **It cannot build on a split peripheral.**
  `widgets/output.c` reads `state->selected_endpoint` unguarded, but `util.h` only
  defines that member `#if !ZMK_SPLIT || ZMK_SPLIT_ROLE_CENTRAL`; and its CMakeLists
  excludes `screen.c` on a peripheral while `custom_status_screen.c` still calls into
  it. It compiles on a central only. Using it here would mean either making the right
  half central or patching the shield.
- `lpm_view` — attaches to an `lpm_view_spi` label that no overlay defines.

## nice!nano v2 pin naming

Manufacturer's pinout (the authority on what each pad is):
<https://nicekeyboards.com/static/1788ac663060fd510f4894b286cd97b1/3c492/pinout-v2.png>

The board silkscreens **raw nRF52840 port names** (`P0.22`, `P1.15`), not Pro Micro
D-numbers. Both dialects address the same physical pin. This repo uses `&gpioN`
throughout — keep it that way.

| Silkscreen | Pro Micro | | Silkscreen | Pro Micro |
|---|---|---|---|---|
| `P0.06` | 1 / TXO | | RAW | — |
| `P0.08` | 0 / RXI | | GND | — |
| GND | — | | RST | — |
| GND | — | | VCC | — |
| `P0.17` | 2 | | `P0.31` | A3 / 21 |
| `P0.20` | 3 | | `P0.29` | A2 / 20 |
| `P0.22` | 4 | | `P0.02` | A1 / 19 |
| `P0.24` | 5 | | `P1.15` | A0 / 18 |
| `P1.00` | 6 | | `P1.13` | SCK / 15 |
| `P0.11` | 7 | | `P1.11` | MISO / 14 |
| `P1.04` | 8 | | `P0.10` | MOSI / 16 |
| `P1.06` | 9 | | `P0.09` | 10 |

Three more GPIO — `P1.01`, `P1.02`, `P1.07` — are brought out as plated through-holes
set inboard of the two edge headers, not on them. They are ordinary holes the same size
as the header ones, so they solder the same way. The small square SWD/SWC contacts beside
them are true surface pads, for programming only. `B+`/`B−` carry the battery and are
through-holes too, but **smaller than the header holes** — thick battery leads will not
pass through them.

**Orientation**: labels are printed on the **bottom**. Read a pinout with the labels
facing you and USB-C pointing away — RAW falls on the left, `P0.06` on the right.
From the component side the columns are mirrored.

`P0.09` and `P0.10` are the nRF52840's NFC pins; they work as GPIO only with
`CONFIG_NFCT_PINS_AS_GPIO=y`, which ZMK's nice!nano board definition sets. `P0.09`
is COL 1 and `P0.10` is the display clock, so both halves depend on it.

## Published artifacts

- [nice!nano Wiring Reference](https://claude.ai/artifact/AWaMrprTjqrM6naaVTb96h)
  — hand-wiring pinouts, bottom view. Mirrors `docs/wiring-diagram.html`, so it
  shows **revision 2**; the `slabboard` shield in `config/` is revision 1.
  (An older short link, `claude.ai/code/artifact/4d036039-…`, points at the same
  artifact but is superseded.)

## Parked designs

`docs/future-ano-build.md` holds a worked-out but **unbuilt** design for putting an
Adafruit ANO navigation wheel on a future revision: pin map, `kscan-composite` plan,
and the encoder maths. It describes no part of this keyboard — do not reconcile
`config/` or the wiring diagram against it. It also carries a short comparison of the
other encoders evaluated (DFRobot SEN0235, Bourns PEC11R, CTS 288, SparkFun BOB-11722),
and a trackpad section on the Azoteq IQS9150: it is a different chip generation from
the IQS5xx (different address space, opposite endianness), so `azoteq,iqs5xx` cannot
drive it, but `Rino1122/zmk-driver-azoteq-iqs915x` can — with the caveat that it
ships a sensor-specific init blob tuned to the PXM0091 module.

## Revision 1 vs revision 2 — docs and config deliberately disagree

`docs/` describes **revision 2**, which moves the nice!view from the right half to
the **left**. `config/` still builds **revision 1**, with the display on the right.
This divergence is intentional: the prototype is built and working as revision 1,
and revision 2 is the planned rebuild. **Do not "fix" the mismatch by syncing one
to the other** without being asked.

Why the display has to move: a split peripheral cannot show a layer indicator.
ZMK's split link carries key-position, sensor, input and battery events from
peripheral to central, and only `INVOKE_BEHAVIOR` plus HID indicators and physical
layout selection back the other way. Layer state never crosses it — verified by
reading `app/src/split/` at the pinned revision. So the display must sit on the
central half, which is the left.

`docs/` also moves the **EC12 push switch** from the `P1.02` inner hole to `P0.08`
on the right half's edge header. `P0.08` is three positions above `P0.17` in the same
column, so SW, both GND legs and A/B form one contiguous run.

Revision 2 pin budget:

- **Left half, 18 of 18 used.** Display on SCK `P0.10`, MOSI `P0.06`, CS `P0.08` —
  the half's last three free header pins. Only `P1.01`, `P1.02`, `P1.07` left.
- **Right half, 14 of 18 used.** 11 matrix + encoder A `P0.17`, B `P0.20`, SW `P0.08`.
  Spare: `P1.13`, `P1.11`, `P0.10`, `P0.06`.

**Correction on the record:** revision 1's use of the inner holes was avoidable, not
forced. Earlier notes claimed the right half's header was full — it was not. With the
matrix and encoder A/B wired it used 15 of 18, leaving `P1.13`, `P0.06` and `P0.08`
free, so MOSI never needed `P1.01` and the switch never needed `P1.02`. Do not repeat
the "header was full" reasoning.

## Trackpad axes: correct them in ZMK, never with the chip's flags

`switch-xy` / `flip-x` / `flip-y` on the `azoteq,iqs5xx` node **do not do what the
binding says** on this TPS65. Measured over three flashed builds, finger direction →
pointer direction:

| `XY_CONFIG_0` written | up → | down → | left → | right → |
|---|---|---|---|---|
| `0x00` (no flags) | up | down | **right** | **left** |
| `0x01` (`flip-x`) | left | right | down | up |
| `0x07` (all three) | right | left | down | up |

`0x00` writes no bits, so that row is the bare mounting. Solving the other two
against it, `flip-x` acts as an **X/Y swap** and all-three as **swap + flip-Y**.
No ordering of flips-and-swap reproduces that, so the documented semantics simply
do not hold here.

Likely cause: the driver writes the bits to `XY_CONFIG_0` (`0x0669`) but reads the
**relative** registers `REL_X`/`REL_Y` (`0x0012`/`0x0014`). Azoteq documents that
config against the absolute coordinates; the relative path does not honour it the
same way.

**So:** leave the trackpad node with no axis properties (`0x00`, the one state whose
behaviour is known) and correct the axis on the input listener:

```dts
input-processors = <&zip_xy_transform INPUT_TRANSFORM_X_INVERT>;
```

Needs `#include <input/processors.dtsi>` and `#include <dt-bindings/zmk/input_transform.h>`.
In `app/src/pointing/input_processor_transform.c` the swap rewrites the event code
first and the inverts are tested against the **post-swap** code — so if a swap is ever
added here, pick the invert for the axis the event ends up on, not the one it started
on. With no swap, `X_INVERT` just negates `INPUT_REL_X`.

### Boot-unstable orientation -- FIXED, was a driver init race

**History: 2 failures in 28 power cycles (1/9, then 1/19) of identical firmware**, with
the pad siliconed down and never moved. The orientation differed *between boots*.

**Root cause**, found by USB logging the init window. `iqs5xx_init()` armed the RDY
interrupt ten lines before calling `iqs5xx_setup_device()`. RDY starts toggling as soon
as the chip boots, and each edge submits `data->work`, whose handler reads registers and
calls `iqs5xx_end_comm_window()` -- concurrently with the config writes, on the same I2C
bus. The handler could close a communication window a write depended on, so config
landed unreliably.

The log showed it directly: the work handler's `Device reset detected` printed **17 ms
before** init's `IQS5xx trackpad initialized`.

**Fix:** move the interrupt enable to after `setup_device()` succeeds.
`MasonBarney/zmk-driver-azoteq-iqs5xx` branch `fix-init-race`, commit `aaab1b3`, pinned
in `config/west.yml`. One statement moved. Worth sending upstream; if merged, point
`west.yml` back at `aym1607`.

**Result: 25 consecutive clean power cycles** (2026-10-14), against a 7.1% prior failure
rate. Taken alone that is suggestive rather than conclusive -- 16% chance of a clean
run of 25 if nothing had changed -- but combined with a log-confirmed mechanism and a
fix that addresses exactly it, the case is good.

**Still true, and the reason the old guidance stands:** before changing any axis
transform, power-cycle and count. A one-off "the axes are wrong" is not a measurement.
Two commits in this repo's history were derived from single bad boots and had to be
reverted.

That also explains the earlier "the flags don't mean what they're documented to mean"
conclusion: the bits very likely mean exactly what Azoteq says, they just did not
reliably arrive. Treat that section below as unreliable -- it was measured one boot at
a time, through the race.

**Not fixed, and the next suspect if orientation ever flips mid-session rather than at
boot:** the work handler acknowledges a runtime `SHOW_RESET` without re-applying any
configuration, so a watchdog reset leaves the chip on factory defaults. The driver
enables `IQS5XX_WDT`. The tell is `Device reset detected` in the log at the moment it
happens.

If it goes wrong again: take a fresh four-direction measurement and solve for the
transform, rather than permuting flags. And mind the ordering trap -- in
`app/src/pointing/input_processor_transform.c` the swap rewrites the event *code*
first and the inverts are tested against the **post-swap** code, so with `XY_SWAP`
set, `X_INVERT` negates what started as the Y value.

## Encoder scroll, trackpad scroll, status screen (2026-12-17)

- **Encoder**: Base scrolls, Lower is volume (swapped at Mason's request). Base
  scroll is a real mouse wheel, `enc_page_scroll` in the keymap, replacing
  Page Up/Down: `ENC_WHEEL_UNITS` wheel units per detent (tune that number).
  It is a dedicated `zmk,behavior-input-two-axis` with a 10 ms period held for
  15 ms, so exactly one report fires per detent. Plain `&msc` in a
  sensor-rotate is timer driven and emits nothing or a variable amount.
- **Trackpad**: `natural-scroll-y` on the node flips two-finger vertical scroll.
  That is the driver negating the delta in software, not an XY_CONFIG_0 bit.
- **nice!view**: SlabBoard's own central screen, `config/boards/shields/slabboard/
  status/` + the shield `CMakeLists.txt`. Rows: L battery + host state, R
  battery + split-link state, BT profiles 1-5 small on one line; then WPM and
  layer. `slabboard_left.conf` sets `CONFIG_NICE_VIEW_WIDGET_STATUS=n` (the stock
  widget's screen would collide) and turns on what it used to select. The R
  battery needs `ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING`; the R link state
  comes from Zephyr BLE conn callbacks filtered on `BT_CONN_ROLE_CENTRAL`, since
  ZMK raises no split-connected event on the central.

## Fixed: the encoder over-triggered 4×

`slabboard.dtsi` had `steps = <30>` and `triggers-per-rotation = <30>`, which fired the
bound behaviour **four times per physical detent**. Now `80` / `20` for the fitted
DFRobot SEN0235 (20 detents), as of the `five-way-switch` branch. Not yet verified on
hardware.

`steps` is **quadrature transitions per revolution — 4 × the detent count**, not the
datasheet's "pulses per revolution." ZMK's config reference calls it *"Number of
encoder pulses per complete rotation,"* which is misleading and has produced wrong
answers more than once.

Derivation from ZMK source, at a revision near the pinned one:

- `app/module/drivers/sensor/ec11/ec11.c` — `val->val1 = (pulses * FULL_ROTATION) / drv_cfg->steps;`
  where the quadrature decoder returns `delta = ±1` per **state transition**, and one
  detent is a full cycle of **4** transitions.
- `app/src/behaviors/behavior_sensor_rotate_common.c` — `int trigger_degrees = 360 / sensor_config->triggers_per_rotation;`

So degrees per detent = `(4 × 360) / steps`, and one trigger per detent requires
`steps = 4 × triggers_per_rotation = 4 × detents`. Corroborated by ZMK's in-tree Kyria
shield: `steps = <80>` with `triggers-per-rotation = <20>`.

Correct values by part:

| Encoder | `steps` | `triggers-per-rotation` |
|---|---|---|
| 20-detent (DFRobot SEN0235, most EC11) | `80` | `20` |
| 24-detent (Bourns PEC11R, Adafruit ANO) | `96` | `24` |

This is separate from, and was masked by, a shorted B channel (`P0.20` stuck low) on
the prototype's first encoder.

## Open questions

- Hardware-verified so far: all 60 matrix keys, the TPS65 trackpad (including axis
  orientation), split pairing, and the nice!view on the right half as revision 1
  wires it. The encoder has never worked correctly — see the `steps` bug below.
- Two other Azoteq drivers were considered: `beekeeb/zmk_driver_azoteq`
  (`azoteq,tps43`, more features including power management, more recently
  maintained, but its defaults are TPS43-tuned) and
  `Ahmed-M-Osman1/zmk-driver-azoteq` (same `azoteq,iqs5xx` compatible as the one
  in use, so the two cannot coexist; its README is still the ZMK module template).
  Switching means changing `config/west.yml` and the node in `slabboard_left.overlay`.
- `nice_nano//zmk` is kept as the board string because that is what the previous
  repo was building with.
- The previous `build.yaml` set `snippet:` twice in one entry (`studio-rpc-usb-uart`
  then `nrf52840-nosd`). YAML keeps only the last, so Studio support was silently
  dropped. This file sets one snippet per entry; `nrf52840-nosd` is not carried over —
  restore it if it was actually needed.

## History

This project started in the `lunar-zmk` repository, where the shield was called
`lunar` and, before that, `paw` (from Bastardkb paw). The `paw` shield described a
different keyboard — 4×6 `row2col` with a PAW3222 trackball on SPI — and was left
behind rather than carried over. That history is still in `MasonBarney/lunar-zmk`.
