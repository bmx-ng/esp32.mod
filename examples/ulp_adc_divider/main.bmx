SuperStrict

Import BRL.StandardIO
Import ESP32.Hardware.ADC
Import ESP32.LP
Import ESP32.Random

Include "shared.bmx"

Const SensePin:UInt = 20
Delay 1500
If LPWokeMainCPU() Then
    ' LP has stopped. The normal HP ADC driver now owns the pin.
    Local hpRaw:UInt
    Local hpMillivolts:Int
    Local hpOK:Int = ADCInitPin(SensePin)
    hpOK :& ADCReadRaw(SensePin, hpRaw)
    hpOK :& ADCReadMilliVolts(SensePin, hpMillivolts)
    Local difference:Int = Int(hpRaw) - Int(rawAverage)
    If difference < 0 Then difference = -difference
    Local ok:Int = adcPassed And hpOK And hpMillivolts >= 1300 And hpMillivolts <= 2000 And difference < 250
    While True
        Print "LP ADC pass=" + ok + ", samples=" + sampleCount + ", raw=" + rawAverage
        Print "min=" + rawMinimum + ", max=" + rawMaximum + ", HP raw=" + hpRaw + ", HP mV=" + hpMillivolts
        Delay 1000
    Wend
End If

If LPPrepareADC(5) Then RuntimeError "Unexpected LP ADC pin acceptance"
' The ADC is also used by the optional internal RNG entropy source.
If Not LPPrepareADC(SensePin) Then RuntimeError "LP ADC setup failed"
ESP32RandomEnableInternalEntropy()
If ESP32RandomInternalEntropyEnabled() Then RuntimeError "Entropy unexpectedly accepted reserved LP ADC"
If LPEnableWakeup() <> 0 Then RuntimeError "LP wakeup setup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP ADC started; entering deep sleep"
LPDeepSleep()
