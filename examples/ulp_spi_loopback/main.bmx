SuperStrict

Import BRL.StandardIO
Import ESP32.LP

Include "shared.bmx"

Delay 1500
If LPWokeMainCPU() Then
    While True
        Print "LP SPI pass=" + spiPassed + ", tests=" + testCount + ", bytes=" + totalTransferred
        Print "failed length=" + failedLength + ", baud=" + actualBaud
        Print "captured=" + Int(captured[0]) + "," + Int(captured[1]) + "," + Int(captured[2]) + "," + Int(captured[3]) + "," + Int(captured[4])
        Delay 1000
    Wend
End If

If LPPrepareSPI(4, 4, 2, 3, 100000) Then RuntimeError "Duplicate LP SPI pins accepted"
If LPPrepareSPI(4, 5, 2, 3, 0) Then RuntimeError "Invalid LP SPI clock accepted"
If Not LPPrepareSPI(4, 5, 2, 3, TestBaud, TestMode, TestBitOrder) Then RuntimeError "LP SPI setup failed"
If LPEnableWakeup() <> 0 Then RuntimeError "LP wakeup setup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP SPI started; entering deep sleep, mode=" + TestMode + ", order=" + TestBitOrder
LPDeepSleep()
