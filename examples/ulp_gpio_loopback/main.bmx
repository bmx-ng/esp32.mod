SuperStrict
Import BRL.StandardIO
Import ESP32.LP

Global passed:Int {lp_shared}

Delay 1500
If LPWokeMainCPU() Or passed = 3 Then
    While True
        Print "LP GPIO loopback mask=" + passed
        Delay 1000
    Wend
End If
If Not LPPrepareGPIOInput(0) Or Not LPPrepareGPIOInput(1) Then RuntimeError "LP GPIO setup failed"
If LPEnableWakeup() <> 0 Then RuntimeError "LP wakeup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP GPIO loopback started"
LPDeepSleep()
