# LP UART wake configuration

Build for the P4 Nano with `-l esp32 -board waveshare_esp32_p4_nano -ulp-source wake_lp.bmx main.bmx`. The main CPU configures LP UART TX GPIO5 and RX GPIO4 at 9600 baud, selects a one-byte RX FIFO wake threshold, and starts the LP Core in UART-wake mode. It prints `LP UART wake configured=1` when preparation and startup succeed. A byte sent to GPIO4 by an external UART source should cause the LP program to set `received=1`.

The main source also verifies that wake setup is rejected before `LPPrepareUART` and for a zero threshold. This example does not require a UART source for its configuration check. The GPIO5-to-GPIO4 loopback alone does not transmit a byte.
