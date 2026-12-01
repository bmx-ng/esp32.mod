# esp32.mod

ESP-IDF platform support for BlitzMax NG embedded applications.

`esp32.mod` lets `bmk` build, upload, and run BlitzMax applications on supported
ESP32 devices. It provides ESP32 implementations of the portable `Embedded.*`
APIs alongside target-specific modules for applications that need more direct
control of the hardware.

## Supported targets

The currently validated targets use ESP-IDF 6.1:

| Target | Architecture | Validated board profile | Notes |
| --- | --- | --- | --- |
| ESP32 | Xtensa | `esp32_wroom_32d` | ESP32-WROOM-32D, 4 MiB flash, UART bridge, no PSRAM |
| ESP32-S3 | Xtensa | `baguette_s3` | 8 MiB flash, MicroSD slot, no PSRAM |
| ESP32-S3 | Xtensa | `esp32s3_44pin_n16r8` | 16 MiB flash, 8 MiB PSRAM, dual USB-C |
| ESP32-S3 | Xtensa | `xiao_esp32s3_plus` | 16 MiB flash, 8 MiB PSRAM, native USB, no onboard SD slot |
| ESP32-C3 | 32-bit RISC-V | `baguette_c3` | 4 MiB flash, no SD slot or PSRAM |
| ESP32-C3 | 32-bit RISC-V | `esp32c3_oled_042` | 4 MiB flash, native USB, 72x40 SSD1306 OLED |
| ESP32-C6 | 32-bit RISC-V | `esp32_c6_supermini` | 4 MiB flash, native USB, no PSRAM |
| ESP32-C6 | 32-bit RISC-V | `xiao_esp32c6` | 4 MiB flash, native USB, no PSRAM |
| ESP32-C5 | 32-bit RISC-V | `xiao_esp32c5` | 8 MiB flash, 8 MiB PSRAM, native USB |
| ESP32-H2 | 32-bit RISC-V | `waveshare_h2_dev_kit_n4` | 4 MiB flash, native USB and CH343 UART bridge, no Wi-Fi or PSRAM |
| ESP32-P4 | 32-bit RISC-V | `m5stack_stamp_p4` | 16 MiB flash, 32 MiB PSRAM, native USB, no onboard radio |
| ESP32-P4 | 32-bit RISC-V | `waveshare_esp32_p4_nano` | 16 MiB flash, 32 MiB PSRAM, rev 3.1, UART bridge, RMII Ethernet, C6 companion |
| ESP32-S31 | 32-bit RISC-V | `esp32_s31_korvo_1` | 16 MiB flash, 16 MiB PSRAM, UART bridge, MicroSD slot; ESP-IDF preview target |
| ESP32-S31 | 32-bit RISC-V | `esp32_s31_function_coreboard_1` | 16 MiB flash, 16 MiB PSRAM, Gigabit Ethernet, audio, USB host; ESP-IDF preview target |

The ESP32-WROOM-32D, Baguette S3, ESP32-S3 44-pin N16R8, XIAO ESP32-S3 Plus, Baguette C3,
ESP32-C3 0.42-inch OLED,
ESP32-C6 SuperMini, XIAO ESP32-C6, XIAO ESP32-C5, Waveshare H2 Dev Kit N4,
M5Stack Stamp-P4, ESP32-S31-Korvo-1, and ESP32-S31-Function-CoreBoard-1
profiles have been tested on their respective physical boards. Additional
generic profiles describe other ESP-IDF target families for inspection and
future validation; their presence does not by itself mean that the complete
BlitzMax implementation has been tested on that target.

Thread networking is opt-in on the ESP32-H2, ESP32-C6, and ESP32-S31 board profiles:
`esp32h2`, `esp32_h2_supermini`, `waveshare_h2_dev_kit_n4`, `esp32c6`,
`esp32_c6_supermini`, `xiao_esp32c6`, `esp32s31`,
`esp32_s31_korvo_1`, and `esp32_s31_function_coreboard_1`.
Import `ESP32.Network.Thread` to enable ESP-IDF's OpenThread component and the
portable `Embedded.Network.Thread` API. The selected profile must have its
native IEEE 802.15.4 radio. The [Thread form and echo example](examples/thread_form_echo.bmx)
forms a standalone mesh, and the [UDP peer example](examples/thread_udp_peer.bmx)
joins its dataset and exchanges packets with it or the nRF52 echo example.
The ESP-IDF 6.1 installation must include OpenThread; an external Thread
border router is needed for off-mesh IPv6 access. The dataset includes the
network key, so enter it only in local test firmware. Other ESP32 targets are
rejected at configure time until a supported radio profile is verified.

ESP-NOW peer-to-peer networking is available through
`ESP32.Network.ESPNow` on targets with an ESP32 Wi-Fi radio. It communicates
directly between devices without an access point, supports broadcast and
encrypted unicast peers, and accepts both the 250-byte ESP-NOW v1 payload and
the 1,470-byte ESP-NOW v2 payload. Queue capacity and maximum received payload
are configurable so applications can trade buffering for RAM. See the
[ESP-NOW module guide](network.mod/espnow.mod/README.md) and the
[identity example](examples/espnow_identity.bmx). Bidirectional encrypted v2
traffic has been validated between the ESP32-WROOM-32D and XIAO ESP32-C6.

## Requirements

- A BlitzMax NG installation containing the ESP32-enabled `bmk` and compiler.
- `esp32.mod` installed as `mod/esp32.mod`.
- The matching `embedded.mod`, `blitzmax.mod`, `brl.mod`, `pub.mod`, and
  `random.mod` versions.
- ESP-IDF 6.1 and its target toolchains.
- A data-capable USB connection for one-command upload.

`bmk` locates ESP-IDF using, in order, the `esp32.idf` option in `custom.bmk`,
the `IDF_PATH` environment variable, or the newest recognized installation
beneath `~/.espressif`.

## Quick start

Create `hello.bmx`:

```blitzmax
SuperStrict

Framework BRL.StandardIO

Print "Hello from BlitzMax on ESP32"
```

Build and upload it to a connected Baguette S3:

```sh
bmk makeapp -a -r -board baguette_s3 -heap 64k -x hello.bmx
```

