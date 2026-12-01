SuperStrict
Import ESP32.LP
Import ESP32.LP.Sync
Include "shared.bmx"

Delay 100
Local message:UInt
Local ok:Int = False
For Local i:Int = 0 Until 5000
    If LPMailboxReceive(message) Then
        ok = message = 42
        Exit
    End If
    Delay 1
Next
ok :& Not LPLock(5)
LPMailboxSend(UInt(ok))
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
For Local i:Int = 0 Until 5000
    If LPMailboxSend(100 + UInt(ok)) Then Exit
    Delay 1
Next
LPStop()
