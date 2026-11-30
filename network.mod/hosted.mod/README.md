# ESP32.Network.Hosted

Manage the wireless companion on boards that declare an ESP-Hosted transport in
their board profile. Ordinary Wi-Fi and BLE applications do not need to import
this module. Importing it explicitly also enables the transport in management-only
applications.

## Identifying the companion

```blitzmax
SuperStrict
Framework BRL.StandardIO
Import ESP32.Network.Hosted

Local result:Int = HostedConnect()
If result Then RuntimeError HostedResultName(result)

Print "Configured target: " + HostedConfiguredTarget()
Print "Host library: " + HostedHostVersion()

Local major:UInt, minor:UInt, patch:UInt
If HostedFirmwareVersion(major, minor, patch) = 0 Then
    Print "Companion firmware: " + major + "." + minor + "." + patch
Else
    Print "Companion firmware version unavailable"
End If

Local chip:UInt, target:String
If HostedCompanionIdentity(chip, target) = 0 Then Print target
Print "OTA preflight: " + HostedResultName(HostedOTAPreflight())
```

For example, build the read-only diagnostic with:

```sh
bmk makeapp -r -x -board waveshare-p4-nano examples/hosted_info.bmx
```

The configured target and host library version do not identify the firmware
running on the companion. Older factory firmware may support Wi-Fi and BLE
without supporting the newer identity or version queries. Failure of those
queries is not necessarily a transport failure.

## Companion firmware updates

**Experimental:** the management diagnostic has been tested on the P4-NANO
factory firmware, but staging and activation have not yet been qualified on
hardware. The factory firmware cannot pass preflight. Never attempt an update
without a verified independent recovery method and a backup of the original
companion firmware.

The update is distinct from updating the main processor application. Only a
trusted companion application image built for the exact hardware, transport,
partition layout and expected ESP-Hosted protocol should be used. A merged flash
image, bootloader or host application is not a companion application image.
Header and project-name checks are compatibility checks, not authentication.

Call the APIs synchronously from the application owner task, with Wi-Fi and BLE
shut down. Do not start either radio during an update.

| Operation | Purpose |
| --- | --- |
| `HostedConnect()` | Establish the management transport. |
| `HostedOTAPreflight()` | Check live identity, supported firmware version, application descriptor and idle radios. |
| `HostedValidateImage(firstChunk)` | Check the first chunk's application header and target. |
| `HostedOTABegin(firstChunk, totalSize)` | Start transfer and send the first chunk. |
| `HostedOTAWrite(chunk)` | Transfer successive chunks, in order. |
| `HostedOTAFinish()` | Validate and stage a complete transfer without requesting activation. |
| `HostedOTAActivate()` | Explicitly request activation of the staged image. |
| `HostedOTAAbandon()` | Stop local operation without sending finish or activate. |
| `HostedOTAState()` | Inspect the local update state. |
| `HostedOTABytesWritten()` / `HostedOTAExpectedSize()` | Inspect acknowledged progress. |

All operations returning an error status use zero for success.
`HostedResultName` converts it to an ESP-IDF error name. Chunks must be
nonempty and no larger than `HostedOTAChunkSize` (1024 bytes); the first must
contain the complete application descriptor. Supply the exact image size,
without adding padding. The total must match before finishing.

The preflight permits only identified ESP-Hosted 2.6 or later in the 2.x
series, and the image project name must match the remote application. Older
firmware may combine finishing and activation, so it is deliberately rejected.

The local state progression is idle → writing → staged → activated. A
transport failure during OTA puts the session into a terminal failed state;
do not retry chunks or issue activation. There is no remote abort RPC in the
pinned ESP-Hosted version. Abandoning only stops the local session. Restart
and re-establish the companion's state before attempting another update.

Activation acknowledgement does not prove the new application booted
successfully. Check firmware version, identity and radio operation after
restart. Two OTA slots and separate activation do not guarantee automatic
rollback; independent recovery remains essential.

See [ESP-Hosted](https://github.com/espressif/esp-hosted-mcu) for upstream
companion firmware and protocol information.
