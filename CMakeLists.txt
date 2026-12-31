cmake_minimum_required(VERSION 3.13)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================

# ---------------------------------------------------------------------------
# PS2 Magic ICE Final / H2O-Improved  ->  RP2040 port
#
# Change a default in the SETTINGS block below (VS Code Pico extension), or
# pass -DNAME=VALUE to cmake.  A build folder remembers old values: after
# editing a default, delete the folder ("Clean CMake") and configure again.
# The boot banner on USB serial shows what was actually built.
#
# Working confirmed
#
#   DRAGON WORKING CONFIGS (must parallel mechacon io to win bus, should work no worries spc too though untested)
#
#   1) Tiny, rstbmp, flip-flop, F+B and H+I paralleled (addon board needed for flipflop with rstbmp, left in as was inital getting 75k working lacking due to dragon issues. 
#       seems least 75k only need b i parralell to win bus no way for f=tr to work with tiny and dragon needing min B I parallel due to lack of gpio)
#        -DICE_BOARD=waveshare_rp2040_tiny -DRSTBUMP=ON -DH2O75KJMPERS=OFF -DMECH_OE_MODE=FLIPFLOP -DICE_DIRECT_FILTER=OFF -DICE_FC_LATE_FIRE=ON -DICE_MECH_PARALLEL=ON -DICE_MECH_PARALLEL_HI=ON -DICE_MECH_PAIRS=OFF -DICE_REGION_JUMPERS=OFF -DICE_YFIX_JUMPER=OFF
#
#   2) Tiny, rstbmp, DIRECT, F+B and H+I paralleled (A straight to a GPIO, no flip-flop. left in 2nd rnd to get dragon working no flipflop)
#        -DICE_BOARD=waveshare_rp2040_tiny -DRSTBUMP=ON -DH2O75KJMPERS=OFF -DMECH_OE_MODE=DIRECT -DICE_DIRECT_FILTER=ON -DICE_FC_LATE_FIRE=ON -DICE_MECH_PARALLEL=ON -DICE_MECH_PARALLEL_HI=ON -DICE_MECH_PAIRS=OFF -DICE_REGION_JUMPERS=OFF -DICE_YFIX_JUMPER=OFF
#
#   3) Pico or YD-RP2040, B,G,H,I on paired GPIOs, DIRECT, F=TR RECOMMENDED FOR DRAGON AND TO USE FULL PICOPI
#        -DICE_BOARD=yd_rp2040        (or pico)
#        -DRSTBUMP=OFF -DMECH_OE_MODE=DIRECT -DICE_DIRECT_FILTER=ON -DICE_FC_LATE_FIRE=ON -DH2O75KJMPERS=OFF -DICE_MECH_PARALLEL=OFF -DICE_MECH_PAIRS=ON -DICE_REGION_JUMPERS=OFF -DICE_YFIX_JUMPER=OFF
#        B GP14+15  G GP16+17  H GP18+19  I GP20+21   F=TR GP13
#        DIRECT: A GP22          flip-flop: /1Q GP22, /1R GP26
#     3.1) Pico or YD-RP2040 or alike recommended for setting region jumpers
#          -DICE_REGION_JUMPERS=ON -DICE_YFIX_JUMPER=ON
#     3.2) RP2040 Pro Micro clone (pins in include/boards/ice_board_rp2040_promicro.h):
#          as 3 / 3.1 with -DICE_BOARD=rp2040_promicro.  BIOS D0-D7 GP0-7, mechacon pairs
#          B GP8+9  G GP10+11  H GP12+13  I GP14+15, CE GP16, OE GP21, A GP23, F=TR GP22,
#          Y-fix GP26, RST GP27, eject GP28, SCEx GP29, region JPN GP18 / USA GP24, LED GP17.
#          4 MB flash by default, -DRP2040_PROMICRO_FLASH_MB=16 for 16 MB.
#   Solder bridges: v14 region, and JPN v7/v8 (2002 BIOS).  Others unaffected.  pico / yd_rp2040:
#   pin 34 (GP28) to pin 33 (GND) = USA,  pin 33 to pin 32 (GP27) = JPN,
#   none = PAL
#   Bridge to GND = the other NTSCPS1YFIX75K setting.  pico / yd_rp2040: GP26
#   (pin 31).  Not with a flip-flop build that uses GP26 for /1R.
#
#  SPC recommended for use with tiny as easier space and wins bus np single gpio. F=TR recommended no addon circuity needed just passive components(can be done if wish though)
#   
#    1) Tiny, F=TR Direct
#        -DICE_BOARD=waveshare_rp2040_tiny -DMECH_OE_MODE=DIRECT -DRSTBUMP=OFF -DH2O75KJMPERS=OFF -DICE_DIRECT_FILTER=OFF -DICE_FC_LATE_FIRE=OFF -DICE_MECH_PARALLEL=OFF -DICE_MECH_PAIRS=OFF -DICE_REGION_JUMPERS=OFF -DICE_YFIX_JUMPER=OFF
#
#   ICE_DEBUG is OFF by default (no USB log); add -DICE_DEBUG=ON for the log. OFF is recommended for normal constant use install as the debugging can lag cpu and create missed patches, handy for rnd and testing still.
# ---------------------------------------------------------------------------