For a Baguette C3, select its board profile instead:

```sh
bmk makeapp -a -r -board baguette_c3 -heap 64k -x hello.bmx
```

For the compact ESP32-C3 board with a 0.42-inch OLED, use
`-board esp32c3_oled_042`. The profile records the verified 72x40 display at
I2C address `0x3c`, with SDA on GPIO5, SCL on GPIO6, and a 28-column controller
RAM offset. The shared SSD1306 example builds and uploads with:

```sh
bmk makeapp -a -r -board esp32c3_oled_042 -x examples/oled_042.bmx
```

`examples/oled_042_subset.bmx` demonstrates an application-specific font. Its
manifest keeps only the characters used by the fixed UI and selects `?` as a
visible fallback. The displayed Greek omega is deliberately absent and is
therefore rendered as `?`. The example also uses the familiar global drawing
functions from `Embedded.Graphics2D`:

```sh
bdf2embeddedfont spleen-5x8.bdf examples/assets/oled_042_subset.ebf \
    --manifest examples/assets/oled_042_subset.manifest --if-needed
bmk makeapp -a -r -board esp32c3_oled_042 -x examples/oled_042_subset.bmx
```

With ESP-IDF 6.1, the complete 472-glyph example produced a 202,944-byte
application image. The 21-glyph subset reduced the font from 11,360 to 536
bytes and the application image to 192,464 bytes, saving 10,480 bytes of flash.
Exact application sizes can vary with the compiler and ESP-IDF version.

`examples/oled_042_image.bmx` demonstrates firmware-resident images, including
one-bit transparency, tinting, native drawing, and nearest-neighbour scaling.
Its small SVG source is converted on the desktop to the 96-byte EBI1 asset
included by the application:

```sh
image2embedded examples/assets/oled_042_image.svg \
    examples/assets/oled_042_image.ebi --format mono1 --mask auto
bmk makeapp -a -r -board esp32c3_oled_042 -x examples/oled_042_image.bmx
```

The converter source is provided by `embedded.mod/tools/image2embedded.bmx` and
uses the standard BlitzMax `image.mod` loaders; image decoding is not linked
into the ESP32 firmware.

On RGB displays, `examples/rgb_lcd_image_options.bmx` shows horizontal and
combined flips, source-over opacity, and magenta colour-key transparency. Its
unmasked RGB565 asset deliberately retains the magenta pixels so the key can
be selected at draw time:

```sh
image2embedded examples/assets/rgb_lcd_image_options.svg \
    examples/assets/rgb_lcd_image_options.ebi --format rgb565 --mask none
bmk makeapp -a -r -board esp32_s31_korvo_1 -x \
    examples/rgb_lcd_image_options.bmx
```

`examples/rgb_lcd_dirty_regions.bmx` demonstrates opt-in dirty-region tracking.
Parallel RGB panels continuously scan their framebuffer, so the example also
uses `TESP32RGBDisplay.WaitVSync()` before modifying live pixels when configured
with one framebuffer. The S31 panel profile requests two PSRAM framebuffers, so
the same application instead draws invisibly and swaps at a safe frame boundary.
After each swap the adapter copies only the presented dirty regions into the next
render buffer, preserving partial-update coherence. Dirty tracking limits update
scope; buffering or VSYNC controls when changes become visible.
`examples/rgb_lcd_triple_buffer.bmx` complements it with a complete 800x480
redraw on every frame, a moving object, and measured render and presentation
times. An RGB565 buffer at that resolution occupies 768,000 bytes. The S31
profile defaults to two buffers (1,536,000 bytes of PSRAM), while this animation
explicitly requests three (2,304,000 bytes) so rendering can continue while the
previous frame waits to be scanned out. One buffer remains the general driver
default; applications opt into the memory/performance tradeoff through
`TESP32RGBDisplayConfig.framebufferCount`.
Normal full-frame presentation preserves the newly displayed image in the next
render buffer, so applications may safely mix complete and partial updates.
The specimen instead uses `PresentDiscard` because it redraws every pixel; this
explicitly omits the coherence copy for faster full-screen animation. Dirty-
region presentation submits one framebuffer swap and copies each independent
region without copying unchanged gaps. On ESP32 targets with a Pixel
Processing Accelerator (PPA), sufficiently large RGB565 `Cls` and `FillRect`
operations are sent to that hardware automatically; smaller operations and
targets without PPA retain the portable native fallback. Applications can test
`DisplayCapabilityAcceleratedFill` when reporting or tuning their rendering
strategy, but drawing code does not need a separate PPA-specific API.
Compatible exact-size RGB565 image copies and mirroring also use the PPA when
the source is in DMA-accessible memory. Firmware-resident images and clipped
operations retain the shared native raster path. Scaling, RGB888-to-RGB565
conversion, tinting, and opacity blending use that optimized native path as
well: the PPA's sampling, conversion, and alpha rounding do not exactly match
the cross-target pixel contract, so they are deliberately not substituted. See
`examples/rgb_lcd_image_acceleration.bmx` for a generated DMA-accessible image
drawn normally and mirrored at its native size, and
`examples/rgb_lcd_image_compositing.bmx` for conversion and opacity equivalence
checks.

`examples/rgb_lcd_sprite_atlas.bmx` demonstrates the complete sprite workflow.
Six independently trimmed SVG frames are packed into one atlas by
`spriteatlas`, converted to a masked RGB565 EBI asset, and played on their
original 128x128 logical canvas. Two players animate in distant parts of the
screen, demonstrating independent old/new dirty bounds presented in one frame.
Masked RGB565 draws use the native raster path for
clipping, mirroring, tint, and opacity; an untinted opaque sprite takes the
direct-copy fast path. Regenerate and run the example from `esp32.mod` with:

