SuperStrict

Framework BRL.EventQueue
Import BRL.StandardIO
Import BRL.FileSystem
Import BRL.TextStream
Import ESP32.Network.WiFi
Import ESP32.Network.Ethernet
Import ESP32.Storage.SDCard

' Requires a hosted radio, independent SDMMC slots and wired Ethernet.
' Place the SSID and password on the first two lines of sd::wifi.conf.
Delay(1500)
If Not MountSDCard() Then RuntimeError "SD mount failed"
Local settings:String[] = LoadText("sd::wifi.conf").Replace("~r", "").Split("~n")
If settings.length < 2 Or Not settings[0] Then RuntimeError "Expected Wi-Fi credentials in sd::wifi.conf"
If WiFiInitialize(WiFiCountryUK) <> 0 Then RuntimeError "WiFi initialization failed"
Local result:Int = WiFiConnectWait(settings[0], settings[1], WiFiAuthenticationWPA2MixedPSK, 3, 20000, 1000)
settings = Null
If result <> 0 Then RuntimeError "WiFi connection failed: " + result
Print "WiFi connected"

result = EthernetInitialize()
If result <> 0 Then RuntimeError "Ethernet initialization failed: " + EthernetResultName(result)
If EthernetWaitForIP(20000) <> 0 Then RuntimeError "Ethernet DHCP timed out"
If WiFiLinkStatus() <> WiFiLinkUp Then RuntimeError "Ethernet disrupted WiFi"
Print "Ethernet connected with WiFi still up"

Local path:String = "sd::blitzmax-hosted-network-test.txt"
If FileType(path) <> FILETYPE_NONE Then RuntimeError "Test file already exists: " + path
If Not SaveText("simultaneous Ethernet and WiFi", path) Then RuntimeError "SD write failed"
If LoadText(path) <> "simultaneous Ethernet and WiFi" Then RuntimeError "SD read failed"
If Not DeleteFile(path) Then RuntimeError "SD cleanup failed"
Print "SD read/write passed with both links up"

If EthernetMakeDefault() <> 0 Or Not EthernetIsDefault() Then RuntimeError "Ethernet default selection failed"
If WiFiLinkStatus() <> WiFiLinkUp Then RuntimeError "Default route selection disrupted WiFi"
If WiFiDisconnect() <> 0 Then RuntimeError "WiFi disconnect failed"
If WiFiDeinitialize() <> 0 Then RuntimeError "WiFi teardown failed"
If Not EthernetIPv4Address() Then RuntimeError "WiFi teardown disrupted Ethernet"
If EthernetDeinitialize() <> 0 Then RuntimeError "Ethernet teardown failed"
If Not UnmountSDCard() Then RuntimeError "SD unmount failed"
Print "Hosted WiFi, Ethernet and SD coexistence passed"
