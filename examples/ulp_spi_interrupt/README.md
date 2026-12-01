# P4 LP SPI interrupt transfers

Connect P4 GPIO5 (LP SPI TX) to GPIO4 (LP SPI RX) through a 1 kΩ resistor.
Build `main.bmx` with `-l esp32 -board waveshare_esp32_p4_nano -ulp-source spi_lp.bmx`.
The local `pre.bmk` reserves 8 KiB of LP RAM (`setoption esp32.lp.ram 8k`) so
the interrupt handler has more stack headroom than the default 4 KiB image.

The example uses `SPIWriteReadStart` and `SPITransferWait` for a 123-byte transfer across three hardware chunks, `SPIReadStart` with `SPITransferPoll`, and `SPIWriteStart`. It checks data, buffer sentinels, busy rejection, invalid arguments, and five hardware interrupts. The existing `SPI*Blocking` calls remain available and reject use while an interrupt transfer is active.

Start returns 1 when accepted, 0 when another interrupt transfer is active, and a negative error for invalid arguments or hardware failure. Poll returns 0 while pending, the byte count on completion, or a negative error. Poll enforces a per-chunk timeout when called. Wait returns the same result but can wait indefinitely if the peripheral never interrupts; use Poll if a bounded wait is required. Keep source and destination storage alive and unchanged until completion. The interrupt mode enables LP global interrupts and owns the LP SPI ISR; `{lp_interrupt="spi"}` remains unavailable. Chip select is controlled separately with GPIO.
