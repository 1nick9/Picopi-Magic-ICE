Prebuilt UF2 firmware - hold BOOTSEL, plug in USB, copy the file.

Numbers match the configurations listed at the top of CMakeLists.txt.
Wiring and parts: see ../README.md.

  dragon/1_tiny_flipflop_rstbump_parallel   RP2040-Tiny, 74HC73, RSTBUMP
  dragon/2_tiny_direct_rstbump_parallel     RP2040-Tiny, A direct, RSTBUMP
  dragon/3_*_direct_FeqTR_pairs             Pico / YD-RP2040, GPIO pairs, F=TR
  dragon/3.1_*_pairs_jumpers                as 3, with region + Y-fix bridges
  spc/1_tiny_direct_FeqTR                   RP2040-Tiny, A direct, F=TR

  _nodebug  normal install
  _debug    USB serial log, testing only (can cause missed patches)
