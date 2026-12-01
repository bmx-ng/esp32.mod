SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Include "shared.bmx"

Delay 1500
Print "LP I2C preparing"
If Not LPPrepareDefaultI2C() Then RuntimeError "LP I2C setup failed"
Print "LP I2C prepared"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP I2C started"
For Local i:Int = 0 Until 2000
    If done Then Exit
    Delay 1
Next
Delay 2000
Print "LP I2C result1=" + firstResult + ", events1=" + firstEvents
Print "LP I2C result2=" + secondResult + ", events2=" + secondEvents
Print "LP I2C interrupts=" + interruptCount + ", done=" + done
While True
    Delay 1000
Wend
