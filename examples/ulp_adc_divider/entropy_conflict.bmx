SuperStrict

Import BRL.StandardIO
Import ESP32.LP
Import ESP32.Random

Include "shared.bmx"

' This separate HP-only test never starts the LP Core. It verifies that
' the API rejects ADC preparation after runtime ADC-backed entropy use.
Delay 1500
ESP32RandomEnableInternalEntropy()
Local ok:Int = ESP32RandomInternalEntropyEnabled()
ok :& Not LPPrepareADC(20)
ESP32RandomDisableInternalEntropy()
ok :& Not ESP32RandomInternalEntropyEnabled()
ok :& Not LPPrepareADC(20)
While True
    Print "LP ADC entropy conflict pass=" + ok
    Delay 1000
Wend
