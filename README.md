# Kids Piano: a 3D-printed, rechargeable 15-key piano

![The finished piano](docs/images/hero.png)

A one-octave piano (A3 to B4, 9 white and 6 black keys) for small hands. It runs on a
rechargeable 18650 cell, charges over micro-USB, and sounds like a little piano instead of a
beeper. Hold two keys and it plays Bach's Prelude in C. It comes with a printable
ring-binder manual with colour-coded songs a child can follow.

Everything is here: the CAD model, ready-to-print 3MF files, the ESP32 firmware, the wiring
diagram and the manual.

| | |
|---|---|
| Size | 176 × 128 × 39 mm (fits the 180 mm bed of a Bambu Lab A1 mini) |
| Brain | LilyGO TTGO T8 (ESP32-WROVER) |
| Sound | MAX98357A I2S amplifier, 3 W speaker, 15-voice synth at 32 kHz |
| Keys | 15 × Gateron KS-9 (MX-style) switches under one printed key piece |
| Power | 18650 Li-ion cell, charged by the T8's own charger over micro-USB |
| Extras | Bach demo, 8 volume levels with a spoken prompt (remembered), low-battery warning |

🎧 [Hear the Bach demo](firmware/bach-prelude-preview.m4a) (rendered by the same synth code
on a computer).