# ===== SETTINGS ==============================================================

# --- board ---
set(ICE_BOARD "yd_rp2040" CACHE STRING "Target board: pico, waveshare_rp2040_tiny, yd_rp2040, rp2040_promicro")
set_property(CACHE ICE_BOARD PROPERTY STRINGS pico waveshare_rp2040_tiny yd_rp2040 rp2040_promicro)
set(YD_RP2040_FLASH_MB "" CACHE STRING "YD-RP2040 flash in MB, 4 or 16 (empty = boards/yd_rp2040.h)")
set(RP2040_PROMICRO_FLASH_MB "" CACHE STRING "RP2040 Pro Micro flash in MB, default 4 (empty = boards/rp2040_promicro.h)")

# --- how the mechacon "A" strobe comes in ---
# DIRECT = straight to a GPIO.  FLIPFLOP = A -> 74HC73 CLK, /1Q and /1R to GPIOs.
set(MECH_OE_MODE "DIRECT" CACHE STRING "Mechacon OE input: DIRECT or FLIPFLOP")
set_property(CACHE MECH_OE_MODE PROPERTY STRINGS DIRECT FLIPFLOP)
# DIRECT only
option(ICE_DIRECT_FILTER "DIRECT: ignore short high spikes on A, read the bus later" ON)
set(MECH_WRITE_DELAY_NS "" CACHE STRING "DIRECT: write delay after A falls, ns (empty = config.h)")
# flip-flop only
set(ICE_FF_WRITE_DELAY_NS "" CACHE STRING "FLIPFLOP: extra write delay, ns, max ~129")

# --- console wiring ---
# RSTBUMP ON = RESET driven directly.  OFF = "F=TR": pad F drives the reset FET.
option(RSTBUMP        "Auto-reset drives RESET directly (OFF = F=TR)"      OFF)
option(H2O75KJMPERS   "Region ident jumpers on F/H NO FUNCTION CAN WORK IN 75K"   OFF)

# --- extra drive on the mechacon lines (pick PARALLEL or PAIRS, not both) ---
# PARALLEL: F pin drives with B, H pin drives with G or I.  Needs RSTBUMP=ON.
option(ICE_MECH_PARALLEL    "F pin parallel with B, H pin parallel with G/I"   OFF)
option(ICE_MECH_PARALLEL_HG "PARALLEL: H pin mirrors G (OFF = H is H)"         OFF)
option(ICE_MECH_PARALLEL_HI "PARALLEL: H pin mirrors I (wins over HG)"         OFF)
# PAIRS: two GPIOs per line, pico / yd_rp2040 only.  Works with F=TR.
option(ICE_MECH_PAIRS       "B,G,H,I each on two adjacent GPIOs (GP14..GP21)"  ON)

