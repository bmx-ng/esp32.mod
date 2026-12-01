SuperStrict

Import BRL.StandardIO

Import ESP32.LP

Global counter:Int {lp_shared}

' USB-Serial/JTAG re-enumerates after deep sleep. Opening it may reset the HP
' CPU and clear the wake cause, so also inspect the LP-owned RTC counter.
Delay 1500
Local woke:Int = LPWokeMainCPU()
If woke Or counter = 3 Then
	While True
		If woke Then
			Print "LP Core woke HP CPU; counter=" + counter
		Else
			Print "LP Core counter=" + counter
		End If
		Delay 1000
	Wend
End If

If LPEnableWakeup() <> 0 Then RuntimeError "LP Core wakeup setup failed"
If LPStart() <> 0 Then RuntimeError "LP Core start failed"
Print "LP Core started; entering deep sleep"
LPDeepSleep()
