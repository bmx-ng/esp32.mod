SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Include "shared.bmx"

If LPStart() <> 0 Then RuntimeError "LP start failed"
For Local i:Int = 0 Until 10000
    If complete Then Exit
    Delay 1
Next
Local passed:Int = complete = 1 And powerResult = 8 And squareRootResult = 3
passed :& negativeResult = -8 And floatResult = 2
While True
    Print "LP power pass=" + passed + ", complete=" + complete + ", value=" + powerResult
    Delay 1000
Wend
