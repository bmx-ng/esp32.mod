SuperStrict

Framework BRL.EventQueue
Import BRL.StandardIO
Import BRL.TextStream
Import ESP32.Network.WiFi
Import ESP32.Storage.SDCard
Import Embedded.Network.MQTT

' Set the broker host and optionally its port before building.
' Wi-Fi credentials remain in sd::wifi.conf and are not compiled in.
Const BrokerHost:String = "<broker-ip-or-hostname>"
Const BrokerPort:Int = 1883
Const TestTopic:String = "blitzmax/hosted/diagnostic"
Const TestMessage:String = "hosted-mqtt-roundtrip"

Delay(1500)
If BrokerHost = "<broker-ip-or-hostname>" Then RuntimeError "Set BrokerHost"
If Not MountSDCard() Then RuntimeError "SD card mount failed: " + SDCardLastError()
Local settings:String[] = LoadText("sd::wifi.conf").Replace("~r", "").Split("~n")
If settings.length < 2 Or Not settings[0] Then RuntimeError "Expected Wi-Fi credentials in sd::wifi.conf"
If WiFiInitialize(WiFiCountryUK) <> 0 Then RuntimeError "WiFi initialization failed"
Local result:Int = WiFiConnectWait(settings[0], settings[1], WiFiAuthenticationWPA2MixedPSK, 3, 20000, 1000)
settings = Null
If result <> 0 Then RuntimeError "WiFi connection failed: " + result
Print "WiFi connected for MQTT"

Local mqtt:TMQTTClient = New TMQTTClient
mqtt.host = BrokerHost
mqtt.port = BrokerPort
mqtt.clientId = "blitzmax-hosted-diagnostic"
mqtt.autoReconnect = False
If mqtt.Subscribe(TestTopic, 1) <> 0 Then RuntimeError "MQTT subscription setup failed"
If mqtt.Connect() <> 0 Then RuntimeError "MQTT start failed"
Local started:UInt = MilliSecs()
Local received:Int
Repeat
	Select PollEvent()
		Case EVENT_MQTTCONNECTED
			If EventSource() = mqtt Then
				Print "MQTT connected"
				If mqtt.PublishText(TestTopic, TestMessage, 1) <> 0 Then RuntimeError "MQTT publish failed"
			End If
		Case EVENT_MQTTMESSAGE
			If EventSource() = mqtt Then
				Local message:TMQTTMessage = TMQTTMessage(EventExtra())
				If message.topic = TestTopic And message.Text() = TestMessage Then
					received = True
					Exit
				End If
			End If
		Case EVENT_MQTTERROR, EVENT_MQTTDISCONNECTED
			If EventSource() = mqtt Then RuntimeError "MQTT transport failure: " + EventData()
	End Select
	Delay(1)
Until MilliSecs() - started >= 20000
If Not received Then RuntimeError "MQTT roundtrip timed out"
mqtt.Disconnect()
If WiFiDisconnect() <> 0 Then RuntimeError "WiFi disconnect failed"
If WiFiDeinitialize() <> 0 Then RuntimeError "WiFi teardown failed"
If Not UnmountSDCard() Then RuntimeError "SD unmount failed"
Print "Hosted MQTT roundtrip passed"
