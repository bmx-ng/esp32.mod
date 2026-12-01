SuperStrict
Import Embedded.Hardware.UART
Import Embedded.Hardware.GPIO
Import ESP32.LP
Include "shared.bmx"

Delay 1000
Local controller:Int = UARTDefaultController()
Local StaticArray tx:Byte[5]
Local StaticArray rx:Byte[32]
tx[0] = $55
tx[1] = $AA
tx[2] = $00
tx[3] = $FF
tx[4] = $42

idleLevel = GPIOGet(4)
Local ok:Int = UARTControllerCount() = 1 And UARTIsEnabled(controller)
initialRead = UARTReadAvailable(controller, Varptr rx[0], 32)
ok :& idleLevel = 1 And initialRead = 0
ok :& UARTClearErrors(controller)
ok :& UARTIsWritable(controller)
written = UARTWriteBlocking(controller, Varptr tx[0], 5)
ok :& UARTTXWaitBlocking(controller)
ok :& UARTIsReadableWithin(controller, 100000)
received = UARTReadTimeout(controller, Varptr rx[0], 5, 100000)
For Local i:Int = 0 Until 5
    captured[i] = rx[i]
    ok :& rx[i] = tx[i]
Next
ok :& Not UARTIsReadable(controller)
emptyRead = UARTReadTimeout(controller, Varptr rx[0], 1, 30000)

' Read fewer bytes than requested, then verify the port recovers.
ok :& UARTPutByte(controller, $3C)
ok :& UARTTXWaitBlocking(controller)
partialRead = UARTReadTimeout(controller, Varptr rx[0], 2, 30000)
ok :& rx[0] = $3C
ok :& UARTPutByte(controller, $A7)
ok :& UARTTXWaitBlocking(controller)
recovered = UARTReadAvailable(controller, Varptr rx[0], 1)
ok :& rx[0] = $A7
' Check argument validation and the blocking read with a byte already ready.
ok :& UARTWriteBlocking(-1, Varptr tx[0], 1) = UARTErrorInvalidArgument
ok :& UARTReadAvailable(controller, Varptr rx[0], -1) = UARTErrorInvalidArgument
ok :& UARTWriteBlocking(controller, Null, 0) = 0
ok :& UARTPutByte(controller, $19)
ok :& UARTTXWaitBlocking(controller)
If UARTIsReadableWithin(controller, 30000) Then
    ok :& UARTReadBlocking(controller, Varptr rx[0], 1) = 1
    ok :& rx[0] = $19
Else
    ok = False
End If
errors = UARTGetErrors(controller)
passed = ok And written = 5 And received = 5 And emptyRead = 0 And partialRead = 1 And recovered = 1 And errors = 0
LPWakeMainCPU()
LPStop()
