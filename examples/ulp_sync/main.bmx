SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Import ESP32.LP.Sync
Include "shared.bmx"

Delay 1500
If LPStart() <> 0 Then RuntimeError "LP start failed"
Local message:UInt = 99
Local ok:Int = Not LPMailboxReceive(message) And message = 99
ok :& LPLock(100)
ok :& Not LPLock(0)
ok :& LPMailboxSend(42)
ok :& Not LPMailboxSend(43)
Local got:Int
For Local i:Int = 0 Until 5000
    If LPMailboxReceive(message) Then
        got = True
        Exit
    End If
    Delay 1
Next
ok :& got And message = 1
ok :& LPUnlock()
ok :& Not LPUnlock()
For Local i:Int = 0 Until 1000
    If LPLock(100) Then
        ok :& counter = mirror
        counter :+ 1
        mirror = counter
        ok :& LPUnlock()
    Else
        ok = False
        Exit
    End If
Next
got = False
For Local i:Int = 0 Until 5000
    If LPMailboxReceive(message) Then
        got = True
        Exit
    End If
    Delay 1
Next
ok :& got And message = 101 And counter = 2000 And mirror = 2000
While True
    Print "LP sync pass=" + ok + ", counter=" + counter + ", mirror=" + mirror + ", reply=" + message
    Delay 1000
Wend
