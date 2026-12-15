Prebuilt UF2 firmware - hold BOOTSEL, plug in USB, copy the file.

Numbers match the configurations listed at the top of CMakeLists.txt.
Wiring and parts: see ../README.md.

  dragon/1_tiny_flipflop_rstbump_parallel   RP2040-Tiny, 74HC73, RSTBUMP
  dragon/2_tiny_direct_rstbump_parallel     RP2040-Tiny, A direct, RSTBUMP
  dragon/3_*_direct_FeqTR_pairs             Pico / YD-RP2040, GPIO pairs, F=TR
  dragon/3.1_*_pairs_jumpers                as 3, with region + Y-fix bridges
  dragon/3.1_*_pairs_jumpers_SCEX40         as 3.1, and in PS1 mode the chip stops
                                            sending SCEx 40 bursts (~10 s) after the
                                            PS1 logo patch and sleeps (RESET or tray
                                            wakes it). Other files send SCEx for ever,
                                            as the SX28 does.
  spc/1_tiny_direct_FeqTR                   RP2040-Tiny, A direct, F=TR

  _nodebug  normal install
  _debug    USB serial log, testing only (can cause missed patches)

All files in updated include the v14 NTSC PS1 Y-fix table fix (byte $78, was $5C).
