SuperStrict
Import BRL.StandardIO
Import ESP32.LP

Global pulses:Int {lp_shared}
Global failed:Int {lp_shared}

Delay 1500
If LPWokeMainCPU() Then
    While True
        Print "LP GPIO interrupts=" + pulses + ", failed=" + failed
        Delay 1000
    Wend
End If
If Not LPPrepareGPIOInput(0) Or Not LPPrepareGPIOInput(1) Then RuntimeError "LP GPIO setup failed"
If LPEnableWakeup() <> 0 Then RuntimeError "LP wakeup setup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP GPIO interrupt test started; entering deep sleep"
LPDeepSleep()