> **Status:** the firmware, wiring, keys and switch plate have been built and tested on real
> hardware. The base has not been test-printed yet, and the speaker, battery-holder and
> power-button pockets use typical sizes. **Measure your parts first** (see
> [Step 9](#step-9-adjust-the-design-to-your-parts)).

---

## Contents

- [How it goes together](#how-it-goes-together)
- [Step 1: Gather the parts](#step-1-gather-the-parts)
- [Step 2: Print the parts](#step-2-print-the-parts)
- [Step 3: Test-fit the switches](#step-3-test-fit-the-switches)
- [Step 4: Wire it up](#step-4-wire-it-up)
- [Step 5: Flash the firmware](#step-5-flash-the-firmware)
- [Step 6: Assemble](#step-6-assemble)
- [Step 7: Play](#step-7-play)
- [Step 8: Print the manual](#step-8-print-the-manual)
- [Step 9: Adjust the design to your parts](#step-9-adjust-the-design-to-your-parts)
- [Files](#files)

---

## How it goes together

![Exploded view](docs/images/exploded.png)

From the bottom up:

1. The **battery hatch** sits flush in the floor with the 18650 holder taped on top. Two
   screws hold it, so you can swap the cell without opening the piano.
2. The **base** holds the T8 board between two rails, the speaker in a fence under the
   grille, and the latching power button in the right wall.
3. The **switch plate** carries the 15 key switches. It sits on 7 posts.
4. The **keys** are one printed piece. Each key is a flexure that springs back on its own.
   A bar along the back locates on 3 pins. The black keys taper towards the top, so a small
   finger pressing a black key doesn't push the white keys beside it. Their front faces lean
   back too: a pressed key tips forward as it goes down, and the slope keeps its front corner
   at least 1.4 mm clear of the white key in front.
5. The **lid** clamps the key bar down and has the speaker grille and a carry handle.

---

## Step 1: Gather the parts

### Electronics

| Qty | Part | Notes |
|---|---|---|
| 1 | LilyGO TTGO T8 V1.8 (ESP32-WROVER-B) | Has its own 18650 charger (TP4054, 0.5 A) and JST PH 2.0 battery socket |
| 1 | MAX98357A I2S amplifier breakout | The common purple board |
| 1 | Speaker, 3 W | The model assumes 70 × 31 × 17 mm. Measure yours. |
| 15 | Gateron KS-9 switches (MX-style, plate mount) | Any MX-compatible plate-mount switch should fit a 14.0 mm cutout |
| 1 | 18650 Li-ion cell, **protected** | The T8 has a fuse but no protection chip |
| 1 | Single 18650 holder with leads | The model assumes 78 × 21.3 mm |
| 1 | JST PH 2.0 two-pin plug with leads | To plug the battery into the T8 |
| 1 | Latching push button, 8 × 8 mm | Self-locking, two legs |
| 2 | 10 kΩ resistors | Pull-ups for IO34 and IO39 |
| | Hook-up wire, solder, heat-shrink | |

### Hardware

| Qty | Screw | Where |
|---|---|---|
| 4 | M3 × 10 countersunk, self-tapping for plastic | Lid to base |
| 7 | M2.5 × 6 or × 8 pan head, self-tapping | Switch plate to posts |
| 2 | M2.5 × 8 pan head, self-tapping | Battery hatch |
| 4 | Stick-on rubber feet, 1–3 mm | Under the base (clears the hatch screw heads) |
| | Double-sided foam tape | Battery holder onto the hatch |

### Filament

PETG was used throughout. Colours:

| Part | Colour |
|---|---|
| Base and battery hatch | **Blue** |
| Lid | **Yellow** |
| Keys | **White and black** (one filament change, not a multi-colour print) |
| Switch plate | Any (it is hidden inside) |

---

## Step 2: Print the parts

![The five printed parts](docs/images/parts.png)

| File | Part | Notes |
|---|---|---|
| `piano-switch-plate.3mf` | Switch plate | Print this first: it's quick and lets you test the switch fit |
| `piano-keys.3mf` | Keys | See the settings below |
| `piano-lid.3mf` | Lid | Flat side down |
| `piano-battery-hatch.3mf` | Battery hatch | Screw-head recesses face the bed |
| `piano-base.3mf` | Base | Floor on the bed. Two small bridges under the hatch screw posts. |

All parts print flat, as exported, without supports.

### The keys (one piece, two colours, no waste)

The keys are one connected print. Each key hangs from a thin 0.8 mm hinge at the back, so
**print them in PETG**: PLA hinges crack.

- **No brim.** It would fill the 0.5 mm gaps between the keys.
- **Elephant-foot compensation on**, for the same reason.
- **Clean the gaps.** Run a craft knife along the gaps around each black key before
  assembly. PETG strings there make a black key drag its white neighbours down with it.
- **One filament change:** the white keys are 6.5 mm tall and the black keys 12.5 mm. In
  Bambu Studio, drag the layer slider to the **first layer above 6.5 mm**, right-click and
  choose *Change filament* (with an AMS) or *Add pause* (without), then load black. Everything
  below is white, everything above is black: the black keys come out black on top, with no
  purge tower and no gluing.

---

## Step 3: Test-fit the switches

Before printing the base, push a few switches into the printed switch plate.

1. They should **click in snugly** and not wobble.
2. Measure from the **top of the plate to the top of the switch stem**. The design uses
   **10.5 mm** (measured on Gateron KS-9). If yours differs by more than about 0.3 mm, change
   `mx_above` in the CAD file ([Step 9](#step-9-adjust-the-design-to-your-parts)) and
   re-export the base. The keys don't change: the posts under the switch plate get taller or
   shorter instead.

---

## Step 4: Wire it up

![Wiring diagram](docs/images/wiring.png)

Each key switch connects one T8 pin to ground. The amplifier takes three I2S wires plus
power from the T8's 5V pin. The battery plugs into the T8's own socket. The latching button
replaces the T8's little slide switch, so the cell still charges while the piano is off.

The full page with notes is [`wiring.html`](wiring.html) (download it and open it in a
browser).

### Every connection

| Group | From | To | Note |
|---|---|---|---|
| Power | Battery + | T8 battery socket + | **Check polarity first** |
| | Battery − | T8 battery socket − | |
| | Power button leg 1 | T8 SW1 pad A | The two pads that join when SW1 is ON… |
| | Power button leg 2 | T8 SW1 pad B | …then leave SW1 OFF |
| Audio | T8 5V | Amp Vin | |
| | T8 GND | Amp GND | |
| | T8 IO25 | Amp LRC | |
| | T8 IO26 | Amp BCLK | |
| | T8 IO27 | Amp DIN | |
| | Amp OUT+ / OUT− | Speaker | **Never connect either to GND** |
| Keys | T8 IO32 | A3 switch | |
| | T8 IO18 | A♯3 switch | |
| | T8 IO33 | B3 switch | |
| | T8 IO14 | C4 switch | |
| | T8 IO5 | C♯4 switch | |
| | T8 IO12 | D4 switch | |
| | T8 IO4 | D♯4 switch | |
| | T8 IO13 | E4 switch | |
| | T8 IO15 | F4 switch | |
| | T8 IO2 | F♯4 switch | |
| | T8 IO22 | G4 switch | |
| | T8 IO34 | G♯4 switch | Needs a 10 kΩ pull-up to 3V3 |
| | T8 IO19 | A4 switch | |
| | T8 SVN (IO39) | A♯4 switch | Needs a 10 kΩ pull-up to 3V3 |
| | T8 IO23 | B4 switch | |
| | All 15 switches, other pin | T8 GND | One bare wire along the row |
| Pull-ups | 10 kΩ | IO34 to 3V3 | |
| | 10 kΩ | SVN (IO39) to 3V3 | |

### Before you switch on

1. **Check the battery plug polarity with a meter.** JST PH leads on battery holders are often
   wired the opposite way round from the T8. Plugging it in reversed can destroy the charger.
2. **Use a protected 18650 cell.** The firmware switches off at 3.3 V, and the cell's own
   protection is the backup.
3. To find SW1's two pads: slide SW1 to OFF, set the meter to continuity, slide SW1 ON and find
   the two pins that connect. Solder the button's legs to those two pins, then slide SW1 back
   to OFF.
4. First test on USB only: you should hear C-E-G-A at power-up.

---

## Step 5: Flash the firmware

The firmware is in [`firmware/kids_piano/`](firmware/kids_piano/). `synth.h` holds the synth
and the Bach demo, and `kids_piano.ino` holds the keys, power and volume logic.

**Arduino IDE**

1. Install the **esp32 by Espressif** boards package (version 3.x or 4.x; tested with 4.0.0).
2. Open `firmware/kids_piano/kids_piano.ino`.
3. Board: **ESP32 Wrover Module**. Port: the T8's USB serial port (CP2104 on V1.8).
4. Upload.

**arduino-cli**

```sh
arduino-cli core install esp32:esp32
arduino-cli compile --fqbn esp32:esp32:esp32wrover firmware/kids_piano
arduino-cli upload  --fqbn esp32:esp32:esp32wrover -p /dev/cu.usbserial-XXXX firmware/kids_piano
```

If no port shows up, try another USB cable: many are charge-only.

At start-up the firmware runs a **self-test** and prints it over serial (115200 baud). Any key
reading "pressed" while you aren't touching it is a wiring fault. Then press each key once
and watch the log. Each key prints its note (`KEY C4 (GPIO14)`), so you can see at once if two
wires are swapped.

If your **G♯ and A♯ keys play each other's note**, their wires (GPIO34 and GPIO39) are swapped.
Set `SWAP_GSHARP_ASHARP` to `1` near the top of `synth.h` instead of re-soldering.

Serial commands: `d` plays the demo, `s` stops it, `v` opens volume mode, `0`–`7` sets a
volume level directly.

---

## Step 6: Assemble

### 6a. Electronics into the base

![Electronics in the base](docs/images/step-electronics.png)

- Slide the **T8** between its rails with the micro-USB port at the hole in the right wall.
- Drop the **speaker** into its fence under the grille, facing up.
- Set the **power button** on its shelf by the right wall, button through the hole, body
  pressed against the wall. Hold it there with a dab of hot glue on the shelf.
- Fix the MAX98357A anywhere near the T8 (foam tape).

### 6b. The battery goes on the hatch

![Battery hatch](docs/images/step-battery.png)

Stick the 18650 holder to the **inside** of the hatch with foam tape. Leave about 10 cm of
slack in the battery leads, so the hatch can come out far enough to swap the cell.

Turn the piano over, set the hatch in the opening and drive the two M2.5 × 8 screws into the
posts. When you open it again later, turn each screw backwards until it drops into its old
thread before tightening it, so the plastic thread doesn't wear out. Stick 4 rubber feet on the
base: they clear the screw heads.

### 6c. Switch plate

![Switch plate](docs/images/step-plate.png)

Clip all 15 switches into the plate **first**, wire them (Step 4), then screw the plate onto
its 7 posts with M2.5 screws. Snug is enough: PETG threads strip.

### 6d. Keys

![Keys](docs/images/step-keys.png)

Lay the key piece on top: the bar at the back drops over the 3 pins, and every key sits just
above its switch stem.

### 6e. Lid

Put the lid on. It clamps the key bar down. Fix it with the 4 M3 × 10 countersunk screws.
Done!

---

## Step 7: Play

| To… | Do this |
|---|---|
| Switch on / off | Press the button on the right side. It plays C-E-G-A when it starts. |
| Play Bach | Hold the **lowest** (A3) and **highest** (B4) keys together for 1 second. Any key stops it. |
| Change the volume | Hold the **lowest key (A3) on its own for 3 seconds**. The piano says *"Volume control"*. Then press a white key: **the low B is quietest, the top B is loudest**, and the A just before it is normal. It plays that note at the new volume and remembers it. Press A3 again, or wait 8 seconds, to cancel. |
| Charge | Plug micro-USB into the right side. It charges even when switched off. |
| Low battery | Below 3.5 V it plays "uh-oh" (A then E) once a minute. Below 3.3 V it plays four falling notes and switches itself off: charge it, then press the button twice. |

---

## Step 8: Print the manual

![Manual cards](docs/images/manual-cards.png)

The [`manual/`](manual/) folder has a 22-card A6 manual for a ring binder: how to use the piano,
where every button is, the volume chart, and **8 songs written as colour-coded sheet music**,
each note in its own rainbow colour with its letter underneath. The songs are *Twinkle Twinkle*, *Mary Had a
Little Lamb*, *Ode to Joy*, *Hot Cross Buns*, *London Bridge*, *Are You Sleeping?*,
*Happy Birthday* and *The Wheels on the Bus*. The last card is a blank one for writing your
own song.

- `kids-piano-manual-A6-duplex.pdf`: A6 cards. Print double-sided, **flip on short edge**.
- `kids-piano-manual-A4-2up-duplex.pdf`: two cards per A4 sheet with crop marks. Print
  double-sided, **flip on long edge**, at **100 %**, then cut.

Each card has two holes on a coloured spine that line up with a standard 2-ring binder
(80 mm spacing).

---

## Step 9: Adjust the design to your parts

The CAD model ([`kids-piano.sc`](kids-piano.sc), made in SolidCraft) is fully parametric.
[`kids-piano-assembly.step`](kids-piano-assembly.step) has the same parts for any other CAD
program. Change a parameter and re-export, and everything that depends on it follows.

| Parameter | Default | What it is |
|---|---|---|
| `mx_above` | 10.5 mm | Switch plate top to switch stem top (measured on KS-9) |
| `mx_cut` | 14.0 mm | Switch plate cutout |
| `spk_l`, `spk_w`, `spk_h` | 70 / 31 / 17 mm | Speaker size: **measure yours** |
| `bat_l` | 78 mm | Battery holder length: **measure yours** |
| `sw_w` | 8.2 mm | Power button body size (shelf and hole) |
| `t8_l`, `t8_w` | 65 / 26 mm | T8 board size |
| `kgap` | 0.5 mm | Gap between white keys |
| `bk_c` | 0.8 mm | Gap around a black key (sides and front; the front face also slopes back 2.6 mm at the top) |
| `flex_t` | 0.8 mm | Key hinge thickness |
| `hc` | 0.2 mm | Battery hatch clearance |
| `kp` | 17.78 mm | White key pitch |

---

## Ordering the case CNC-machined

`cnc/` has one STEP file per machinable part: `cnc-base.step`, `cnc-lid.step`,
`cnc-switch-plate.step` and `cnc-battery-hatch.step`. ABS works well: it machines cleanly and
the same self-tapping screws bite into it. The case colours are blue (base and hatch) and
yellow (lid); check which ABS colours the machine shop stocks, or order a neutral colour and
paint it.

- The **keys are not for CNC**: the 0.5 mm gaps between keys are too fine for a cutter and the
  sloped black-key faces need a 5-axis machine. Print them (PETG), or order them 3D-printed in
  nylon (MJF PA12).
- The base is machined from the top and the bottom, plus one side setup for the micro-USB
  and power-button holes in the right wall. It has no undercuts.
- The case is about 27 mm deep, so the cutter that reaches the floor is about 6 mm thick.
  The base is designed for that: spaces narrower than 6 mm that nothing sits in are filled
  solid (around the corner screw posts, beside the speaker and the handle, between the board
  rails), and inside corners can come out with a radius of up to 3 mm. The area around the
  speaker is solid up to the rim, so the speaker pocket is one plain pocket cut from the top
  with no ledges around it. The speaker pocket and the battery opening have round corner
  reliefs so their parts still seat. The power button
  sits on a plain shelf against the wall, held with hot glue.
- The battery opening in the floor is only 2.4 mm deep, so it can be cut from below with a
  small cutter. The hatch and its opening have matching rounded corners (hatch 1 mm, opening
  1.2 mm, same centres), so the 0.2 mm gap stays even all round and any cutter up to 2.4 mm
  wide works.
- The lid is a 2.5 mm plate with only through-cuts and drilled holes, machined from the top
  and bottom. The key window has 1 mm corner radii; ask for those to stay at or under 1 mm,
  because a rounder corner rubs the outer white keys when they are pressed. Only 1.25 mm of
  lid is left between each front countersink and the key window, so don't overtighten the
  front lid screws.
- The 14 mm switch-plate holes have 0.5 mm corner radii, the usual size for MX-style plates.
  Test-fit one switch in the machined plate before pressing in all 15.
- The battery hatch is opened often, and threads cut into ABS wear out. Brass M2.5 heat-set
  inserts in its two posts last much longer; the holes are not yet sized for them.

---

## Files

```
README.md
piano-*.3mf                  ready-to-print parts (5)
kids-piano.sc                parametric CAD model (SolidCraft)
kids-piano-assembly.step     all parts, STEP
cnc/                         one STEP per part for CNC machining (base, lid, plate, hatch)
wiring.html                  wiring diagram with notes
firmware/kids_piano/         ESP32 firmware (Arduino)
firmware/bach-prelude-preview.m4a
manual/                      user manual: HTML source + print-ready PDFs
docs/images/                 pictures used in this README
tools/render/                three.js page that renders those pictures
```

To re-render the pictures after changing the model: export `kids-piano.glb` (Z up) into
`tools/render/`, put three.js 0.160 in `tools/render/vendor/package/` (`npm pack three@0.160.0`
and unpack it there), serve the folder (`python3 -m http.server`) and open
`render.html#v=exploded` (other views: `hero`, `electronics`, `battery`, `plate`, `keys`,
`part-base`, `part-lid`, `part-keys`, `part-plate`, `part-hatch`).

## Licence

[MIT](LICENSE). The music is in the public domain.
