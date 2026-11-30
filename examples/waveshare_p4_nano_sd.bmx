SuperStrict

Framework BRL.StandardIO
Import BRL.FileSystem
Import BRL.TextStream
Import ESP32.Storage.SDCard

' Run on the Waveshare ESP32-P4-NANO with a FAT-formatted microSD card.
' MountSDCard(True) may format the card; this example preserves existing data.
Delay(1500)
Print "Mounting SD card"
If Not MountSDCard() Then RuntimeError "SD mount failed: " + SDCardLastError()
Print "SD capacity: " + SDCardCapacity()
Print "SD free: " + SDCardFree()

Local path:String = "sd::blitzmax-p4-nano-test.txt"
If FileType(path) <> FILETYPE_NONE Then RuntimeError "Test file already exists: " + path
Local payload:String = "BlitzMax SDMMC verification"
If Not SaveText(payload, path) Then RuntimeError "SD write failed"
If LoadText(path) <> payload Then RuntimeError "SD read failed"
If Not UnmountSDCard() Then RuntimeError "SD unmount failed"
If Not MountSDCard() Then RuntimeError "SD remount failed: " + SDCardLastError()
If LoadText(path) <> payload Then RuntimeError "SD persistence failed"
If Not DeleteFile(path) Then RuntimeError "SD cleanup failed"
If Not UnmountSDCard() Then RuntimeError "SD final unmount failed"
Print "SD mount/write/read/remount passed"
