SuperStrict
Import ESP32.LP
Include "device_shared.bmx"

Function OnI2C() {lp_interrupt="i2c"}
    interruptCount :+ 1
End Function

Local StaticArray tx:Byte[2]
Local StaticArray rx:Byte[1]
tx[0] = $a5
tx[1] = $10
If Not LPI2CWriteStart($23, Varptr tx[0], 2) Then LPStop()
For Local i:Int = 0 Until 1000
    writeResult = LPI2CInterruptPoll()
    If writeResult Then Exit
    Delay 1
Next
writeEvents = LPInterruptEvents(LPIrqI2C)
LPI2CInterruptReset()

If writeResult = 1 And LPI2CReadStart($23, 1) Then
    For Local i:Int = 0 Until 1000
        readResult = LPI2CInterruptPoll()
        If readResult Then Exit
        Delay 1
    Next
    readEvents = LPInterruptEvents(LPIrqI2C)
    If readResult = 1 Then
        readCount = LPI2CReadResult(Varptr rx[0], 1)
        readValue = rx[0]
    End If
    LPI2CInterruptReset()
End If
done = 1
LPStop()
