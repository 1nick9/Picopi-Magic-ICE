# ps2-ice-pico

A port of the **H2O-Improved / Magic ICE** PS2 modchip firmware from the
**SX28 / SX48** to the **RP2040**, written in C with PIO for the bus work.

It is based on the reverse-engineered SX assembly from
[PS2-Magic-ICE-FINAL-REVERSE](https://github.com/1nick9/PS2-Magic-ICE-FINAL-REVERSE),
followed routine by routine (same syncs, strobe counts and patch data), with
mechacon bus timing checked against logic analyser (DSLogic) captures. Comments
in the C sources quote the asm labels they implement.

Mechacon names used here: **SPC** = SPC970 consoles (v1-v8),
**Dragon** = Dragon consoles (v9 and later).

## Untested Console version

v1-2 v4 and v9-11 assumption is will work fine using config for SPC or Dragon mechacon as all that changes is the Patch data utilities same syncs for v1-8 v9+ (v14 extra steps and all tested) safe bet they pooled correctly. Also only pal Dragon tested, jumpers do change region as expected safe bet work though as same patch just different bytes sent and pooled correctly along with a SPC jpn worked no worries.

## Features

- PS2: OSDSYS patch, xcdvdman `CdCheck` patch, PS2 logo patch, mechacon
  region / media unlock (v1-v8 and v9-v14 paths)
- PS1: SCEx injection, PS1 logo patch, PAL Y-fix, NTSC Y-fix on 75k PAL
- DVD: macrovision off / green fix
- Mode select at power-on: PS2, PS1, DEV1 (`mc0:/BOOT/BOOT.ELF`), disable
- Auto-reset into PS1 mode when no PS2 logo is found (F=TR or RSTBUMP)
- Optional solder bridges for region and the 75k PS1 Y-fix

## BOOTMODES

| Item | Bootmode |
|---|---|
| Autoboot/PS2 Mode | Tap reset, will boot. If PS1/DVD will reboot into PS1/DVD mode |
| PS1/DVD | Hold reset 2 seconds from standby (fat till blue eject on) |
| Disable | Hold reset for 4 seconds (stays disabled till put into standby) |
| DEV1 | Hold reset for 4 seconds followed by tap of reset within 10 seconds |

## Which build

| # | Console | Board | Mechacon A | Reset | Drive on the bus |
|---|---|---|---|---|---|
| Dragon 1 | Dragon | RP2040-Tiny | 74HC73 flip-flop | RSTBUMP | F+B and H+I paralleled |
| Dragon 2 | Dragon | RP2040-Tiny | direct | RSTBUMP | F+B and H+I paralleled |
| Dragon 3 | Dragon | Pico / YD-RP2040 | direct | F=TR | B,G,H,I on GPIO pairs |
| Dragon 3.1 | Dragon | Pico / YD-RP2040 | direct | F=TR | as 3, plus solder bridges |
| SPC 1 | SPC | RP2040-Tiny | direct | F=TR | one GPIO per line |

- **Dragon:** the mechacon lines need more than one GPIO to win the bus (at
  least B and I). **3 / 3.1 is recommended** and uses the full Pico.
- **SPC:** one GPIO per line wins the bus, so the small Tiny is enough. F=TR
  needs no add-on circuit, only passive parts.
- The Dragon 1 build may also work on SPC consoles (untested). For full size picopi on SPC follow tiny config just change board (optional to set GPIO pairs)

## Prebuilt firmware

Hold BOOTSEL, plug in USB, copy the `.uf2` to the drive that appears.

| Folder / file | Build |
|---|---|
| `prebuilt/dragon/1_tiny_flipflop_rstbump_parallel_*` | Dragon 1 |
| `prebuilt/dragon/2_tiny_direct_rstbump_parallel_*` | Dragon 2 |
| `prebuilt/dragon/3_pico_*`, `3_yd2040_*` | Dragon 3 |
| `prebuilt/dragon/3.1_pico_*`, `3.1_yd2040_*` | Dragon 3.1 |
| `prebuilt/spc/1_tiny_direct_FeqTR_*` | SPC 1 |

- `_nodebug`: **use this for a normal install.**
- `_debug`: USB serial log, for testing. Logging can slow the CPU enough to
  miss a patch.
- The YD-RP2040 and Pro Micro files are built for 4 MB flash and also fit 16 MB boards.
- All have NTSC PS1 Y-fix on and the H2O dev1 patch.


## Wiring

Letters are the usual Magic ICE / H2O install points.

| Point | RP2040-Tiny | Pico / YD-RP2040 (builds 3, 3.1) |
|---|---|---|
| V U T Q P O N M (BIOS D0-D7) | GP0-GP7 | GP0-GP7 |
| W (BIOS /CE) | GP8 | GP8 |
| R (BIOS /OE) | GP9 | GP9 |
| F | GP10 | GP13 (to TR) |
| B | GP11 | GP14 + GP15 |
| G | GP12 | GP16 + GP17 |
| H | GP13 | GP18 + GP19 |
| I | GP14 | GP20 + GP21 |
| A (direct), or flip-flop /1Q | GP15 | GP22 |
| Flip-flop /1R | GP29 | GP26 |
| RST | GP26 | GP10 |
| Z (eject) | GP27 | GP11 |
| S (SCEx) | GP28 | GP12 |

**RP2040 Pro Micro (builds 3.2):** GP0-GP7 are the BIOS data lines and GP8-GP15
are the mechacon block, so B, G, H and I each get two GPIOs.

| Point | Pro Micro |
|---|---|
| V U T Q P O N M (BIOS D0-D7) | GP0-GP7 |
| B | GP8 + GP9 |
| G | GP10 + GP11 |
| H | GP12 + GP13 |
| I | GP14 + GP15 |
| W (BIOS /CE) | GP16 |
| R (BIOS /OE) | GP21 |
| A (direct), or flip-flop /1Q | GP23 |
| Flip-flop /1R | GP20 |
| F (to TR) | GP22 |
| Y-fix bridge (to GND) | GP26 |
| RST | GP27 |
| Z (eject) | GP28 |
| S (SCEx) | GP29 |
| region JPN / USA bridges (to GND) | GP18 / GP24 (inner pads by the RESET button) |
| status LED | GP17 (on board) |

Join both GPIOs of a pair to the one console point (GP10 and GP11 are the two
corners at the USB end, so G needs a short wire between them). The map is for
the Pro Micro board that has pads for GP0-GP16, GP18 and GP20-GP29 (GP17 is its
LED); it is not the SparkFun Pro Micro RP2040, which has no GP10-GP15. The pins
are in `include/boards/ice_board_rp2040_promicro.h` if you need to move one.
Flash is set to 4 MB (`boards/rp2040_promicro.h`, or
`-DRP2040_PROMICRO_FLASH_MB=16` for a 16 MB board); the same firmware runs on
both. With `ICE_MECH_PAIRS=OFF` the lines are GP8-GP11 only.
`ICE_MECH_PARALLEL` is not available on this board.

**Tiny, Dragon 1 and 2 (paralleled):** join GP10 and GP11 to console **B**,
and GP13 and GP14 to console **I**. GP12 goes to G. Console F and H are not
connected.

**Tiny, SPC 1 (F=TR):** GP10 goes to TR.

**Pico / YD-RP2040 pairs:** join both GPIOs of a pair to the one console point.

**F=TR:** the firmware pulls this line low for the auto-reset into PS1 mode.

**Flip-flop:** original board wiring, A to the 74HC73 clock, with /1Q and /1R
to the GPIOs above.

### Parts used on the IO

| Where | Part |
|---|---|
| W | 3.3 kΩ in series |
| R | 3.3 kΩ in series |
| RST | 33 kΩ in series |
| Z (eject) | 100 nF to ground |
| A on Dragon | direct to the GPIO |
| A on SPC | 1.2 kΩ in series |
| 5 V supply from the console | diode in series |

## Solder bridges (build 3.1)

On the Pico / YD-RP2040 header. They are read once at power-on.

| Bridge | Effect |
|---|---|
| pin 34 (GP28) to pin 33 (GND) | region USA |
| pin 32 (GP27) to pin 33 (GND) | region JPN |
| neither (or both) | region PAL |
| pin 31 (GP26) to ground (pin 28 or 33) | flips the 75k PS1 NTSC Y-fix setting |

- Region bridges affect **v14** (USA / JPN) and **Japanese v7/v8** (JPN bridge
  with a 2002 BIOS uses the v9 mechacon flow). Other consoles take their region
  from the BIOS.
- With the default build the Y-fix is on; the bridge turns it off.
- The Y-fix bridge cannot be used in a paired flip-flop build, where GP26 is
  `/1R`.

## Building

Pico SDK 2.x, arm-none-eabi-gcc, CMake and Ninja, or the Raspberry Pi Pico
VS Code extension. The top of `CMakeLists.txt` lists the full option set for
each build above; copy the line for yours. For example, SPC 1:

```
cmake -S . -B build -G Ninja -DICE_BOARD=waveshare_rp2040_tiny -DMECH_OE_MODE=DIRECT -DRSTBUMP=OFF -DH2O75KJMPERS=OFF -DICE_DIRECT_FILTER=OFF -DICE_FC_LATE_FIRE=OFF -DICE_MECH_PARALLEL=OFF -DICE_MECH_PAIRS=OFF -DICE_REGION_JUMPERS=OFF -DICE_YFIX_JUMPER=OFF
cmake --build build
```

The CMake defaults are for a YD-RP2040 build 3.1 without the debug log. A
build folder remembers old values, so delete it after changing a default.

| Option | Meaning | Default |
|---|---|---|
| `ICE_BOARD` | `pico`, `waveshare_rp2040_tiny`, `yd_rp2040` | `yd_rp2040` |
| `MECH_OE_MODE` | `DIRECT` or `FLIPFLOP` | `DIRECT` |
| `RSTBUMP` | auto-reset drives RESET (OFF = F=TR) | OFF |
| `ICE_MECH_PAIRS` | B,G,H,I on GPIO pairs (Pico / YD) | ON |
| `ICE_MECH_PARALLEL`, `ICE_MECH_PARALLEL_HI` | F with B, H with I (needs RSTBUMP) | OFF |
| `ICE_DIRECT_FILTER` | ignore spikes on A (DIRECT only) | ON |
| `ICE_FC_LATE_FIRE` | still patch a media check seen late | ON |
| `ICE_REGION_JUMPERS` | region solder bridges | ON |
| `ICE_YFIX_JUMPER` | Y-fix solder bridge | ON |
| `NTSCPS1YFIX75K` | NTSC PS1 Y-fix on 75k PAL | ON |
| `ICE_FIXED_REGION` | `JAPv14orv8` or `USAv14`, F=TR, no region bridges | empty |
| `ICE_DEBUG` | USB serial log | OFF |

Timing constants are in `include/config.h`, pin maps in `include/boards/`.

## Stop SCEx after a while

EDIT:
This is experimental config to try and narrow down cause of lens fit on v12, further to below 40 is hit n miss some games booting. some fit prelogo and after. still for the game worked as intended showed cause area is constant flood scex v12 doesn't like least with ps1drv patches currently.

Useful for v12 where lens fits in ps1 mode running ps1, guess seemed to pay off the v12 doesn't like constant scex flood. 40 is what set in test n run fine, till scex burst stops lens will fit. Play with values for your use. Perhaps useful for v3 as noted same alike lens fit with ice (Unable to test currently). Can be set for any model use.

The SX28 sends SCEx for ever once the PS1 logo is patched. `-DICE_PS1_SCEX_STOP_BURSTS=40`
makes the chip stop after 40 bursts (about 10 s) of that and sleep (RESET press or
tray wakes it). Default 0 = never, as the SX28. Counted from the first burst after
the logo patch.

## Debug log

`_debug` builds print over USB serial (any terminal, 115200): build options,
state changes, each sync and patch. Keys: `c` config, `p` pin levels,
`m` mechacon trace, `e` bus timing, `r` reboot.

## Layout

```
CMakeLists.txt     build options and tested configurations
include/           headers, timings, pin maps
pio/               BIOS and mechacon PIO programs
src/               firmware; patch_tables.c is extracted from the asm
tools/             table extractor
prebuilt/          UF2 files
```

## Credits

- The Magic ICE / ICE Final and H2O-Improved authors for the original firmware.
- [PS2-Magic-ICE-FINAL-REVERSE](https://github.com/1nick9/PS2-Magic-ICE-FINAL-REVERSE)
  for the reversed SX28 / SX48 assembly.
- Messiah 2 and fruitchip for reference on RP2040 / CPLD bus handling.
