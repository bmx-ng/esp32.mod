SuperStrict
Import BRL.StandardIO
Import Embedded.Math.Filters
Import ESP32.LP
Include "shared.bmx"

Delay 1500
If LPWokeMainCPU() Then
    Local state:SFilterState
    state.previous = 600
    Local expected:Int = FilterNext(state, 1250)
    Local valid:Int = expected = 800 And state.previous = 1000 And filteredReading = expected
    While True
        Print "LP modules pass=" + valid + ", main=" + expected + ", LP=" + filteredReading
        Delay 1000
    Wend
End If

If LPEnableWakeup() <> 0 Then RuntimeError "LP wakeup setup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP module test started; entering deep sleep"
LPDeepSleep()