# --- media (FC) patch ---
option(ICE_FC_LATE_FIRE "FC seen late: still patch this FC"                    ON)
option(ICE_FC_SECOND    "test: also clear I,H,G on k+33/35/37/39"              OFF)
option(ICE_FC_DRIVE_B   "test: FC patch also drives B low (H2O v1.12 style)"   OFF)
set(ICE_FC_SKIP  "" CACHE STRING "FC patch: strobes skipped after FC (empty = 15)")
set(ICE_FC_DRIVE "" CACHE STRING "FC patch: strobes driven (empty = 6)")

# --- region / PS1 / dev1 ---
set(ICE_FIXED_REGION "" CACHE STRING "F=TR only: empty, JAPv14orv8 or USAv14")
set_property(CACHE ICE_FIXED_REGION PROPERTY STRINGS "" JAPv14orv8 USAv14)
# Solder bridges: v14 region, and JPN v7/v8 (2002 BIOS).  Others unaffected.  pico / yd_rp2040:
#   pin 34 (GP28) to pin 33 (GND) = USA,  pin 33 to pin 32 (GP27) = JPN,
#   none = PAL
option(ICE_REGION_JUMPERS "Region from solder bridges on GP28/GND/GP27"   ON)
option(NTSCPS1YFIX75K "NTSC PS1 Y-fix on 75k PAL console"                  ON)
# Bridge to GND = the other NTSCPS1YFIX75K setting.  pico / yd_rp2040: GP26
# (pin 31).  Not with a flip-flop build that uses GP26 for /1R.
option(ICE_YFIX_JUMPER "Solder bridge flips the PS1 75K Y-fix setting"     ON)
option(ICEFINALDEV1   "ICE Final dev1 patch (OFF = H2O dev1)"              OFF)

# --- debug / test ---
# PS1 mode: the SX28 keeps sending SCEx for ever once the PS1 logo is patched.
# Number of SCEx bursts (about 0.26 s each, 40 = ~10 s) after which the chip
# stops and sleeps instead.  0 = never, as the SX28.  RESET or the tray wakes it.
set(ICE_PS1_SCEX_STOP_BURSTS "0" CACHE STRING "PS1: stop SCEx and sleep after this many bursts of the logo run (0 = never)")
option(ICE_DEBUG        "USB serial debug log"                             OFF)
option(ICE_FORMAT_CHECK "Check DBG() formats (compile only)"               OFF)
# DIRECT debug read-back at A rising.  Costs CPU on every strobe.  Always off with PAIRS.
option(ICE_RISE_TRACE   "DIRECT + debug: read the bus back at A rising"    ON)
set(ICE_MECH_PATCH "" CACHE STRING "OFF = never drive the mechacon bus (empty = config.h)")

# --- rarely changed ---
set(BIOS_QUALIFY "OE_WIDTH" CACHE STRING "BIOS strobe filter: OE_WIDTH or NONE")
set_property(CACHE BIOS_QUALIFY PROPERTY STRINGS OE_WIDTH NONE)
set(SYS_CLOCK_KHZ "240000" CACHE STRING "RP2040 system clock, kHz")

# ===== end of settings: nothing below needs editing ==========================

# combinations that are refused
if(ICE_MECH_PARALLEL AND NOT RSTBUMP)
    message(FATAL_ERROR "ICE_MECH_PARALLEL needs RSTBUMP=ON (pad F is the reset FET gate otherwise). For F=TR set ICE_MECH_PARALLEL=OFF")
endif()
if(ICE_MECH_PAIRS AND (ICE_BOARD STREQUAL "waveshare_rp2040_tiny" OR ICE_MECH_PARALLEL OR H2O75KJMPERS))
    message(FATAL_ERROR "ICE_MECH_PAIRS needs ICE_BOARD=pico or yd_rp2040, without ICE_MECH_PARALLEL / H2O75KJMPERS")
endif()
if(ICE_REGION_JUMPERS AND (ICE_BOARD STREQUAL "waveshare_rp2040_tiny" OR H2O75KJMPERS OR NOT ICE_FIXED_REGION STREQUAL ""))
    message(FATAL_ERROR "ICE_REGION_JUMPERS needs ICE_BOARD=pico or yd_rp2040, without H2O75KJMPERS / ICE_FIXED_REGION")
