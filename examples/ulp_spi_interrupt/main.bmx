SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Include "shared.bmx"

If Not LPPrepareSPI(4, 5, 2, 3, 100000) Then RuntimeError "LP SPI setup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
For Local i:Int = 0 Until 10000
    If spiDone Then Exit
    Delay 1
Next
While True
    Print "LP SPI interrupt pass=" + spiPassed + ", IRQ=" + spiInterrupts + ", bytes=" + spiBytes + ", done=" + spiDone
    Delay 1000
Wend
