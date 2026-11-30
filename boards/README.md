# ESP32 board profiles

Each directory is one board profile. bmk loads these files only when targeting
ESP32; applications obtain the selected defaults through the normal ESP32 and
Embedded APIs.

`board.ini` uses the versioned `format=1` schema. Its stable sections are:

- `[board]`: display name, vendor, profile kind, aliases, ESP-IDF target,
  module, and documentation links.
- `[build]`: flash, PSRAM, optional `sdkconfig_defaults`, and optional partition
  table settings.
- `[console]`: the default console transport.
- `[bus.<type>.<name>]`: named I2C, SPI, or UART defaults.
- `[resource.<name>]`: onboard LEDs, buttons, storage, connectors, and similar
  developer-visible facilities.
- `[constraint.<name>]`: occupied, shared, strapping, input-only, or otherwise
  noteworthy pins.

`pins.csv` is optional and has exactly four columns:

```text
name,gpio,connector,position
```

Names are stable symbolic references used by buses, resources, constraints,
and the generated build header. `connector` and `position` describe the
physical board location when the manufacturer publishes an unambiguous map.

Build-side files such as `sdkconfig.defaults` and partition CSVs belong in the
same profile directory and are referenced by safe relative paths from
`board.ini`.

A `partitions` entry in `[build]` selects the board's partition CSV. Persistent
internal storage uses a data partition named `storage` with subtype
`littlefs`. An SD resource names its controller and signal pins; this is board
wiring metadata, not evidence that a card is present or formatted.
Use `interface=sdmmc_4bit` with `data0` through `data3` to enable
four-bit transfers; existing one-bit profiles retain their original behavior. An
optional `frequency` sets the maximum SDMMC clock in Hz (400 kHz to 40 MHz).
An optional `[resource.microsd_power]` specifies an on-chip regulator
(`type=on_chip_ldo`, `controller` = LDO channel), a power-enable `pin` and
`active=low` or `active=high`. The filesystem adapter owns the regulator and
switch while the card is mounted.

An OTA-capable table has an `otadata` data partition and at least two `ota_n`
application slots. Application slots must be large enough for the complete
firmware image. Enabling rollback in `sdkconfig.defaults` makes a newly booted
image provisional until it explicitly confirms that it is working.

An onboard Ethernet resource records its PHY `type`, MAC/PHY `interface`, and
named signal pins. RGMII profiles use `mdc`, `mdio`, `reset`, optional
`interrupt`, `tx_clock`, `rx_clock`, `tx_control`, `rx_control`, and
`txd0`-`txd3`/`rxd0`-`rxd3`. `phy_ref_clock` is available when the board routes
one. Clock-source constraints belong in the profile's `sdkconfig.defaults`.
For externally clocked RMII, use the shared reference-clock GPIO for both
`tx_clock` and `rx_clock`, and the TX enable and CRS_DV pins for
`tx_control` and `rx_control` respectively.
These fields describe fixed board wiring; they do not claim that a cable, DHCP
server, or reachable network is present.

A board with an external ESP wireless processor can declare a
`[resource.wireless_companion]` with `driver=esp_hosted`. The `target`
identifies the remote chip; `features=wifi,ble` declares the supported radio
services (omit an unsupported service). `interface=sdio` selects the current transport,
`controller` is its SDMMC slot, and `frequency` is the bus clock in Hz.
`clock`, `command`, `data0` through `data3` and `reset` refer to
named host GPIOs. `active=high` means the companion enable signal is high
during normal operation (low during reset); use `active=low` for an
inverted enable circuit. This label follows ESP-Hosted's configuration.
The companion firmware must implement the same transport and compatible RPCs.

When the ordinary MicroSD slot conflicts with the hosted transport, an
optional `[resource.microsd_hosted]` may override its `controller` (slot)
and `interface` (one- or four-bit). Card signal pins and power wiring are
inherited from the normal MicroSD resources. Without an alternative,
a conflicting wireless/card build is rejected rather than reconfiguring an
active bus. The alternative is applied only to hosted-radio applications.

An onboard display resource records its controller `driver`, named `bus`, bus
`address` where applicable, visible `width` and `height`, `pixel_format`, and
any controller-RAM `x_offset`, `y_offset`, or mounting `rotation`. These are physical panel
properties. Higher-level drawing and UI libraries consume them through the
shared display driver rather than owning the board transport.

Use `bmk boardinfo -l esp32 -board <profile>` to inspect the resolved data.
Extra board roots can be configured with `esp32.board.dirs` in `custom.bmk` or
the platform path-list environment variable `ESP32_BOARD_DIRS`. A custom
profile name or alias must not collide with an installed profile.

Generic profiles describe ESP-IDF SoC targets, not particular retail boards.
Their initial target set follows the current MicroPython ESP32 port catalogue;
specific board metadata should be added only from reliable board or module
documentation. A matching chip and flash size is not sufficient to infer a
retail board automatically.
