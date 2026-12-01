SuperStrict
Import Embedded.Hardware.I2C
Import Embedded.Hardware.GPIO

Import ESP32.LP

Global readResult:Int {lp_shared}
Global writeResult:Int {lp_shared}
Global combinedResult:Int {lp_shared}
Global missingResult:Int {lp_shared}
Global firstByte:Int {lp_shared}
Global combinedByte:Int {lp_shared}
Global gpioPass:Int {lp_shared}
Global StaticArray tx:Byte[1]
Global StaticArray rx:Byte[1]

' Let the main CPU enter deep sleep before the quick one-byte transaction.
Delay 1000
readResult = I2CReadBlocking(0, $23, Byte Ptr(rx), 1)
If readResult = 1 Then firstByte = Int(rx[0])

tx[0] = $a5
writeResult = I2CWriteBlocking(0, $23, Byte Ptr(tx), 1)

tx[0] = $10
combinedResult = I2CWriteReadBlocking(0, $23, Byte Ptr(tx), 1, Byte Ptr(rx), 1)
If combinedResult = 1 Then combinedByte = Int(rx[0])

' Address 0x24 has no slave. The call must return instead of spinning forever.
missingResult = I2CReadBlocking(0, $24, Byte Ptr(rx), 1)
If GPIOIsValid(0) And GPIOIsValid(1) And GPIOInit(0) And GPIOInit(1) And GPIOSetInput(1) And GPIOSetOutput(0)
    GPIOPut(0, 0)
    Delay 1
    Local low:Int = GPIOGet(1)
    GPIOPut(0, 1)
    Delay 1
    Local high:Int = GPIOGet(1)
    GPIOPut(0, 0)
    Delay 1
    gpioPass = low = 0 And high = 1 And GPIOGet(1) = 0
    GPIOSetInput(0)
End If
LPWakeMainCPU()

While True
    Delay 1000
Wend
