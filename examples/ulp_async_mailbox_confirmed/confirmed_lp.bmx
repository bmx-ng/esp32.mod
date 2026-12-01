SuperStrict
Import ESP32.LP
Import ESP32.LP.Sync
Include "shared.bmx"

Global message:UInt
Function OnMessage(value:UInt) {lp_mailbox_callback}
    message = value
End Function

For Local round:Int = 0 Until 2
    If Not LPAsyncMailboxInit() Then
        lpError = 1
        LPStop()
    End If
    If Not LPAsyncMailboxStart(16) Then
        lpError = 2
        LPStop()
    End If
    For Local item:Int = 1 To 16
        Local sequence:Int = round * 16 + item
        message = 0
        ready = sequence
        For Local wait:Int = 0 Until 2000
            LPAsyncMailboxDispatch()
            If message Then Exit
            Delay 1
        Next
        If message <> sequence Then
            lpError = 3
            LPStop()
        End If
        accepted = sequence
    Next
    If Not LPAsyncMailboxDeinit() Then
        lpError = 4
        LPStop()
    End If
    lpRoundDone = round + 1
    For Local wait:Int = 0 Until 2000
        If hpRoundDone = round + 1 Then Exit
        Delay 1
    Next
    If hpRoundDone <> round + 1 Then
        lpError = 5
        LPStop()
    End If
Next
lpDone = 1
LPStop()
