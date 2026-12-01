SuperStrict

Import Embedded.Hardware.ADC
Import ESP32.LP

Include "shared.bmx"

Delay 1000

Const SensePin:UInt = 20
Local ok:Int = ADCIsValidPin(SensePin)
ok :& ADCResolutionBitsForPin(SensePin) = 12
ok :& ADCMaximumValueForPin(SensePin) = 4095
Local value:UInt = 123
ok :& Not ADCIsValidPin(5)
ok :& Not ADCReadRaw(5, value)
ok :& value = 123
' GPIO21 is an ADC1 pin, but HP did not prepare it.
ok :& ADCIsValidPin(21)
ok :& Not ADCReadRaw(21, value)
ok :& value = 123

Local total:UInt
rawMinimum = 4095
rawMaximum = 0
sampleCount = 0
For Local i:Int = 0 Until 16
    If ADCReadRaw(SensePin, value) Then
        sampleCount :+ 1
        total :+ value
        If value < rawMinimum Then rawMinimum = value
        If value > rawMaximum Then rawMaximum = value
    Else
        ok = False
    End If
    Delay 10
Next
If sampleCount > 0 Then rawAverage = total / UInt(sampleCount)
adcPassed = ok And sampleCount = 16 And rawAverage > 0 And rawAverage < 4095
LPWakeMainCPU()
LPStop()