endif()
if(ICE_YFIX_JUMPER AND ICE_BOARD STREQUAL "waveshare_rp2040_tiny")
    message(FATAL_ERROR "ICE_YFIX_JUMPER needs ICE_BOARD=pico or yd_rp2040")
endif()
if(ICE_DIRECT_FILTER AND NOT MECH_OE_MODE STREQUAL "DIRECT")
    message(FATAL_ERROR "ICE_DIRECT_FILTER needs MECH_OE_MODE=DIRECT")
endif()
if(NOT ICE_FIXED_REGION STREQUAL "")
    if(NOT ICE_FIXED_REGION STREQUAL "JAPv14orv8" AND NOT ICE_FIXED_REGION STREQUAL "USAv14")
        message(FATAL_ERROR "ICE_FIXED_REGION must be empty, JAPv14orv8 or USAv14")
    endif()
    if(H2O75KJMPERS)
        message(FATAL_ERROR "ICE_FIXED_REGION is for F=TR builds (H2O75KJMPERS=OFF)")
    endif()
endif()

# ---- board -> SDK board header ---------------------------------------------
if(ICE_BOARD STREQUAL "pico")
    set(PICO_BOARD pico CACHE STRING "" FORCE)
    set(ICE_BOARD_DEF ICE_BOARD_PICO)
elseif(ICE_BOARD STREQUAL "waveshare_rp2040_tiny")
    set(PICO_BOARD waveshare_rp2040_tiny CACHE STRING "" FORCE)
    set(ICE_BOARD_DEF ICE_BOARD_WAVESHARE_RP2040_TINY)
elseif(ICE_BOARD STREQUAL "yd_rp2040")
    # boards/yd_rp2040.h is not part of the SDK
    list(APPEND PICO_BOARD_HEADER_DIRS ${CMAKE_CURRENT_LIST_DIR}/boards)
    set(PICO_BOARD yd_rp2040 CACHE STRING "" FORCE)
    set(ICE_BOARD_DEF ICE_BOARD_YD_RP2040)
    if(NOT YD_RP2040_FLASH_MB STREQUAL "")
        math(EXPR _yd_bytes "${YD_RP2040_FLASH_MB} * 1024 * 1024")
        set(PICO_FLASH_SIZE_BYTES ${_yd_bytes})
    else()
        file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/boards/yd_rp2040.h _yd_line
             REGEX "^#define YD_RP2040_FLASH_MB[ \t]+[0-9]+")
        string(REGEX MATCH "[0-9]+$" _yd_mb "${_yd_line}")
        math(EXPR _yd_bytes "${_yd_mb} * 1024 * 1024")
        set(PICO_FLASH_SIZE_BYTES ${_yd_bytes})
    endif()
elseif(ICE_BOARD STREQUAL "rp2040_promicro")
    # boards/rp2040_promicro.h is not part of the SDK (flash size: 4 MB default)
    list(APPEND PICO_BOARD_HEADER_DIRS ${CMAKE_CURRENT_LIST_DIR}/boards)
    set(PICO_BOARD rp2040_promicro CACHE STRING "" FORCE)
    set(ICE_BOARD_DEF ICE_BOARD_RP2040_PROMICRO)
    if(NOT RP2040_PROMICRO_FLASH_MB STREQUAL "")
        math(EXPR _pm_bytes "${RP2040_PROMICRO_FLASH_MB} * 1024 * 1024")
        set(PICO_FLASH_SIZE_BYTES ${_pm_bytes})
    else()
        file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/boards/rp2040_promicro.h _pm_line
             REGEX "^#define RP2040_PROMICRO_FLASH_MB[ \t]+[0-9]+")
        string(REGEX MATCH "[0-9]+$" _pm_mb "${_pm_line}")
        math(EXPR _pm_bytes "${_pm_mb} * 1024 * 1024")
        set(PICO_FLASH_SIZE_BYTES ${_pm_bytes})
    endif()
else()
    message(FATAL_ERROR "ICE_BOARD must be pico, waveshare_rp2040_tiny, yd_rp2040 or rp2040_promicro")
endif()

