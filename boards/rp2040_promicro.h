/*
 * rp2040_promicro.h - Pico SDK board header for an RP2040 "Pro Micro" clone.
 *                     Used automatically when building with -DICE_BOARD=rp2040_promicro.
 *
 * >>> SET YOUR FLASH SIZE HERE (MB): 4 (default), or 2/8/16 <<<
 * The chip is printed on the flash IC next to the RP2040:
 *   W25Q32 = 4 MB, W25Q64 = 8 MB, W25Q128 = 16 MB.
 * You can also override it from CMake: -DRP2040_PROMICRO_FLASH_MB=16
 */
// pico_cmake_set PICO_PLATFORM=rp2040

#ifndef _BOARDS_RP2040_PROMICRO_H
#define _BOARDS_RP2040_PROMICRO_H

#ifndef RP2040_PROMICRO_FLASH_MB
#define RP2040_PROMICRO_FLASH_MB 4
#endif

// For board detection
#define RP2040_PROMICRO

// --- UART (not used by this firmware) ---
#ifndef PICO_DEFAULT_UART
#define PICO_DEFAULT_UART 0
#endif
#ifndef PICO_DEFAULT_UART_TX_PIN
#define PICO_DEFAULT_UART_TX_PIN 0
#endif
#ifndef PICO_DEFAULT_UART_RX_PIN
#define PICO_DEFAULT_UART_RX_PIN 1
#endif

// --- FLASH ---
// W25Q32 / W25Q64 / W25Q128 all work with the W25Q080 second stage
#define PICO_BOOT_STAGE2_CHOOSE_W25Q080 1

#ifndef PICO_FLASH_SPI_CLKDIV
#define PICO_FLASH_SPI_CLKDIV 2
#endif

#ifndef PICO_FLASH_SIZE_BYTES
#define PICO_FLASH_SIZE_BYTES (RP2040_PROMICRO_FLASH_MB * 1024 * 1024)
#endif

// All boards have B1 RP2040
#ifndef PICO_RP2040_B0_SUPPORTED
#define PICO_RP2040_B0_SUPPORTED 0
#endif

#endif
