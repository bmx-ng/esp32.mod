SuperStrict
Import BRL.StandardIO
Import ESP32.LP

Global ticks:Int {lp_shared}
Global failed:Int {lp_shared}

Delay 1500
If LPWokeMainCPU() Then
    While True
        Print "LP timer interrupts=" + ticks + ", failed=" + failed
        Delay 1000
    Wend
End If

If LPEnableWakeup() <> 0 Then RuntimeError "LP wakeup setup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP timer interrupt started; entering deep sleep"
LPDeepSleep()
