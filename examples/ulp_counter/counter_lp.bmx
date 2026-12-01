SuperStrict

Import ESP32.LP

' The HP program declares the same shared global.
Global counter:Int {lp_shared}

Function AdvanceCounter:Int(value:Int)
	Return value + 1
End Function

While True
	counter = AdvanceCounter(counter)
	If counter >= 3 Then
		LPWakeMainCPU()
		While True
			Delay 1000
		Wend
	End If
	Delay 1000
Wend
