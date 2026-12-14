#include "region.h"
#include "config.h"
#include "hardware/gpio.h"
#include "pico/time.h"

region_jmp_t ice_region_jmp = REGION_JMP_NONE;
bool ice_yfix_jmp;

/* once, at power-up: the bridges pull the pins to the ground hole */
void region_jumpers_read(void)
{
#if ICE_REGION_JUMPERS
    gpio_init(REGION_USA_PIN);
    gpio_init(REGION_JPN_PIN);
    gpio_pull_up(REGION_USA_PIN);
    gpio_pull_up(REGION_JPN_PIN);
    busy_wait_us_32(50);                     /* let the pull-ups settle */
    bool usa = !gpio_get(REGION_USA_PIN);
    bool jpn = !gpio_get(REGION_JPN_PIN);
    ice_region_jmp = usa ? (jpn ? REGION_JMP_BOTH : REGION_JMP_USA)
                         : (jpn ? REGION_JMP_JPN : REGION_JMP_NONE);
#endif
#if ICE_YFIX_JUMPER
    gpio_init(YFIX_PIN);
    gpio_pull_up(YFIX_PIN);
    busy_wait_us_32(50);
    ice_yfix_jmp = !gpio_get(YFIX_PIN);
#endif
}

const char *region_jumpers_name(void)
{
    switch (ice_region_jmp) {
    case REGION_JMP_USA:  return "USA";
    case REGION_JMP_JPN:  return "JPN";
    case REGION_JMP_BOTH: return "BOTH bridged (ignored, PAL)";
    default:              return "none (PAL)";
    }
}
