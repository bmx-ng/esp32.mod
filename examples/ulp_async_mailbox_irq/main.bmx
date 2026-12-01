SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Import ESP32.LP.Sync
Include "shared.bmx"

Global reply:UInt
Global received:Int
Function OnReply(value:UInt)
    reply = value
    received = True
End Function

Print "Async mailbox test starting"
If Not LPPrepareUART(5, 4, 9600) Then RuntimeError "LP UART setup failed"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP started"
For Local i:Int = 0 Until 2000
    If ready Then Exit
    Delay 1
Next
If Not ready Then RuntimeError "LP mailbox initialization timeout"
Print "LP mailbox ready"
If Not LPAsyncMailboxInit() Then RuntimeError "HP mailbox initialization failed"
Print "HP mailbox initialized"
If Not LPAsyncMailboxSend(7) Then RuntimeError "HP async send failed"
Print "HP command sent"
For Local i:Int = 0 Until 2000
    If commandReceived Then Exit
    Delay 1
Next
If Not commandReceived Then RuntimeError "LP async receive timeout"
If Not LPAsyncMailboxStart(1) Then RuntimeError "HP async receive failed"
Print "HP async receive armed"
hpReceiveReady = 1

For Local i:Int = 0 Until 2000
    LPAsyncMailboxDispatch(OnReply)
    If received Then Exit
    Delay 1
Next
Print "LP async mailbox reply=" + reply + ", received=" + received
Print "LP UART interrupts=" + uartInterrupts + ", events=" + uartEvents
Print "HP async queue drops=" + LPAsyncMailboxDropped()
While True
    Delay 1000
Wend
