SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Include "device_shared.bmx"

If Not LPPrepareI2C(5, 4, 100000) Then RuntimeError "LP I2C setup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
For Local i:Int = 0 Until 2000
    If done Then Exit
    Delay 1
Next
Print "LP I2C device write=" + writeResult + ", events=" + writeEvents
Print "LP I2C device read=" + readResult + ", count=" + readCount + ", value=" + readValue + ", events=" + readEvents
Print "LP I2C interrupts=" + interruptCount + ", done=" + done
While True
    Delay 1000
Wend