# ---- find the SDK / toolchain when neither the VS Code extension block above
#      nor PICO_SDK_PATH provided them (plain "cmake" from a terminal) --------
if(NOT DEFINED PICO_SDK_PATH AND NOT DEFINED ENV{PICO_SDK_PATH})
    file(GLOB _ice_sdks LIST_DIRECTORIES true "${USERHOME}/.pico-sdk/sdk/*")
    if(_ice_sdks)
        list(SORT _ice_sdks COMPARE NATURAL ORDER DESCENDING)
        list(GET _ice_sdks 0 _ice_sdk)
        set(PICO_SDK_PATH ${_ice_sdk})
        message(STATUS "ps2-ice-pico: using SDK found at ${PICO_SDK_PATH}")
    endif()
endif()
if(NOT DEFINED PICO_TOOLCHAIN_PATH AND NOT DEFINED ENV{PICO_TOOLCHAIN_PATH})
    find_program(_ice_gcc arm-none-eabi-gcc)
    if(NOT _ice_gcc)
        file(GLOB _ice_tcs LIST_DIRECTORIES true "${USERHOME}/.pico-sdk/toolchain/*")
        if(_ice_tcs)
            list(SORT _ice_tcs COMPARE NATURAL ORDER DESCENDING)
            list(GET _ice_tcs 0 _ice_tc)
            set(PICO_TOOLCHAIN_PATH ${_ice_tc})
            message(STATUS "ps2-ice-pico: using toolchain found at ${PICO_TOOLCHAIN_PATH}")
        endif()
    endif()
endif()

include(pico_sdk_import.cmake)

