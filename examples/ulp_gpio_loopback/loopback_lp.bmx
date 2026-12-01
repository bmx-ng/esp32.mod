SuperStrict
Import Embedded.Hardware.GPIO

Import ESP32.LP

Global passed:Int {lp_shared}

Function CheckDirection:Int(outputPin:UInt, inputPin:UInt)
    If Not GPIOSetInput(inputPin) Then Return False
    If Not GPIOSetOutput(outputPin) Then Return False
    GPIOPut(outputPin, 0)
    Delay 1
    Local low:Int = GPIOGet(inputPin)
    GPIOPut(outputPin, 1)
    Delay 1
    Local high:Int = GPIOGet(inputPin)
    GPIOPut(outputPin, 0)
    Delay 1
    Local finalLow:Int = GPIOGet(inputPin)
    GPIOSetInput(outputPin)
    Return low = 0 And high = 1 And finalLow = 0
End Function

Delay 1000
If GPIOIsValid(0) And GPIOIsValid(1) And GPIOInit(0) And GPIOInit(1)
    If CheckDirection(0, 1) Then passed :| 1
    If CheckDirection(1, 0) Then passed :| 2
End If
LPWakeMainCPU()
While True
    Delay 1000
Wend
