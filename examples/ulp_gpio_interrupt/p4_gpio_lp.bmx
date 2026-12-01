SuperStrict
Import ESP32.LP
Import Embedded.Hardware.GPIO

Global pulses:Int {lp_shared}
Global failed:Int {lp_shared}

Function OnGPIO() {lp_interrupt="gpio"}
    pulses :+ 1
End Function

Delay 1000
' Enable both input and output on the same free LP pin.
If GPIOInit(5) And GPIOSetInput(5) And GPIOSetOutput(5)
    GPIOPut(5, 0)
    Delay 1
    If GPIOSetIRQEnabled(5, GPIOIRQEdgeRise, True)
        LPEnableInterrupts()
        For Local index:Int = 0 Until 3
            GPIOPut(5, 1)
            Delay 10
            GPIOPut(5, 0)
            Delay 10
        Next
        LPDisableInterrupts()
        GPIOSetIRQEnabled(5, GPIOIRQEdgeRise, False)
    Else
        failed = True
    End If
    GPIOSetInput(5)
Else
    failed = True
End If
LPWakeMainCPU()
LPStop()
