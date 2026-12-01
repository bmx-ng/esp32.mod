SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Include "shared.bmx"

If Not LPPrepareADC(20) Then RuntimeError "LP ADC preparation failed"
If Not LPPrepareTouch(2, 20) Then RuntimeError "LP touch preparation failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
For Local i:Int = 0 Until 12000
    If done Then Exit
    Delay 1
Next
Print "LP ADC result=" + adcResult + ", events=" + adcEvents + ", raw=" + adcValue
Print "LP touch events=" + touchEvents + ", reads=" + touchReads
Print "LP touch smooth=" + touchSmooth + ", benchmark=" + touchBenchmark
Print "LP touch min=" + touchMin + ", max=" + touchMax
Print "LP touch active=" + touchActiveCount + ", inactive=" + touchInactiveCount
Delay 100
Print "LP touch stop=" + LPStopTouch()
While True
    Delay 1000
Wend
