SuperStrict
Import Embedded.Hardware.SPI
Import Embedded.Hardware.GPIO
Import ESP32.LP
Include "shared.bmx"

Local controller:Int = SPIDefaultController()
Local StaticArray tx:Byte[125]
Local StaticArray rx:Byte[125]
Local ok:Int = controller = 0
For Local i:Int = 1 To 123
    tx[i] = Byte((i * 37 + 11) & $FF)
Next
tx[0] = $C3
rx[0] = $A6
tx[124] = $C4
rx[124] = $A7
ok :& GPIOPut(SPIDefaultChipSelectPin(), 0)
Local started:Int = SPIWriteReadStart(controller, Varptr tx[1], Varptr rx[1], 123)
ok :& started = 1
If started = 1 Then
    ok :& SPIWriteStart(controller, Varptr tx[1], 1) = 0
    ok :& SPIWriteBlocking(controller, Varptr tx[1], 1) = SPIErrorGeneric
    spiBytes = SPITransferWait(controller)
    ok :& spiBytes = 123
End If
For Local i:Int = 1 To 123
    ok :& rx[i] = tx[i]
Next
ok :& tx[0] = $C3 And tx[124] = $C4 And rx[0] = $A6 And rx[124] = $A7
ok :& SPITransferInterruptCount() = 3

started = SPIReadStart(controller, $A5, Varptr rx[1], 5)
ok :& started = 1
If started = 1 Then
    Local result:Int
    For Local i:Int = 0 Until 1000
        result = SPITransferPoll(controller)
        If result <> 0 Then Exit
        Delay(1)
    Next
    ok :& result = 5
End If
For Local i:Int = 1 To 5
    ok :& rx[i] = $A5
Next

started = SPIWriteStart(controller, Varptr tx[1], 3)
ok :& started = 1
If started = 1 Then ok :& SPITransferWait(controller) = 3
ok :& SPIWriteReadStart(controller, Null, Null, 1) = SPIErrorInvalidArgument
ok :& SPIReadStart(controller, 256, Varptr rx[1], 1) = SPIErrorInvalidArgument
ok :& SPITransferInterruptCount() = 5
ok :& SPITransferPoll(controller) = SPIErrorInvalidArgument
' The original polling path still works after the interrupt path finishes.
ok :& SPIWriteReadBlocking(controller, Varptr tx[1], Varptr rx[1], 5) = 5
For Local i:Int = 1 To 5
    ok :& rx[i] = tx[i]
Next
ok :& SPITransferInterruptCount() = 5
ok :& GPIOPut(SPIDefaultChipSelectPin(), 1)
spiInterrupts = SPITransferInterruptCount()
spiPassed = ok
spiDone = 1
LPStop()
