SuperStrict
Import BRL.StandardIO
Import ESP32.LP

Global count:Int {lp_shared}

Delay 1500
If LPWokeMainCPU() Then
    While True
        Print "LP periodic wake: count=" + count
        Delay 1000
    Wend
End If

If LPEnableWakeup() <> 0 Then RuntimeError "LP wakeup setup failed"
If LPStartPeriodic(1000) <> 0 Then RuntimeError "LP periodic start failed"
Print "LP periodic timer started; entering deep sleep"
LPDeepSleep()
