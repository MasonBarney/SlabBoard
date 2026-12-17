# SlabBoard keymap

Drawn from [`config/slabboard.keymap`](../config/slabboard.keymap): five layers, 66
positions each (60 keys, the 5-way switch at 60–64 and the encoder's push button at 65).
Keys with a dark tag do something else when held. Dashed keys (`▽`) fall through to the
layer below. ⌘ is Gui, ⌥ is Alt, ^ is Ctrl.

| Layer | Reached by |
|---|---|
| Base | default |
| Lower | hold Lower, left thumb |
| Raise | hold Raise, right thumb |
| Adjust | hold Adjust, left thumb |
| Mouse | touch the trackpad, or hold Mouse, right thumb |

## Base

![Base layer](keymap/base.png)

## Lower

![Lower layer](keymap/lower.png)

## Raise

![Raise layer](keymap/raise.png)

## Adjust

![Adjust layer](keymap/adjust.png)

## Mouse

![Mouse layer](keymap/mouse.png)

## Encoder and 5-way switch

| Layer | Encoder turn | Encoder press | 5-way |
|---|---|---|---|
| Base | mouse wheel scroll | Mute | arrows, Enter in the centre |
| Lower | volume up / down | ▽ | ▽ |
| Raise | next / previous track | ▽ | ▽ |
| Adjust | brightness up / down | ▽ | ▽ |
| Mouse | scroll | ▽ | scroll in each direction, middle click in the centre |

## Hold behaviours

The keys with a dark tag in the pictures. Tap sends the main legend; hold sends this instead.

| Binding | Tap | Hold |
|---|---|---|
| `&mt LG(Y) Y` | `Y` | `G-Y` |
| `&mt LG(U) U` | `U` | `G-U` |
| `&mt LG(I) I` | `I` | `G-I` |
| `&mt LG(O) O` | `O` | `G-O` |
| `&mt LG(A) A` | `A` | `G-A` |
| `&mt LG(F) F` | `F` | `G-F` |
| `&mt LG(Z) Z` | `Z` | `G-Z` |
| `&mt LG(X) X` | `X` | `G-X` |
| `&mt LG(C) C` | `C` | `G-C` |
| `&mt LG(V) V` | `V` | `G-V` |
| `&mt LG(B) B` | `B` | `G-B` |
| `&mt LG(RET) RET` | `ENT` | `G-ENT` |
| `&mt LA(LEFT) LEFT` | `<-` | `A-<-` |
| `&mt LA(RIGHT) RIGHT` | `->` | `A-->` |

## Custom behaviours

| Shown as | Name | Kind |
|---|---|---|
| Bksp / ⇧ Del | `&bspc_del` | mod-morph |
| Caps in Chrome | `&cap_in_Chrome` | macro |
| Paste plain | `&paste_unformatted_word` | mod-morph |

## Hold-tap timing

Applied globally to every `&mt` and `&lt` in the keymap.

| Behaviour | Settings |
|---|---|
| `&mt` | tapping-term-ms = <275>; flavor = "tap-preferred"; quick-tap-ms = <200>; require-prior-idle-ms = <150> |
| `&lt` | tapping-term-ms = <275>; flavor = "tap-preferred" |

## Changing it

The left half builds with ZMK Studio enabled (`studio-rpc-usb-uart`), so you can plug
it in over USB, open [ZMK Studio](https://zmk.studio) and remap live without
rebuilding. Studio writes into the keyboard's own settings and does **not** change
this repository - edit `config/slabboard.keymap` for changes you want kept here.
