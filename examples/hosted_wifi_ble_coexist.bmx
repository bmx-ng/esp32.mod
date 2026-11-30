SuperStrict

Framework BRL.EventQueue
Import BRL.StandardIO
Import BRL.TextStream
Import BRL.Socket
Import ESP32.Network.WiFi
Import ESP32.Network.BLE
Import ESP32.Storage.SDCard

Function ScanBLE()
	Local result:Int = BLEStartScan(3000, True, True)
	If result <> 0 Then RuntimeError "BLE scan failed: " + BLEResultName(result)
	Local count:Int
	Local started:UInt = MilliSecs()
	Repeat
		Select PollEvent()
			Case EVENT_BLESCANRESULT
				count :+ 1
			Case EVENT_BLESCANCOMPLETE
				Print "BLE scan completed with " + count + " reports"
				Return
			Case EVENT_BLERESET
				RuntimeError "BLE reset: " + EventData()
		End Select
		Delay(1)
	Until MilliSecs() - started >= 10000
	RuntimeError "BLE scan completion timed out"
End Function

Function ConnectWiFi()
	If Not MountSDCard() Then RuntimeError "SD card mount failed"
	Local settings:String[] = LoadText("sd::wifi.conf").Replace("~r", "").Split("~n")
	If settings.length < 2 Or Not settings[0] Then RuntimeError "Missing Wi-Fi configuration"
	If WiFiInitialize(WiFiCountryUK) <> 0 Then RuntimeError "WiFi initialization failed"
	Local result:Int = WiFiConnectWait(settings[0], settings[1], WiFiAuthenticationWPA2MixedPSK, 3, 20000, 1000)
	settings = Null
	If result <> 0 Then RuntimeError "WiFi connection failed: " + result
	Print "WiFi connected"
End Function

Function StartBLE()
	Local result:Int = BLEInitialize("BlitzMax Hosted")
	If result <> 0 Then RuntimeError "BLE initialization failed: " + BLEResultName(result)
	If Not BLEWaitReady() Then RuntimeError "BLE host did not become ready"
	Print "BLE ready"
End Function

Delay(1500)
ConnectWiFi()
StartBLE()
ScanBLE()
If WiFiLinkStatus() <> WiFiLinkUp Then RuntimeError "BLE disrupted WiFi"
Local addresses:TAddrInfo[] = AddrInfo("example.com", "80", AF_INET_)
If Not addresses Or Not addresses.length Then RuntimeError "WiFi DNS failed while BLE active"
Print "WiFi DNS passed with BLE active"
If BLEDeinitialize() <> 0 Then RuntimeError "BLE teardown failed"
If WiFiLinkStatus() <> WiFiLinkUp Then RuntimeError "BLE teardown disrupted WiFi"
Print "WiFi survived BLE teardown"

StartBLE()
If WiFiDisconnect() <> 0 Then RuntimeError "WiFi disconnect failed"
If WiFiDeinitialize() <> 0 Then RuntimeError "WiFi teardown failed"
If Not BLEReady() Then RuntimeError "WiFi teardown disrupted BLE"
ScanBLE()
If BLEDeinitialize() <> 0 Then RuntimeError "Second BLE teardown failed"
If Not UnmountSDCard() Then RuntimeError "SD unmount failed"
Print "Hosted WiFi and BLE coexistence passed"
