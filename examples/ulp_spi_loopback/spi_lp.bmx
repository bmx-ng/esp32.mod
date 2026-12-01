SuperStrict

Import Embedded.Hardware.SPI
Import Embedded.Hardware.GPIO
Import ESP32.LP

Include "shared.bmx"

Function CheckTransfer:Int(controller:Int, length:Int)
    Local StaticArray tx:Byte[125]
    Local StaticArray rx:Byte[125]
    tx[0] = $C3
    tx[length + 1] = $C4
    rx[0] = $A6
    rx[length + 1] = $A7
    For Local i:Int = 1 To length
        tx[i] = Byte((i * 37 + length * 11) & $FF)
    Next
    ' Deliberately misaligned buffers and odd lengths.
    If SPIWriteReadBlocking(controller, Varptr tx[1], Varptr rx[1], length) <> length Then Return False
    For Local i:Int = 1 To length
        If rx[i] <> tx[i] Then Return False
    Next
    If rx[0] <> $A6 Or rx[length + 1] <> $A7 Or tx[0] <> $C3 Or tx[length + 1] <> $C4 Then Return False
    totalTransferred :+ length
    testCount :+ 1
    Return True
End Function

Delay 1000
Local controller:Int = SPIDefaultController()
Local cs:UInt = SPIDefaultChipSelectPin()
actualBaud = SPIGetBaudrate(controller)
Local ok:Int = SPIControllerCount() = 1 And controller = 0
ok :& SPIDefaultRXPin() = 4 And SPIDefaultTXPin() = 5
ok :& SPIDefaultClockPin() = 2 And cs = 3
ok :& actualBaud >= TestBaud * 8 / 10 And actualBaud <= TestBaud * 12 / 10
ok :& SPIGetBaudrate(-1) = 0
ok :& GPIOPut(cs, 0)
Local StaticArray lengths:Int[7]
lengths[0] = 1
lengths[1] = 3
lengths[2] = 5
lengths[3] = 59
lengths[4] = 60
lengths[5] = 61
lengths[6] = 123
For Local i:Int = 0 Until 7
    If Not CheckTransfer(controller, lengths[i]) Then
        ok = False
        failedLength = lengths[i]
        Exit
    End If
Next

Local StaticArray tx:Byte[5]
Local StaticArray rx:Byte[5]
tx[0] = $55
tx[1] = $AA
tx[2] = $00
tx[3] = $FF
tx[4] = $42
ok :& SPIWriteReadBlocking(controller, Varptr tx[0], Varptr rx[0], 5) = 5
For Local i:Int = 0 Until 5
    captured[i] = rx[i]
    ok :& rx[i] = tx[i]
Next
ok :& SPIReadBlocking(controller, $A5, Varptr rx[0], 5) = 5
For Local i:Int = 0 Until 5
    ok :& rx[i] = $A5
Next
ok :& SPIWriteBlocking(controller, Varptr tx[0], 5) = 5
ok :& SPIWriteReadBlocking(controller, Varptr tx[0], Varptr tx[0], 5) = 5
For Local i:Int = 0 Until 5
    ok :& tx[i] = captured[i]
Next
ok :& SPIWriteReadBlocking(-1, Varptr tx[0], Varptr rx[0], 1) = SPIErrorInvalidArgument
ok :& SPIWriteBlocking(controller, Varptr tx[0], -1) = SPIErrorInvalidArgument
ok :& SPIReadBlocking(controller, 256, Varptr rx[0], 1) = SPIErrorInvalidArgument
ok :& SPIWriteReadBlocking(controller, Null, Null, 0) = 0
ok :& SPIWriteBlocking(controller, Null, 1) = SPIErrorInvalidArgument
ok :& GPIOPut(cs, 1)
spiPassed = ok And testCount = 7
LPWakeMainCPU()
LPStop()
