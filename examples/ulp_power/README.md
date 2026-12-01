# LP exponentiation

Build with `-l esp32 -board waveshare_esp32_p4_nano -ulp-source power_lp.bmx main.bmx`. The local `pre.bmk` reserves 16,256 bytes of LP RAM. Change the board to `esp32c6_n16` or `xiao_esp32c5` to build for those targets.

The LP program evaluates `^` with runtime inputs for `Double` and `Float` results, including a fractional exponent and a negative base. The main CPU checks the shared results. BlitzMax evaluates `^` through double-precision `pow` and converts to the result type. This links the LP toolchain's math library; check bmk's static footprint and stack headroom for your whole LP program. A larger program that also uses 64-bit division and floating remainder may exceed the LP RAM reservation.
