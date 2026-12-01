SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Include "shared.bmx"

If LPStart() <> 0 Then RuntimeError "LP start failed"
For Local i:Int = 0 Until 10000
    If complete Then Exit
    Delay 1
Next
Local ok:Int = complete = 1 And numericPassed = 1
ok :& conversionPassed = 1
ok :& signedQuotient * Long(7) - Long(2) = -(Long(1) Shl 40)
ok :& unsignedQuotient * ULong(7) + ULong(4) = (ULong(1) Shl 50)
ok :& floatResult = Float(3.25)
ok :& doubleResult = Double(2.75)
ok :& float64Result = Float64(7)
ok :& remainderResult = Float(1.5) And remainderAssigned = Double(1.5)
ok :& reading.ticks = Long(1) Shl 40
ok :& reading.volts = Double(2.75)
ok :& reading.fraction = Float(0.5)
While True
    Print "LP numeric pass=" + ok + ", LP=" + numericPassed + ", conversions=" + conversionPassed + ", complete=" + complete + ", signed=" + signedQuotient + ", unsigned=" + unsignedQuotient
    Delay 1000
Wend
