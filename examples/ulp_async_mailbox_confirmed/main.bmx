SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Import ESP32.LP.Sync
Include "shared.bmx"

Delay 2000
Print "Mailbox test starting"
If LPStart() <> 0 Then RuntimeError "LP start failed"
Print "LP started"
For Local round:Int = 0 Until 2
    Local first:Int = round * 16 + 1
    For Local wait:Int = 0 Until 2000
        If ready = first Or lpError Then Exit
        Delay 1
    Next
    If lpError Or ready <> first Then RuntimeError "LP mailbox setup failed"
    Print "LP receive ready for round " + (round + 1)
    If Not LPAsyncMailboxInit() Then RuntimeError "HP mailbox init failed"
    Print "HP mailbox initialized"
    For Local item:Int = 1 To 16
        Local sequence:Int = round * 16 + item
        For Local wait:Int = 0 Until 2000
            If ready = sequence Or lpError Then Exit
            Delay 1
        Next
        If lpError Or ready <> sequence Then RuntimeError "LP receive not armed"
        If Not LPAsyncMailboxSendConfirmed(UInt(sequence), 1000) Then RuntimeError "Confirmed send timed out"
        For Local wait:Int = 0 Until 2000
            If accepted = sequence Or lpError Then Exit
            Delay 1
        Next
        If lpError Or accepted <> sequence Then RuntimeError "LP callback did not run"
    Next
    If LPAsyncMailboxDropped() Then RuntimeError "HP queue overflowed"
    If Not LPAsyncMailboxDeinit() Then RuntimeError "HP mailbox deinit failed"
    Print "HP mailbox round " + (round + 1) + " complete"
    hpRoundDone = round + 1
Next
For Local wait:Int = 0 Until 2000
    If lpDone Or lpError Then Exit
    Delay 1
Next
Delay 3000
Print "LP mailbox confirmed=" + accepted + ", LP rounds=" + lpRoundDone + ", HP rounds=" + hpRoundDone + ", LP error=" + lpError + ", done=" + lpDone
While True
    Delay 1000
Wend
