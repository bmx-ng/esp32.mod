SuperStrict
Import BRL.StandardIO
Import ESP32.LP

Include "shared.bmx"

Delay 1500
If LPWokeMainCPU() Then
    Local valid:Int = report.sequence = 123456 And report.reading.flags = $A5 And report.reading.value = -1234 And report.reading.channel = 60000
    For Local i:Int = 0 Until 3
        valid :& report.samples[i] = 1000 + i * 17
        valid :& readings[i].flags = $80 + i
        valid :& readings[i].value = -2000 - i * 33
        valid :& readings[i].channel = 50000 + i
    Next
    For Local i:Int = 0 Until 4
        valid :& samples[i] = 10000 + i * 100
    Next
    For Local i:Int = 0 Until 5
        valid :& report.codes[i] = $F0 + i
        valid :& bytes[i] = $E0 + i
    Next
    While True
        Print "LP shared aggregates pass=" + valid
        Print "sequence=" + report.sequence + ", value=" + report.reading.value + ", channel=" + Int(report.reading.channel)
        Delay 1000
    Wend
End If

If LPEnableWakeup() <> 0 Then RuntimeError "LP wakeup setup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP shared aggregate test started; entering deep sleep"
LPDeepSleep()
