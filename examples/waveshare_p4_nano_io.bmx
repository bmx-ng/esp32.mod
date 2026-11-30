SuperStrict

Framework BRL.StandardIO
Import ESP32.Hardware.GPIO
Import ESP32.Hardware.I2C
Import "rmt_loopback_common.bmx"

' Connect GPIO20 to GPIO21. Both are available on the Nano header.
Delay(1500)
If Not I2CConfigurePins(I2CController0, 7, 8, True) Then RuntimeError "I2C pin configuration failed"
If I2CInit(I2CController0, I2CSpeedStandard) <> I2CSpeedStandard Then RuntimeError "I2C initialization failed"
Local reg:Byte = $fd
Local id1:Byte, id2:Byte
Local result1:Int = I2CWriteReadTimeout(I2CController0, $18, Varptr reg, 1, Varptr id1, 1, 100000)
reg = $fe
Local result2:Int = I2CWriteReadTimeout(I2CController0, $18, Varptr reg, 1, Varptr id2, 1, 100000)
Print "ES8311 read results: " + result1 + ", " + result2 + "; ID bytes: " + Int(id1) + " " + Int(id2)
Local codecPassed:Int = result1 = 1 And result2 = 1 And id1 = $83 And id2 = $11
If codecPassed Then
	Print "ES8311 I2C identification passed"
Else
	Print "ES8311 I2C identification failed"
End If
If Not I2CDeinit(I2CController0) Then RuntimeError "I2C deinitialization failed"

If Not codecPassed Then RuntimeError "ES8311 identification failed"
If Not GPIOInit(20) Or Not GPIOInit(21) Then RuntimeError "GPIO initialization failed"
If Not GPIOSetInput(21) Or Not GPIOSetOutput(20) Then RuntimeError "GPIO direction failed"
If Not GPIOPut(20, False) Then RuntimeError "GPIO low failed"
Delay(1)
If GPIOGet(21) Then RuntimeError "GPIO loopback low failed"
If Not GPIOPut(20, True) Then RuntimeError "GPIO high failed"
Delay(1)
If Not GPIOGet(21) Then RuntimeError "GPIO loopback high failed"
If Not GPIOPut(20, False) Or Not GPIOSetInput(20) Then RuntimeError "GPIO release failed"
Print "GPIO loopback passed"
RunRMTLoopback(20, 21)
