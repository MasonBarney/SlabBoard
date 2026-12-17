# SlabBoard

A hand-wired, wireless split keyboard running [ZMK](https://zmk.dev) on two nice!nano v2
controllers. 60 keys in two 5×6 grids, an Azoteq trackpad and a nice!view on the left
half, and a rotary encoder plus a 5-way navigation switch on the right.

| | |
|---|---|
| Keys | 60, a full 5×6 grid per half, `col2row` diodes |
| Controllers | 2 × nice!nano v2, split over BLE, left half is central |
| Left half | Azoteq TPS65 trackpad (I²C), nice!view display (SPI) with a custom status screen: both halves' battery, host and split-link state, Bluetooth profile, WPM and layer |
| Right half | DFRobot SEN0235 (EC11) rotary encoder with push button, 5-way navigation switch on its own [breakout board](https://github.com/MasonBarney/SlabBoard-5way-breakout) |
| Lighting | none |

**Wiring it up?** Start with the [wiring reference](docs/README.md). It has pinouts for
both halves, every pin table, and the full interactive
[`wiring-diagram.html`](docs/wiring-diagram.html) (download it and open it in a browser).

## Keymap

Five layers: **Base**, **Lower** (left thumb), **Raise** (right thumb), **Adjust**
(either thumb) and **Mouse**, which comes up on its own when you touch the trackpad.
Keys with a dark tag do something else when held: the base layer's letter keys send
⌘ + that letter on hold.

![Base layer](docs/keymap/base.png)

<details>
<summary><b>Lower</b>: function keys, numbers, arrows, macros</summary>

![Lower layer](docs/keymap/lower.png)
</details>

<details>
<summary><b>Raise</b>: symbols and brackets</summary>

![Raise layer](docs/keymap/raise.png)
</details>

<details>
<summary><b>Adjust</b>: Bluetooth profiles, reset and bootloader</summary>

![Adjust layer](docs/keymap/adjust.png)
</details>

<details>
<summary><b>Mouse</b>: mouse buttons, 5-way scrolling</summary>

![Mouse layer](docs/keymap/mouse.png)
</details>

The keymap lives in [`config/slabboard.keymap`](config/slabboard.keymap); hold-tap
timings and the custom macros are listed in [`docs/keymap.md`](docs/keymap.md). The left
half is built with ZMK Studio support, so you can also remap it live over USB at
[zmk.studio](https://zmk.studio).

## Bill of materials

For the whole keyboard (both halves):

| Qty | Part | Notes |
|---|---|---|
| 2 | nice!nano v2 | One per half. Pins are named as silkscreened (`P0.22`, `P1.15`) throughout the docs |
| 60 | Key switches + keycaps | The matrix doesn't care which; pick your favourite |
| 60 | 1N4148 diodes | One per key, band (cathode) toward the row wire |
| 1 | Azoteq TPS65 trackpad module (IQS5xx) | Left half, I²C. See the [wiring reference](docs/README.md#azoteq-tps65-trackpad--left-half) |
| 1 | nice!view display | Left half, SPI |
| 1 | DFRobot SEN0235 rotary encoder breakout (EC11, 20 detents) | Right half. The push button is a key too |
| 1 | Adafruit 504 5-way navigation switch | Right half |
| 1 | SlabBoard 5-way breakout PCB + 5 × 1N4148WS (SOD-323) + 2 × M2 screws | [Separate repo](https://github.com/MasonBarney/SlabBoard-5way-breakout) with the Gerbers, its own BOM and JLCPCB / PCBWay ordering steps |
| 2 | 3.7 V LiPo battery with JST or bare leads | One per half, soldered to `B+` / `B−` |
| 2 | Small slide switch | On/off, inline on each battery's positive lead |
| 2 | Momentary push button | Reset, `RST` to `GND`, one per half (optional; double-tap to flash) |
| — | 26–28 AWG stranded wire, enamelled or bare wire for rows/columns | |
| — | Case or plate | Not included in this repo |

## Firmware

Pushes that touch `config/**` or `build.yaml` run the ZMK build in GitHub Actions.
Download the `firmware` zip from the run's page under the **Actions** tab. It holds:

| File | Flash to |
|---|---|
| `slabboard_left nice_view…uf2` | the left half (central, with the trackpad and nice!view) |
| `slabboard_right…uf2` | the right half |
| `settings_reset…uf2` | either half, to wipe stored Bluetooth bonds |
| `slabboard_left_debug.uf2` | only for trackpad debugging: the left half with USB logging, not for daily use |

To flash, double-tap reset on a half so it mounts as a USB drive, then copy the matching
`.uf2` onto it.

**Flash both halves from the same workflow run.** ZMK and the trackpad driver are pinned
to exact revisions in `config/west.yml`, because a split whose halves were built against
different ZMK versions may refuse to pair. If the halves won't pair, flash
`settings_reset` to each, then flash the real firmware back.

### Trackpad driver

The TPS65 is driven by the `azoteq,iqs5xx` ZMK module, pinned in `config/west.yml` to
[a fork](https://github.com/MasonBarney/zmk-driver-azoteq-iqs5xx) of
[AYM1607/zmk-driver-azoteq-iqs5xx](https://github.com/AYM1607/zmk-driver-azoteq-iqs5xx)
that fixes an init race (the RDY interrupt could fire while the configuration was still
being written, so axis settings sometimes didn't stick).

## Repository layout

| Path | What's there |
|---|---|
| `config/slabboard.keymap` | The keymap |
| `config/boards/shields/slabboard/` | The shield: matrix, encoder, 5-way, trackpad and display pins, status screen |
| `config/west.yml` | Pinned ZMK and module revisions |
| `build.yaml` | Which targets GitHub Actions builds |
| `docs/` | [Wiring reference](docs/README.md), pinout diagrams, keymap images |

## Related

- [SlabBoard-5way-breakout](https://github.com/MasonBarney/SlabBoard-5way-breakout): the 5-way switch breakout PCB.

## License

MIT, see [LICENSE](LICENSE).
