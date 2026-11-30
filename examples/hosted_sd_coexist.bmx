SuperStrict

Framework BRL.EventQueue
Import BRL.StandardIO
Import BRL.FileSystem
Import BRL.TextStream
Import ESP32.Network.WiFi
Import ESP32.Storage.SDCard

' A hosted-radio board with a profile-defined independent MicroSD slot.
Function ScanNetworks:Int()
	If WiFiStartScan() <> 0 Then RuntimeError "WiFi scan failed to start"
	Local started:UInt = MilliSecs()
	Local count:Int
	Repeat
		Select PollEvent()
			Case EVENT_WIFISCANRESULT
				count :+ 1
			Case EVENT_WIFISCANCOMPLETE
				Print "WiFi scan complete, records=" + count
				Return count
		End Select
		Delay(1)
	Until MilliSecs() - started >= 20000
	RuntimeError "WiFi scan timed out"
End Function

Delay(1500)
If WiFiInitialize(WiFiCountryUK) <> 0 Then RuntimeError "WiFi initialization failed"
If ScanNetworks() = 0 Then RuntimeError "No scan records received"

If Not MountSDCard() Then RuntimeError "SD mount failed: " + SDCardLastError()
Print "SD capacity: " + SDCardCapacity()
Local path:String = "sd::blitzmax-hosted-test.txt"
If FileType(path) <> FILETYPE_NONE Then RuntimeError "Test file exists: " + path
Local payload:String = "Hosted WiFi and SD coexistence"
If Not SaveText(payload, path) Or LoadText(path) <> payload Then RuntimeError "SD read/write failed"
If ScanNetworks() = 0 Then RuntimeError "No scan records received with SD mounted"
If LoadText(path) <> payload Then RuntimeError "SD read after WiFi scan failed"
If Not UnmountSDCard() Then RuntimeError "SD unmount failed"
If ScanNetworks() = 0 Then RuntimeError "WiFi failed after SD unmount"
If Not MountSDCard() Then RuntimeError "SD remount failed: " + SDCardLastError()
If LoadText(path) <> payload Then RuntimeError "SD persistence failed"
If Not DeleteFile(path) Then RuntimeError "SD cleanup failed"
If Not UnmountSDCard() Then RuntimeError "SD final unmount failed"
If WiFiDeinitialize() <> 0 Then RuntimeError "WiFi teardown failed"
Print "Hosted WiFi and SD coexistence passed"