```sh
spriteatlas examples/assets/rgb_lcd_sprite_atlas --symbol VisualBot \
    --page-size 512 --padding 2 --alpha-threshold 128 \
    --animation run=run0:90,run1:90,run2:90,run3:90,run4:90,run5:90 \
    run0=examples/assets/rgb_lcd_sprite_frames/run0.svg \
    run1=examples/assets/rgb_lcd_sprite_frames/run1.svg \
    run2=examples/assets/rgb_lcd_sprite_frames/run2.svg \
    run3=examples/assets/rgb_lcd_sprite_frames/run3.svg \
    run4=examples/assets/rgb_lcd_sprite_frames/run4.svg \
    run5=examples/assets/rgb_lcd_sprite_frames/run5.svg
image2embedded examples/assets/rgb_lcd_sprite_atlas.png \
    examples/assets/rgb_lcd_sprite_atlas.ebi \
    --format auto --mask auto --alpha-threshold 128
bmk makeapp -a -r -board esp32_s31_korvo_1 -x \
    examples/rgb_lcd_sprite_atlas.bmx
```

Visually similar revisions disagree about their onboard LED, so the profile
does not claim one without separate hardware verification.

For an ESP32-WROOM-32D module with 4 MiB flash, use
`-board esp32_wroom_32d`. Upload and console output use UART0 through the
carrier board's USB-to-UART bridge. The profile maps documented module pads
and internal flash signals, but deliberately does not invent carrier-board
header positions, LEDs, or buttons that are not specified by the module
datasheet.

The ESP32-C6 SuperMini likewise has its own board profile:

```sh
bmk makeapp -a -r -board esp32_c6_supermini -heap 64k -x hello.bmx
```

For the Seeed Studio XIAO ESP32-C6, use `-board xiao_esp32c6`. Its profile
identifies the D0–D10 header pins, onboard LED on GPIO15, and the GPIO3/GPIO14
antenna switch. The switch defaults to the ceramic antenna; selecting the
external antenna requires enabling the switch with GPIO3 low, then setting
GPIO14 high. Consult `bmk boardinfo -board xiao_esp32c6` before assigning pins.

For the Seeed Studio XIAO ESP32-C5, use `-board xiao_esp32c5`. The profile
maps its D0–D10 header, default I²C/SPI/UART pins, active-low user LED, and
battery-voltage sensing circuit. The onboard 8 MiB PSRAM can hold the managed
heap, for example with `-heap-region psram -heap 1m`. The battery divider is
off until GPIO26 is driven high; read it through GPIO6, then disable it to
avoid idle drain. Consult `bmk boardinfo -board xiao_esp32c5` before assigning
pins, especially the boot-strapping pins.

For the Waveshare ESP32-H2 Dev Kit N4, use `-board waveshare_h2_dev_kit_n4`.
The single USB-C connection exposes both the H2's native USB Serial/JTAG port
and an onboard CH343 UART bridge. Select the native USB port for `bmk -x` and
the console (on macOS, it appears as a `cu.usbmodem` device with USB vendor ID
`303A`). After upload, press the board's Reset button to start the new app.
If a subsequent upload cannot connect through native USB, press Reset and
retry. The CH343 bridge is a separate serial port, not the default console.
The H2 supports Bluetooth LE and IEEE 802.15.4, but not Wi-Fi.

For the M5Stack Stamp-P4, use `-board m5stack_stamp_p4`. The profile selects
ESP-IDF's P4 revision-1.x build mode, matching the tested chip revision v1.3;
an image built with IDF's default revision-3.x mode will not flash to this
board. The 32 MiB PSRAM can hold the managed heap with, for example,
`-heap-region psram -heap 1m`. The bare Stamp-P4 has no Wi-Fi or Bluetooth LE
radio; a separate companion module is required for wireless applications.
Its labeled GPIO pads are available in `bmk boardinfo -board m5stack_stamp_p4`.
The exposed `LPG8` and `LPG10` pads are GPIO8 and GPIO10 in the profile.

For the Espressif ESP32-S31-Korvo-1 V1.1, use
`-board esp32_s31_korvo_1`. Connect the UART USB-C port for automatic upload,
reset, and console output; the other USB-C connector supplies power. The board
profile describes its ES8389 audio codec, RGB LED, ADC button ladder, MicroSD
slot, camera and LCD signals, and their pin conflicts. The current shared SD
filesystem adapter uses the slot in one-bit SDMMC mode. Its 16 MiB PSRAM can
hold the managed heap with `-heap-region psram -heap auto`. ESP32-S31 support
is still marked preview in ESP-IDF 6.1: raw ADC reads work, but ESP-IDF does not
yet provide the chip with a calibrated millivolt-conversion scheme.

For the Espressif ESP32-S31-Function-CoreBoard-1, use
`-board esp32_s31_function_coreboard_1`. The profile records its 40-pin J2
header, YT8531DC Gigabit Ethernet PHY, ES8311 audio codec, microphone, amplified
speaker output, GPIO60 addressable LED, 500 mA USB 2.0 High-Speed host port,
USB Serial/JTAG port, and USB-to-UART bridge. Use the USB-to-UART Type-C port
for the default upload and console path. The 16 MiB PSRAM supports
`-heap-region psram -heap auto`. The onboard Ethernet PHY is supported by
`ESP32.Network.Ethernet` and can serve as a Thread border-router backbone.

The dual-USB 44-pin N16R8 board uses its CH343P `COM` socket for automatic
upload, reset, and console output. Its separate `USB` socket is wired directly
to the ESP32-S3 native USB/OTG interface. To use its external PSRAM-backed
managed heap:

```sh
bmk makeapp -a -r -board esp32s3_44pin_n16r8 \
    -heap-region psram -heap auto -x hello.bmx
```

For recognised profiles, `bmk` infers the ESP32 platform, compiler
architecture, and ESP-IDF target from `-board`. Explicit `-l` and `-g` options
remain available for scripts and are checked against the selected profile.

The important options are:

| Option | Meaning |
| --- | --- |
| `-l esp32` | Explicitly select ESP32; inferred from a recognised `-board` profile |
| `-g xtensa` | Explicitly select the original ESP32/ESP32-S3 architecture |
| `-g riscv32` | Explicitly select a RISC-V ESP32 architecture, such as ESP32-C3 or ESP32-C6 |
| `-board <name>` | Select a board profile |
| `-heap auto` | Use the default managed heap; currently 64 KiB in internal SRAM |
| `-heap <size>` | Set the managed heap in bytes or with `k`, `KiB`, `m`, or `MiB` |
| `-heap-region sram` | Place the managed heap in internal SRAM; this is the default |
| `-heap-region psram` | Place the managed heap in profile-declared external PSRAM |
| `-x` | Build, upload, reset, and start the application |
| `-o <name>` | Choose the output name |
| `-d` | Build with source-level GDB information |
| `-r` | Build optimised release firmware |

