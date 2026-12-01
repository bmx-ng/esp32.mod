# LP GPIO controls and GPIO wake

Connect P4 GPIO5 to GPIO4 through a 1 kΩ resistor. Build with `-l esp32 -board waveshare_esp32_p4_nano -ulp-source wake_lp.bmx main.bmx`.

The main CPU prepares GPIO5 as an LP output and drives it high. It prepares GPIO4 as a pulled-up LP input with falling-edge wake enabled, starts the LP Core in GPIO-wake mode, and drives GPIO5 low. The LP program verifies input state, pull controls, direction getters and output state. It then drives GPIO5 low in open-drain mode, releases it high through the pull-up on GPIO4, and checks both observed levels. The main CPU prints `LP GPIO wake pass=1` when the checks pass. This example keeps the main CPU awake to make the result easy to observe over USB.
