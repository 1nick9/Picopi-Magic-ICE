/*
 * ice_board_rp2040_promicro.h - pin map for the RP2040 "Pro Micro" board with
 *                               USB-C, W25Q128 flash and a blue LED on GP17.
 *                               Selected with -DICE_BOARD=rp2040_promicro.
 *
 * Pads on this board: GP0..GP16, GP18, GP20..GP29.  GP17 is the on-board LED
 * (no pad), GP19 is not brought out.  GP10 and GP11 are the two corners at
 * the USB end, GP12..GP16 are down the left edge, GP18 / GP24 / GP25 are inner
 * pads (GP18 and GP24 sit next to each other by the RESET button).
 *
 * Layout: GP0..GP7 = BIOS data, GP8..GP15 = the mechacon block.
 * The mechacon block is 8 GPIOs wide so every line can be doubled
 * (ICE_MECH_PAIRS, "parallel allowance"):
 *
 *   ICE_MECH_PAIRS=ON  (build 3 / 3.1 style, F=TR)
 *       B GP8+GP9    G GP10+GP11    H GP12+GP13    I GP14+GP15
 *       first GPIO of each pair is the one that is read; solder both GPIOs
 *       of a pair to the one console point (GP10 and GP11 are at opposite
 *       corners, so G needs a short wire between them).
 *   ICE_MECH_PAIRS=OFF
 *       B GP8   G GP9   H GP10   I GP11     (GP12..GP15 unused)
 *
 *   Magic ICE pad   SX28 pin   GPIO
 *   V..M (D0-D7)    rc.0-7     GP0..GP7
 *   B,G,H,I         rb.4-7     GP8..GP15 (see above)
 *   W   (BIOS CE)   rb.1       GP16   left edge, below GP15
 *   R   (BIOS OE)   ra.0       GP21   bottom-left corner
 *   A   (CDDVD OE)  ff CLK     GP23   (DIRECT)
 *   /1Q             ra.1       GP23   (FLIPFLOP)
 *   /1R             ra.3       GP20   (FLIPFLOP only, free in DIRECT)
 *   F   (F=TR out)  rb.0       GP22
 *   Y-fix bridge               GP26   (to GND)
 *   RST             rb.2       GP27
 *   Z   (eject)     rb.3       GP28
 *   S   (SCEx)      ra.2       GP29
 *   region JPN / USA           GP18 / GP24   inner pads by the RESET button (to GND)
 *   status LED                 GP17   on-board
 *
 * Only the GPIO numbers matter to the firmware: to move a pin change the
 * number below (rules in config.h: BIOS D0..D7 = 8 consecutive GPIOs,
 * B,G,H,I = consecutive GPIOs, everything else any free GPIO).  Check the
 * pad labels on your board before soldering.  This is NOT the SparkFun
 * Pro Micro RP2040, which has no GP10..GP15.
 *
 * FLASH SIZE: set it in boards/rp2040_promicro.h (RP2040_PROMICRO_FLASH_MB,
 * default 4; 16 for a W25Q128 board if you want the full size in the linker).
 * GP0/GP1 are the SDK's default UART pins; UART stdio is never enabled in
 * this project (debug goes over USB), so using them for D0/D1 is fine.
 */
#ifndef ICE_BOARD_PINS_H
#define ICE_BOARD_PINS_H

#define ICE_BOARD_NAME   "RP2040 Pro Micro"

#define BIOS_D0_PIN      0      /* D0..D7 = GP0..GP7 */

#define MECH_B_PIN       8      /* B,G,H,I = GP8..GP11, or pairs GP8..GP15 */

#define BIOS_CE_PIN      16
#define BIOS_OE_PIN      21

#define MECH_A_PIN       23     /* DIRECT   */
#define MECH_FF_Q_PIN    23     /* FLIPFLOP */
#define MECH_FF_R_PIN    20     /* FLIPFLOP */

#define MECH_F_PIN       22     /* F=TR reset output / F jumper input     */
#define RESET_PIN        27
#define EJECT_PIN        28

/* PS1 Y-fix bridge (ICE_YFIX_JUMPER) to GND */
#define YFIX_PIN         26

/* region solder bridges (ICE_REGION_JUMPERS) to GND */
#define REGION_JPN_PIN   18     /* inner pads, next to each other */
#define REGION_USA_PIN   24

#define SCEX_PIN         29

/* blue LED on the board */
#define STATUS_LED_PIN   17

#endif
