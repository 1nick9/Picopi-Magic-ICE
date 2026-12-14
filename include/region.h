/*
 * region.h - solder-bridge region select (CMake ICE_REGION_JUMPERS).
 *
 *   Pico / YD-RP2040 header, three holes in a row:
 *       pin 34  GP28  ---+ bridge to the middle = USA
 *       pin 33  GND   ---+
 *       pin 32  GP27  ---+ bridge to the middle = JPN / v7-v8 JPN
 *   No bridge (or both) = PAL.
 *
 * v14 ('W' BIOS)    : the bridge picks USA or JPN, none = PAL.
 * Japanese v7/v8    : JPN bridge + BIOS year 2002 -> v9 mechacon flow.
 * All other consoles: no effect, region comes from the BIOS "PS20" string.
 */
#ifndef ICE_REGION_H
#define ICE_REGION_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { REGION_JMP_NONE = 0, REGION_JMP_USA, REGION_JMP_JPN, REGION_JMP_BOTH } region_jmp_t;

extern region_jmp_t ice_region_jmp;

extern bool ice_yfix_jmp;          /* Y-fix bridge fitted */

/* reads whichever bridges are enabled */
void region_jumpers_read(void);
const char *region_jumpers_name(void);

#endif