Without `-x`, the build produces an ELF image, flashable BIN image, and link
map. ESP-IDF's bootloader, partition table, flash arguments, and generated
configuration remain in the source file's `.bmx` build directory.

When exactly one compatible board is connected, upload selects it
automatically. Set `ESPPORT` or `esp32.port` in `custom.bmk` when more than one
device is available.

### Waveshare ESP32-P4-NANO

Use `-board waveshare_esp32_p4_nano` (alias `waveshare-p4-nano`). The
profile selects ESP32-P4 production silicon revision 3.1 or later, UART console,
16 MiB flash, 32 MiB PSRAM and dual 4 MiB OTA application partitions.
The attached revision 3.1 board booted ESP-IDF 6.1 at 400 MHz; its
32 MiB PSRAM passed the boot-time memory test at 200 MHz and was visible
through `ESP32.Hardware.PSRAM`.

The onboard IP101GRI uses RMII with an external 50 MHz reference clock. Our
Ethernet smoke test passed at 100 Mbps full duplex with DHCP, DNS, NTP and HTTP.
The microSD smoke test passed in four-bit mode at 20 MHz through host slot 1,
including write, read and remount. Slot 0 produced intermittent write errors
on the tested silicon revision. Card power is managed by LDO4 and GPIO45.
The combined storage smoke test also passed with LittleFS, SD and default
volume changes.
The ESP32-C6-MINI-1-N4 is an SDIO-connected wireless companion, not a
radio peripheral of the P4. Hosted Wi-Fi and BLE are available through
the existing portable networking APIs.
GPIO20–GPIO21 passed digital GPIO and RMT pulse loopback checks.
The ES8311 codec returned its chip ID over I2C; audio playback/recording
has not yet been tested. The board also exposes MIPI-DSI and
MIPI-CSI connectors and USB host. These descriptions are hardware metadata,
not a claim that all interfaces are implemented or hardware-tested.
The power LED is not a programmable user LED. Consult the
[manufacturer's documentation](https://docs.waveshare.com/ESP32-P4-NANO)
before using header pins that share onboard signals.

## Tool configuration

Tool locations and persistent defaults can be set in `bin/custom.bmk` within
the BlitzMax installation:

```bmk
addoption esp32.idf "/path/to/esp-idf"
addoption esp32.tools "/path/to/.espressif"
addoption esp32.python "/path/to/.espressif/python_env/idf6.1_py3.10_env"
addoption esp32.target "baguette_s3"
addoption esp32.port "/dev/cu.usbmodem101"
addoption esp32.board.dirs "/path/to/custom/board/profiles"
addoption esp32.heap.region "psram"
addoption esp32.stack "16k"
#addoption esp32.zigbee.stack "zczr"
#addoption esp32.zigbee.partitions "/path/to/zigbee-partitions.csv"
```

The corresponding environment variables are:

| `custom.bmk` key | Environment variable | Purpose |
| --- | --- | --- |
| `esp32.idf` | `IDF_PATH` | ESP-IDF root containing `tools/idf.py` |
| `esp32.tools` | `IDF_TOOLS_PATH` | ESP-IDF's downloaded-tools root |
| `esp32.python` | `IDF_PYTHON_ENV_PATH` | Matching Python environment directory or executable |
| `esp32.port` | `ESPPORT` | Serial or USB device used for inspection and upload |
| `esp32.board.dirs` | `ESP32_BOARD_DIRS` | Additional board-profile roots |
| `esp32.target` | — | Default board profile when `-board` is omitted |
| `esp32.heap.region` | — | Default managed-heap region, `sram` or `psram` |
| `esp32.stack` | — | ESP-IDF main-task stack size; defaults to `16k` for BlitzMax precise-GC call frames |
| `esp32.lp.ram` | — | LP RAM reservation for `-ulp-source`; defaults to `4k`, with a validated chip-specific maximum |
| `esp32.zigbee.stack` | `BMX_ESP32_ZIGBEE_STACK_MODE` | Zigbee library mode: `zczr` for coordinator/router or `zed` for end device |
| `esp32.zigbee.partitions` | `BMX_ESP32_ZIGBEE_PARTITIONS` | Optional Zigbee partition table; relative paths use the application's source directory |

A command-line `-board` or `-heap-region` overrides the applicable persistent
default. For settings with both forms, the `custom.bmk` option takes precedence
over its environment variable. If no port is configured, `bmk` can select an
exactly matching single connected device automatically.

An installation created by Espressif's installer normally needs no entries in
`custom.bmk`. If `esp32.idf` and `IDF_PATH` are both absent, `bmk` searches
`~/.espressif/v*/esp-idf` and selects the newest recognized version.

### Main-task stack

`esp32.stack` controls the ESP-IDF main-task stack on which the BlitzMax
application runs. It accepts a byte count or a size with a `k` or `m` suffix,
such as `24576`, `24k`, or `1m`. The default is `16k`; the minimum is 4 KiB,
`auto` is not supported, and bmk rounds the value up to a 16-byte boundary.

Use `addoption esp32.stack "32k"` in `bin/custom.bmk` for a machine-wide
default. A `pre.bmk` beside the source applies to applications in that
directory; name it `<output-name>.pre.bmk` to limit it to one application
output. In either kind of application configuration file, use:

```bmk
setoption esp32.stack 32k
```

Changing the value refreshes the generated ESP-IDF configuration on the next
build. The selected byte count is also printed in the ESP32 build summary.

A manual installation may keep the ESP-IDF checkout elsewhere while retaining
downloaded tools under `~/.espressif/tools` and versioned Python environments
under `~/.espressif/python_env`. `bmk` honours `IDF_TOOLS_PATH` and
`IDF_PYTHON_ENV_PATH` when they are set by ESP-IDF's `export.sh`. When they are
unset, it recognizes both the manual layout and Espressif's installer-managed
layout, and selects a Python environment whose `idf_version.txt` matches the
selected ESP-IDF checkout.

On Windows, separate multiple `esp32.board.dirs` or `ESP32_BOARD_DIRS` entries
with semicolons. On macOS and Linux, use colons.

## Boards and device inspection

Inspect a board profile without connecting hardware:

```sh
bmk boardinfo -l esp32 -board baguette_s3
```

The report includes the target architecture, flash and PSRAM configuration,
console transport, default buses, onboard resources, named pins, and important
pin conflicts or restrictions.

Inspect a connected device without building or flashing:

```sh
bmk deviceinfo -l esp32
```

Select a profile as well to compare the physical device with the intended build
configuration:

```sh
bmk deviceinfo -l esp32 -board baguette_c3
```

The retail board cannot be inferred reliably from its chip and flash header, so
`deviceinfo` reports detected hardware and selected configuration separately.
It warns when the configured image flash size differs from the detected flash.

Profiles live under [`boards`](boards). See the [board-profile guide](boards/README.md)
to add a board or configure an additional profile directory.

## Portable and target-specific APIs

Use `Embedded.*` when an application should compile unchanged for both Pico and
ESP32. Use the corresponding `ESP32.*` module when the application needs
ESP-IDF-specific capabilities. The target facade retains familiar operation
names where the underlying hardware concepts align.

For example, portable GPIO code imports:

```blitzmax
Import Embedded.Hardware.GPIO
```

ESP32-specific GPIO code can instead import:

```blitzmax
Import ESP32.Hardware.GPIO
```

The latter also provides ESP32 drive-capability controls. This pattern is used
throughout GPIO, time, UART, I2C, SPI, ADC, PWM, watchdog, device, random,
power, Wi-Fi, wired Ethernet, and BLE support.

## Feature guide

| Area | Primary modules | Start with |
| --- | --- | --- |
| GPIO | `Embedded.Hardware.GPIO`, `ESP32.Hardware.GPIO` | [`gpio_mirrored.bmx`](examples/gpio_mirrored.bmx), [`gpio_events.bmx`](examples/gpio_events.bmx) |
| Time and calendar | `Embedded.System.Time`, `ESP32.System.Time`, `ESP32.System.Calendar` | [`time_alarm.bmx`](examples/time_alarm.bmx), [`calendar.bmx`](examples/calendar.bmx) |
| Power | `Embedded.System.Power`, `ESP32.System.Power` | [`power.bmx`](examples/power.bmx), [`power_gpio_wake.bmx`](examples/power_gpio_wake.bmx), [`power_gpio_wake_xiao_c6.bmx`](examples/power_gpio_wake_xiao_c6.bmx) |
| UART | `Embedded.Hardware.UART`, `Embedded.IO.BufferedUART`, `ESP32.Hardware.UART` | [`uart_controller.bmx`](examples/uart_controller.bmx), [`buffered_uart.bmx`](examples/buffered_uart.bmx) |
| I2C and SPI | `Embedded.Hardware.I2C`, `Embedded.Hardware.SPI`, ESP32 facades | [`i2c_controller.bmx`](examples/i2c_controller.bmx), [`spi_controller.bmx`](examples/spi_controller.bmx) |
| Displays and touch | `Embedded.Drivers.Display`, `Embedded.Drivers.Display.Image`, `Embedded.Drivers.Display.Font`, `Embedded.Graphics2D`, `Embedded.Drivers.Displays.SSD1306`, `ESP32.Drivers.Displays.RGB`, `Embedded.Drivers.Touch`, `ESP32.Drivers.Touch.GT1151` | [`oled_042.bmx`](examples/oled_042.bmx), [`oled_042_subset.bmx`](examples/oled_042_subset.bmx), [`oled_042_image.bmx`](examples/oled_042_image.bmx), [`rgb_lcd_800x480.bmx`](examples/rgb_lcd_800x480.bmx), [`rgb_lcd_fonts.bmx`](examples/rgb_lcd_fonts.bmx), [`rgb_lcd_primitives.bmx`](examples/rgb_lcd_primitives.bmx), [`rgb_lcd_text_layout.bmx`](examples/rgb_lcd_text_layout.bmx), [`rgb_lcd_image_options.bmx`](examples/rgb_lcd_image_options.bmx), [`rgb_lcd_image_acceleration.bmx`](examples/rgb_lcd_image_acceleration.bmx), [`rgb_lcd_image_compositing.bmx`](examples/rgb_lcd_image_compositing.bmx), [`rgb_lcd_dirty_regions.bmx`](examples/rgb_lcd_dirty_regions.bmx), [`rgb_lcd_triple_buffer.bmx`](examples/rgb_lcd_triple_buffer.bmx), [`rgb_lcd_touch.bmx`](examples/rgb_lcd_touch.bmx) |
| Timed pulses (RMT) | `ESP32.Hardware.RMT` | [`rmt_pulses.bmx`](examples/rmt_pulses.bmx), [`rmt_loopback.bmx`](examples/rmt_loopback.bmx), [`rmt_ws2812_44pin.bmx`](examples/rmt_ws2812_44pin.bmx) |
| Pulse and quadrature counting | `ESP32.Hardware.PulseCounter` | [`pulse_counter.bmx`](examples/pulse_counter.bmx), [`pulse_counter_xiao_c6.bmx`](examples/pulse_counter_xiao_c6.bmx) |
| General-purpose hardware timers | `ESP32.Hardware.GPTimer` | [`gptimer.bmx`](examples/gptimer.bmx) |
| Random data | `Embedded.Random`, `ESP32.Random` | [`random_esp32.bmx`](examples/random_esp32.bmx) |
| ADC and PWM | `Embedded.Hardware.ADC`, `Embedded.Hardware.PWM`, ESP32 facades; ESP32 hardware fades and light-sleep PWM policy | [`adc_pwm.bmx`](examples/adc_pwm.bmx) |
| Watchdog and identity | `Embedded.Hardware.Watchdog`, `Embedded.System.Device`, ESP32 facades | [`watchdog_device.bmx`](examples/watchdog_device.bmx) |
| PSRAM | `ESP32.Hardware.PSRAM` | [`psram_info.bmx`](examples/psram_info.bmx) |
| Filesystems | `ESP32.Storage.LittleFS`, `ESP32.Storage.SDCard` | [`storage_smoke.bmx`](examples/storage_smoke.bmx) |
| NVS and partitions | `ESP32.Storage.NVS`, `ESP32.System.Partition` | [`nvs_settings.bmx`](examples/nvs_settings.bmx), [`nvs_boot_counter.bmx`](examples/nvs_boot_counter.bmx), [`nvs_storage.bmx`](examples/nvs_storage.bmx), [`partition_info.bmx`](examples/partition_info.bmx) |
| OTA | `ESP32.System.OTA` | [`ota_from_storage.bmx`](examples/ota_from_storage.bmx) |
| Wi-Fi and sockets | `Embedded.Network.WiFi`, `ESP32.Network.WiFi`, `BRL.Socket` | [`wifi_scan.bmx`](examples/wifi_scan.bmx), [`socket_loopback.bmx`](examples/socket_loopback.bmx) |
| Wired Ethernet | `Embedded.Network.Ethernet`, `ESP32.Network.Ethernet`, `BRL.Socket` | [`ethernet_live.bmx`](examples/ethernet_live.bmx) |
| BLE | `Embedded.Network.BLE`, `ESP32.Network.BLE` | [`ble_scan.bmx`](examples/ble_scan.bmx), [`ble_peripheral.bmx`](examples/ble_peripheral.bmx), [`ble_client.bmx`](examples/ble_client.bmx) |

Hardware resources differ between ESP32 variants. Query capabilities where the
API provides them and consult `boardinfo` before choosing pins. For example,
the Baguette C3 profile reports that its documented I2C and SPI clocks share
GPIO6, and that GPIO2, GPIO8, and GPIO9 are strapping pins. The number of UARTs,
ADC channels, and other peripherals is likewise target-dependent.

`ESP32.Hardware.RMT` owns transmit and receive channels for precisely timed
GPIO pulse sequences. It supports packed symbols, byte-to-pulse encoding,
optional carrier modulation/demodulation, and nonblocking receive with a
native buffer. Transmit calls complete before returning; an RMT interrupt
never calls BlitzMax or retains a managed array. The WS2812 example shows how
to build an LED protocol on this general API, using the 44-pin S3 board's
GPIO48 LED. Change the pin and color order for other boards.
The loopback example tests reception with a jumper from GPIO4 to GPIO5.

`ESP32.Hardware.PulseCounter` uses the PCNT peripheral to count pulses or
decode quadrature inputs without polling in application code. Channels define
the signed count action for each edge and can use a second GPIO to select or
invert direction. An optional hardware glitch filter rejects short input
pulses. Configured counters start, stop, clear, and read without managed-memory
allocation. Check `PulseCounterSupported` because PCNT availability varies by
ESP32 family. The examples generate and observe pulses on one GPIO, so their
hardware smoke test needs no jumper wire.

`ESP32.Hardware.GPTimer` provides independent up/down hardware counters,
selectable tick resolution, one-shot or automatically reloading alarms, and
raw counter access. Alarm interrupts place fixed-size records into a bounded
native queue instead of crossing into managed code. Applications can poll or
wait for those records and inspect a dropped-record count if they do not drain
the queue quickly enough.

`Embedded.System.Power.SetSleepGPIOWake` configures one or more GPIO levels to
wake returning light sleep. `ESP32.System.Power.DeepSleepUntilGPIO` provides the
separate restart-on-wake form for RTC-capable pins, while `PowerWakeGPIOs`
identifies the pin after either kind of wake. RTC-capable pins vary by chip and
are a stricter subset than light-sleep wake pins. The hardware examples cover a
classic WROOM-32D on GPIO4 and a XIAO ESP32-C6 on D0/GPIO0.

## Managed memory and PSRAM

`-heap` selects the fixed managed arena used for BlitzMax objects, strings, and
arrays. The size must be a multiple of 16 bytes. ESP-IDF and native subsystem
allocations remain outside this arena.

Boards with supported external RAM may place the managed arena in PSRAM:

```sh
bmk makeapp -a -r -l esp32 -g xtensa -board esp32s3_n8r8 \
    -heap-region psram -heap 1m -x hello.bmx
```

The selected profile must declare a fixed PSRAM capacity and supply the required
ESP-IDF settings. Unsupported combinations fail before compilation. With a
PSRAM heap, `-heap auto` keeps one eighth of the declared capacity available to
ESP-IDF and native services, with a minimum reserve of 256 KiB. Use
`ESP32.Hardware.PSRAM` to inspect capacity, free space, and managed-arena
placement.

The managed runtime is single-task. Ordinary applications should use the
provided event-based modules rather than call BlitzMax directly from interrupts
or foreign FreeRTOS tasks. Authors of native integrations should read the
[runtime integration guide](docs/runtime-integration.md).

## Filesystems and persistent storage

Importing `ESP32.Storage.LittleFS` mounts the profile's internal `storage`
partition and makes it the default filesystem. It works through the normal
`BRL.FileSystem`, stream, and text APIs:

```blitzmax
Import BRL.TextStream
Import ESP32.Storage.LittleFS

SaveText "settings", "config.txt"
Print LoadText("littlefs::config.txt")
```

On a board with a profile-defined SD slot, mount it explicitly and use the
`sd::` prefix:

```blitzmax
Import ESP32.Storage.SDCard

If MountSDCard() Then
    SaveText "archive", "sd::archive.txt"
End If
```

`littlefs::` and `sd::` always select a volume. Plain paths and `file::` use the
selected default. `SetDefaultStorageVolume("sd")` changes that default, while
`CopyFile` can copy between volumes. Cross-volume renames are rejected.

The Baguette C3 has no SD slot; use LittleFS or NVS there. Examples that name an
`sd::` path are intended for an SD-equipped profile unless adapted to use
LittleFS.

A completely erased LittleFS partition may be formatted automatically.
Unrecognised existing data is not erased implicitly. SD mounting is
non-destructive by default. `FormatLittleFS`, `FormatSDCard`, and mounting with
the SD formatting option are explicit destructive operations.

`ESP32.Storage.NVS` provides wear-levelled namespaced key/value storage for
integers, floating-point values, strings, managed byte arrays, and caller-owned
raw memory. Changes are persisted by an explicit commit. See the
[`ESP32.Storage.NVS` guide](storage.mod/nvs.mod/README.md) for naming rules,
typed reads, defaults, error handling, capacity, wear, and security guidance.

## Wi-Fi and sockets

`Embedded.Network.WiFi` provides the portable station interface. The
`ESP32.Network.WiFi` facade adds power saving, transmit power, protocols,
bandwidth, detailed station information, and concurrent SoftAP control.
`BRL.Socket` uses ESP-IDF/lwIP for UDP, TCP, address lookup, socket options, and
deferred readiness events.

[`wifi_scan.bmx`](examples/wifi_scan.bmx) needs no credentials. The live network
examples expect `wifi.conf` to contain the SSID on its first line and password
on its second. The supplied S3 examples read `sd::wifi.conf`; use a suitably
protected LittleFS path when adapting them for a board without SD storage.
Credentials are application data and are never compiled into these modules.

TLS and `Net.HTTP` integration are not currently part of this module. The HTTP
checks in the examples use plain local or test traffic.

## Hosted Wi-Fi and BLE

Some ESP32 boards have a separate wireless coprocessor instead of an
integrated Wi-Fi radio. For profiles that declare `driver=esp_hosted`,
importing ordinary `Embedded.Network.WiFi` / `ESP32.Network.WiFi` or
`Embedded.Network.BLE` / `ESP32.Network.BLE` selects the ESP-Hosted
backend automatically, according to the declared features. There is no additional
application import or compiler directive.

```sh
bmk makeapp -r -x -board waveshare-p4-nano examples/wifi_scan.bmx
```

The first qualification uses ESP-IDF 6.1, ESP-Hosted 2.13.1 and
esp_wifi_remote 1.6.5. The Nano's existing factory C6 firmware responds to
SDIO and supports Wi-Fi scan records via the bulk scan RPC; the newer
companion version query is not implemented by that factory image.
Building and flashing the P4 application does not replace companion
firmware. Both `wifi_scan.bmx` and `wifi_esp32.bmx` passed on the factory
C6, including basic Wi-Fi controls, WPA2 SoftAP lifecycle and Wi-Fi
reinitialization. `hosted_sd_coexist.bmx` passed scanning, file read/write,
unmount and remount using the alternate one-bit SDMMC slot. The ordinary
four-bit SD setting remains in effect without hosted wireless. The standard
`wifi_live.bmx` and `network_failure.bmx` tests also passed:
station association, DHCP, DNS, concurrent SoftAP, NTP/UDP, HTTP/TCP, wrong
password recovery and socket resource reuse. `hosted_mqtt_live.bmx` provides
a QoS 1 publish/subscribe roundtrip using a local MQTT broker; set its
broker address before building. The roundtrip passed against a temporary
local broker. `hosted_network_coexist.bmx` verified that Wi-Fi, wired
Ethernet and SD operate concurrently and can be shut down independently.
The network tests read Wi-Fi credentials from
`sd::wifi.conf` (SSID and password on separate lines).
Hosted BLE uses the existing NimBLE adapter with HCI carried over SDIO.
The factory companion advertises BLE support but does not implement the
newer remote controller-management RPCs. After confirming successful HCI
sync, the adapter remembers pre-enabled-controller mode for subsequent
initializations. It does not tear down the shared transport on BLE shutdown.
`ble_scan.bmx` passed, and `hosted_wifi_ble_coexist.bmx` verified scanning,
Wi-Fi DNS and independent Wi-Fi/BLE teardown and reinitialization. The
standard `ble_client.bmx` and `ble_peripheral.bmx` examples completed a
GATT discovery, write/notification roundtrip and disconnect in both role
assignments between the hosted P4 and a native Baguette S3.

For companion diagnostics and experimental staged firmware updates, explicitly
import [ESP32.Network.Hosted](network.mod/hosted.mod/README.md). The
`hosted_info.bmx` diagnostic is read-only and has passed on the Nano. Its
factory companion does not support the management queries required by OTA;
no factory firmware was replaced. End-to-end OTA and ESP-NOW are not yet
qualified. Non-hosted applications do not include the ESP-Hosted components. See
[board profile documentation](boards/README.md) for transport configuration
and independent MicroSD slot selection.

## Wired Ethernet

`Embedded.Network.Ethernet` provides portable initialization, teardown, link
events, DHCP waiting, IPv4 details, MAC address, speed, and duplex queries.
Sockets, DNS, and ordinary UDP/TCP traffic use `BRL.Socket` exactly as they do
over Wi-Fi. Native Ethernet callbacks are deferred through the normal embedded
event queue.

`ESP32.Network.Ethernet` selects its MAC, PHY, interface, and pins entirely from
the active board profile. It also exposes the PHY address and ESP-IDF routing
controls. ESP-IDF gives its default Ethernet interface route priority 50 and a
Wi-Fi station priority 100, so Wi-Fi is normally preferred while both links are
up. `EthernetMakeDefault()` explicitly selects Ethernet; alternatively,
`EthernetSetRoutePriority()` can adjust its automatic routing priority.

The first qualified adapter is the ESP32-S31-Function-CoreBoard-1 onboard
YT8531DC PHY over RGMII. Its profile also selects APLL for the RGMII transmit
clock because the board's 200 MHz PSRAM occupies MPLL. The Waveshare ESP32-P4-NANO
uses an IP101GRI RMII PHY with an external reference clock. Applications on profiles
without a supported Ethernet resource fail at build time rather than silently
using guessed wiring. [`ethernet_live.bmx`](examples/ethernet_live.bmx) verifies
DHCP, DNS, NTP over UDP, HTTP over TCP, and guarded teardown.

## Bluetooth Low Energy

`Embedded.Network.BLE` provides portable lifecycle, discovery, central, GATT
peripheral, security, bonding, and connection-management APIs.
`ESP32.Network.BLE` supplies the ESP-IDF NimBLE adapter and ESP32 result names.
Importing BLE enables the Bluetooth components for that application; programs
which do not import it retain a smaller non-Bluetooth build.

Useful examples include:

- [`ble_scan.bmx`](examples/ble_scan.bmx): active discovery.
- [`ble_peripheral.bmx`](examples/ble_peripheral.bmx): read, write, and notify.
- [`ble_client.bmx`](examples/ble_client.bmx): discovery and central operations.
- [`ble_gatt_long_client.bmx`](examples/ble_gatt_long_client.bmx): MTU negotiation and 512-byte GATT values.
- [`ble_indication_peripheral.bmx`](examples/ble_indication_peripheral.bmx): acknowledged indications.
- [`ble_secure_peripheral.bmx`](examples/ble_secure_peripheral.bmx): encryption and persistent bonding.
- [`ble_passkey_peripheral.bmx`](examples/ble_passkey_peripheral.bmx): authenticated passkey pairing.
- [`ble_connection_management.bmx`](examples/ble_connection_management.bmx): connection, RSSI, parameters, PHY, and bond management.

BLE callbacks are converted into normal deferred BlitzMax events. Call
`PollSystem`, `WaitSystem`, or use `BRL.EventQueue` so those events are drained.

## OTA updates

`ESP32.System.OTA` accepts firmware from a byte array, caller-owned raw memory,
or any `TStream`, including LittleFS, SD, and network streams. Finishing an
update validates the complete ESP-IDF application image; activating it is a
separate decision.

After a provisional boot, the new application should run its own startup checks
and confirm the image:

```blitzmax
Local state:UInt
If OTARunningImageState(state) = 0 And state = OTAImageStatePendingVerify Then
    If OTAMarkRunningImageValid() <> 0 Then RuntimeError "Could not confirm OTA image"
End If
```

[`ota_network_receiver.bmx`](examples/ota_network_receiver.bmx) and
[`ota_upload_client.bmx`](examples/ota_upload_client.bmx) demonstrate a simple
desktop-to-device development workflow. Their small TCP protocol has no peer
authentication or transport encryption and must not be exposed as a production
Internet-facing update service.

The Baguette S3 partition layout contains two 2 MiB OTA slots and 4024 KiB of
LittleFS. The Baguette C3 layout contains two 1.5 MiB OTA slots and 952 KiB of
LittleFS. When moving from another partition layout, flash the generated
bootloader, partition table, application, and initial OTA metadata together.
Back up persistent data first because changing partition offsets makes the old
filesystem inaccessible.

## Hardware regression tests

The hardware runner builds, flashes, and checks self-verifying examples on a
connected board. It supports `esp32_wroom_32d`, `baguette_s3`, `esp32s3_44pin_n16r8`,
`xiao_esp32s3_plus`, `xiao_esp32c6`, `xiao_esp32c5`,
`waveshare_h2_dev_kit_n4`, `m5stack_stamp_p4`, `esp32_s31_korvo_1`, and
`esp32_s31_function_coreboard_1`; the complete suite has been verified on the
Baguette S3 and XIAO C6. The S31 Korvo random, time/alarm, mirrored GPIO,
ADC/PWM, and PSRAM checks have been verified on a V1.1 board, along with its
onboard GPIO37 WS2812 through RMT. The `basic`,
`loopback`, and `psram` suites have each been verified on the XIAO C5. The
`basic` and `loopback` suites have each been verified on the Waveshare H2 Dev
Kit N4; its native USB port required a physical Reset between those suite runs.
The `basic` checks (with the P4-specific ADC input), LPG8–LPG10 `loopback`,
and `psram` suites have been verified on the Stamp-P4.
The ESP32-WROOM-32D `basic` suite has been verified on a revision-3.1
ESP32-D0WD-V3 module with 4 MiB flash. Its ADC/PWM test uses GPIO32, GPIO25,
and GPIO26 rather than the defaults used by newer ESP32 families.
The S31 Function-CoreBoard-1 `basic`, `psram`, and `ethernet` suites have also
been verified, together with its GPIO60 WS2812 through RMT. Its Ethernet test
negotiated 1000 Mbps full duplex and completed DHCP, DNS, UDP, and TCP traffic.
It checks the detected chip and flash against the board profile before
flashing and stops if they disagree. It does not format storage, join Wi-Fi, or
alter OTA partitions beyond the normal application upload.

Set the serial port for the connected board and run the basic suite:

```sh
ESP32_TEST_BOARD=baguette_s3 ESP32_TEST_PORT=/dev/cu.usbmodem101 \
    ./tests/run_hardware.sh basic
```

For the RMT receive/transmit loopback, connect GPIO4 to GPIO5 and run
`./tests/run_hardware.sh loopback` with the same variables. On the XIAO C5,
connect D3/GPIO7 to D4/GPIO23 instead; on the XIAO C6, connect D3/GPIO21 to
D4/GPIO22. The runner selects the board-specific loopback example. `all` runs
both the basic and loopback suites.
On the S31 Function-CoreBoard-1, attach Ethernet to a DHCP-enabled network and
run `./tests/run_hardware.sh ethernet`. This live suite also requires Internet
access for its NTP and plain-HTTP checks.
On the 44-pin S3, use its USB-to-UART `COM` socket. The runner needs
Python with `pyserial`; set `ESP32_TEST_PYTHON` to the ESP-IDF Tools Python if
your system Python does not have it. Test output is checked after an automatic
board reset, and the runner stops on the first missing pass result.

On the PSRAM-equipped XIAO S3 Plus or 44-pin S3, run
`./tests/run_hardware.sh psram` to verify that a managed arena can be placed
in PSRAM. The XIAO S3 Plus uses its native USB Serial/JTAG port.

## Troubleshooting

- **Architecture mismatch:** omit `-g` and let the board profile select it, or
  use `-g xtensa` for the original ESP32 and S3 and `-g riscv32` for C3/C6.
- **More than one serial device:** set `ESPPORT` or `esp32.port`.
- **Uncertain board configuration:** compare `boardinfo` with `deviceinfo`.
- **Application does not fit:** inspect the reported image size and the selected
  profile's application partitions.
- **SD mount fails:** confirm that the profile defines an SD resource, a card is
  inserted, and it has a supported FAT filesystem. Formatting is never the
  default recovery action.
- **No deferred network/BLE events:** ensure the program regularly calls
  `PollSystem`, `WaitSystem`, or uses `BRL.EventQueue`.

## Further documentation

- [Board profiles](boards/README.md)
- [Runtime integration and contributor notes](docs/runtime-integration.md)
- [Examples](examples)
