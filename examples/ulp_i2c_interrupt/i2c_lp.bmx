SuperStrict
Import ESP32.LP
Include "shared.bmx"

Function OnI2C() {lp_interrupt="i2c"}
    interruptCount :+ 1
End Function

If Not LPI2CWriteStart($6e, Null, 0) Then LPStop()
For Local i:Int = 0 Until 1000
    firstResult = LPI2CInterruptPoll()
    If firstResult <> 0 Then Exit
    Delay 1
Next
firstEvents = LPInterruptEvents(LPIrqI2C)
LPI2CInterruptReset()

If Not LPI2CWriteStart($6f, Null, 0) Then LPStop()
For Local i:Int = 0 Until 1000
    secondResult = LPI2CInterruptPoll()
    If secondResult <> 0 Then Exit
    Delay 1
Next
secondEvents = LPInterruptEvents(LPIrqI2C)
LPI2CInterruptReset()
done = 1
LPStop()
