SuperStrict
Import ESP32.LP
Import ESP32.LP.Sync
Import Embedded.Hardware.UART
Include "shared.bmx"

Function OnUART() {lp_interrupt="uart"}
    uartEvents = LPInterruptEvents(LPIrqUART)
    uartInterrupts :+ 1
    LPEnableUARTInterrupt(False)
End Function

Global command:UInt
Function OnMessage(value:UInt) {lp_mailbox_callback}
    command = value
End Function

If Not LPAsyncMailboxInit() Then LPStop()
If Not LPAsyncMailboxStart(1) Then LPStop()
ready = 1
For Local i:Int = 0 Until 2000
    LPAsyncMailboxDispatch()
    If command Then Exit
    Delay 1
Next
If command <> 7 Then LPStop()
commandReceived = 1
LPEnableUARTInterrupt(True)
LPEnableInterrupts()
If Not UARTPutByte(0, $5a) Then LPStop()
For Local i:Int = 0 Until 200
    If uartInterrupts Then Exit
    Delay 1
Next
For Local i:Int = 0 Until 2000
    If hpReceiveReady Then Exit
    Delay 1
Next
If Not hpReceiveReady Then LPStop()
If Not LPAsyncMailboxSend(8) Then LPStop()
LPStop()
