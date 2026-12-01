SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Include "shared.bmx"

Delay 1500
If LPWokeMainCPU() Then
    While True
        Print "LP UART pass=" + passed + ", written=" + written + ", received=" + received
        Print "empty=" + emptyRead + ", partial=" + partialRead + ", recovered=" + recovered + ", errors=" + errors
        Print "idle=" + idleLevel + ", initial=" + initialRead + ", bytes=" + Int(captured[0]) + "," + Int(captured[1]) + "," + Int(captured[2]) + "," + Int(captured[3]) + "," + Int(captured[4])
        Delay 1000
    Wend
End If

' P4 Nano uses the LP GPIO matrix. C5 and C6 use the same numbers as
' their fixed LP UART pins. Check the physical board before wiring.
If Not LPPrepareUART(5, 4, 9600) Then RuntimeError "LP UART setup failed"
If LPEnableWakeup() <> 0 Then RuntimeError "LP wakeup setup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP UART started; entering deep sleep"
LPDeepSleep()
