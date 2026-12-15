Installs follow same standard lettering. note F=TR not mechacon F. 
These are the diagrams I have found noting TR point


### What to wire
wire all points needed for function besides mechacon dvd/cd points.
| Version | PAL/USA | JPN |
|---|---|---|
| v1-8 |  ABI | ABHI |
| v9+ | ABGI | ABGHI |

- **PAL H NOT H:** H in code noted for pal is not H but F point for DVDRW support, assumption USA is same, wiring it to H point will likely make no function as wrong bit on bus.
- **F=TR:** F GPIO IS ACTUALLY TR!!! Used for autoreboot triggering, will function without wired just not autoboot requiring selecting boot modes so can use with any diagrams standard lettering just supplying from 5V (via diode of course).
- **79-90K:** Should work just unknown TR point for autoboot
- **LATE MODEL V8 JPN LAST SPC:** this does work by using the v9 Dragon routine, close jumper or set define bit prebuilt. wire ABGHI. confirmed working with sx code but not yet picopi port.
