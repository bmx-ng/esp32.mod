SuperStrict
Import ESP32.LP
Import Embedded.Hardware.GPIO

Global pulses:Int {lp_shared}
Global failed:Int {lp_shared}

Function OnGPIO() {lp_interrupt="gpio"}
    pulses :+ 1
End Function

Delay 1000
If GPIOInit(0) And GPIOInit(1) And GPIOSetInput(1) And GPIOSetOutput(0)
    GPIOPut(0, 0)
    Delay 1
    If GPIOSetIRQEnabled(1, GPIOIRQEdgeRise, True)
        LPEnableInterrupts()
        For Local index:Int = 0 Until 3
            GPIOPut(0, 1)
            Delay 10
            GPIOPut(0, 0)
            Delay 10
        Next
        LPDisableInterrupts()
        GPIOSetIRQEnabled(1, GPIOIRQEdgeRise, False)
    Else
        failed = True
    End If
    GPIOSetInput(0)
Else
    failed = True
End If
LPWakeMainCPU()
LPStop()