project(ps2_ice_pico C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(ps2_ice_pico
    src/main.c
    src/bios_bus.c
    src/mech_bus.c
    src/scex.c
    src/region.c
    src/bios_ident.c
    src/patch_tables.c
    src/macro_patch.c
    src/osdsys_patch.c
    src/ps2logo_patch.c
    src/xcdvdman.c
    src/ps1_patch.c
    src/dev1.c
    src/media_patch.c
    src/console_io.c
    src/debug_log.c
)

pico_generate_pio_header(ps2_ice_pico ${CMAKE_CURRENT_LIST_DIR}/pio/bios_bus.pio)
pico_generate_pio_header(ps2_ice_pico ${CMAKE_CURRENT_LIST_DIR}/pio/mech_bus.pio)

target_include_directories(ps2_ice_pico PRIVATE include)

# ---- settings -> compile definitions ---------------------------------------
function(ice_define)
    target_compile_definitions(ps2_ice_pico PRIVATE ${ARGN})
endfunction()
function(ice_flag setting macro)        # define macro=1 when the option is ON
    if(${setting})
        ice_define(${macro}=1)
    endif()
endfunction()
function(ice_value setting macro)       # define macro=value when not empty
    if(NOT "${${setting}}" STREQUAL "")
        ice_define(${macro}=${${setting}})
    endif()
endfunction()

ice_define(${ICE_BOARD_DEF}=1 SYS_CLOCK_KHZ=${SYS_CLOCK_KHZ} BIOS_QUALIFY=BIOS_QUALIFY_${BIOS_QUALIFY})
if(ICE_BOARD STREQUAL "yd_rp2040")
    ice_value(YD_RP2040_FLASH_MB YD_RP2040_FLASH_MB)
endif()
if(ICE_BOARD STREQUAL "rp2040_promicro")
    ice_value(RP2040_PROMICRO_FLASH_MB RP2040_PROMICRO_FLASH_MB)
endif()
if(MECH_OE_MODE STREQUAL "FLIPFLOP")
    ice_define(MECH_OE_FLIPFLOP=1)
else()
    ice_define(MECH_OE_DIRECT=1)
endif()

# always defined, as 0 or 1 (test these with #if, not #ifdef)
foreach(opt RSTBUMP H2O75KJMPERS NTSCPS1YFIX75K)
    if(${opt})
        ice_define(${opt}=1)
    else()
        ice_define(${opt}=0)
    endif()
endforeach()

if(ICE_MECH_PARALLEL)
    ice_define(MECH_PARALLEL=1)
    if(NOT ICE_MECH_PARALLEL_HG)
        ice_define(MECH_PARALLEL_HG=0)
    endif()
    ice_flag(ICE_MECH_PARALLEL_HI MECH_PARALLEL_HI)
endif()

ice_flag(ICE_MECH_PAIRS    MECH_PAIRS)
ice_flag(ICE_REGION_JUMPERS ICE_REGION_JUMPERS)
ice_flag(ICE_YFIX_JUMPER    ICE_YFIX_JUMPER)
if(NOT ICE_PS1_SCEX_STOP_BURSTS MATCHES "^[0-9]+$")
    message(FATAL_ERROR "ICE_PS1_SCEX_STOP_BURSTS must be a whole number")
endif()
ice_define(ICE_PS1_SCEX_STOP_BURSTS=${ICE_PS1_SCEX_STOP_BURSTS})
if(ICE_MECH_PAIRS OR NOT ICE_RISE_TRACE)
    ice_define(ICE_RISE_TRACE=0)
endif()
ice_flag(ICE_DIRECT_FILTER MECH_DIRECT_FILTER)
ice_flag(ICE_FC_LATE_FIRE  MECH_FC_LATE_FIRE)
ice_flag(ICE_FC_SECOND     MECH_FC_SECOND)
ice_flag(ICE_FC_DRIVE_B    MECH_FC_DRIVE_B)
ice_flag(ICEFINALDEV1      ICEFINALDEV1)       # tested with #ifdef: only when ON

ice_value(ICE_FC_SKIP           MECH_FC_SKIP)
ice_value(ICE_FC_DRIVE          MECH_FC_DRIVE)
ice_value(ICE_FF_WRITE_DELAY_NS MECH_FF_WRITE_DELAY_NS)
ice_value(MECH_WRITE_DELAY_NS   MECH_WRITE_DELAY_NS)

if(NOT ICE_FIXED_REGION STREQUAL "")
    ice_define(${ICE_FIXED_REGION}=1)
endif()
if(NOT ICE_MECH_PATCH STREQUAL "")
    if(ICE_MECH_PATCH)
        ice_define(MECH_PATCH=1)
    else()
        ice_define(MECH_PATCH=0)
    endif()
endif()

target_compile_options(ps2_ice_pico PRIVATE -Wall -Wextra -O2)

# developer check: compile every DBG() as printf so gcc verifies the format
# string against the arguments (the binary does not link in this mode)
if(ICE_FORMAT_CHECK)
    ice_define(ICE_DEBUG_FORMAT_CHECK=1)
    target_compile_options(ps2_ice_pico PRIVATE -Wformat=2 -Wno-format-nonliteral)
endif()

# Run everything from SRAM: an XIP cache miss in the middle of a sync scan
# costs microseconds, and the ROM puts a new byte on the bus every 216 ns.
pico_set_binary_type(ps2_ice_pico copy_to_ram)

target_link_libraries(ps2_ice_pico
    pico_stdlib
    hardware_pio
    hardware_gpio
    hardware_clocks
    hardware_vreg
)

if(ICE_DEBUG)
    target_compile_definitions(ps2_ice_pico PRIVATE ICE_DEBUG=1)
    target_link_libraries(ps2_ice_pico pico_multicore pico_util)
    # stdio over USB only, started by debug_log.c on core 0
    pico_enable_stdio_usb(ps2_ice_pico 1)
    pico_enable_stdio_uart(ps2_ice_pico 0)
    # never block on a missing terminal
    target_compile_definitions(ps2_ice_pico PRIVATE
        PICO_STDIO_USB_CONNECT_WAIT_TIMEOUT_MS=0
        PICO_STDIO_DEFAULT_CRLF=1)
else()
    target_compile_definitions(ps2_ice_pico PRIVATE ICE_DEBUG=0)
    target_link_libraries(ps2_ice_pico pico_multicore)
    pico_enable_stdio_usb(ps2_ice_pico 0)
    pico_enable_stdio_uart(ps2_ice_pico 0)
endif()

pico_add_extra_outputs(ps2_ice_pico)
