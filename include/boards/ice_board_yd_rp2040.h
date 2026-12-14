/*
 * ice_board_yd_rp2040.h - pin map for the VCC-GND Studio YD-RP2040.
 *                         Selected with -DICE_BOARD=yd_rp2040.
 *
 * The YD-RP2040 has the Pico header layout (GP0..GP22, GP26..GP28), so the
 * pin map is the same as the Pico one.  On-board parts kept clear of:
 *   GP23  WS2812 (only if the R68 pads are bridged)
 *   GP24  USR key
 *   GP25  blue LED  -> used as STATUS_LED_PIN
 *
 * FLASH SIZE: set it in boards/yd_rp2040.h (YD_RP2040_FLASH_MB = 4 or 16).
 */
#ifndef ICE_BOARD_PINS_H
#define ICE_BOARD_PINS_H

#define ICE_BOARD_NAME   "YD-RP2040"

#define BIOS_D0_PIN      0      /* D0..D7 = GP0..GP7 */
#define BIOS_CE_PIN      8
#define BIOS_OE_PIN      9

#define RESET_PIN        10
#define EJECT_PIN        11
#define SCEX_PIN         12

#if defined(MECH_PAIRS) && MECH_PAIRS
/* two GPIOs per mechacon line, partners side by side (solder each pair
 * together to one console point):
 *   B GP14+GP15   G GP16+GP17   H GP18+GP19   I GP20+GP21
 * The first pin of each pair is the one that is read. */
#define MECH_F_PIN       13     /* not used by the writer                 */
#define MECH_B_PIN       14     /* GP14..GP21                             */
#define MECH_A_PIN       22     /* DIRECT   */
#define MECH_FF_Q_PIN    22     /* FLIPFLOP */
#define MECH_FF_R_PIN    26     /* FLIPFLOP */
#else
#define MECH_F_PIN       13     /* F: jumper input only (not in the PIO)  */
#define MECH_B_PIN       14     /* B,G,H,I = 4 consecutive GPIOs (PIO)    */

#define MECH_A_PIN       18     /* DIRECT   */
#define MECH_FF_Q_PIN    18     /* FLIPFLOP */
#define MECH_FF_R_PIN    19     /* FLIPFLOP */
#endif

/* region solder bridges (ICE_REGION_JUMPERS), GND hole (pin 33) between */
#define REGION_USA_PIN   28     /* pin 34 */
#define REGION_JPN_PIN   27     /* pin 32 */

/* PS1 Y-fix bridge (ICE_YFIX_JUMPER) to GND: GP26 = pin 31, as on the Pico */
#define YFIX_PIN         26

#define STATUS_LED_PIN   25

#endif
