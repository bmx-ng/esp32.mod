SuperStrict
Import ESP32.LP
Include "shared.bmx"

Global base:Double = 2
Global exponent:Double = 3
Global rootExponent:Double = 0.5
Global floatBase:Float = 4

powerResult = base ^ exponent
squareRootResult = Double(9) ^ rootExponent
negativeResult = -base ^ exponent
floatResult = floatBase ^ Float(rootExponent)
complete = 1
LPStop()
