SuperStrict
Import ESP32.LP
Include "shared.bmx"

Global signedDivisor:Long = 7
Global unsignedDivisor:ULong = 7
Global floatDivisor:Float = 2
Global doubleDivisor:Double = 2
Global wideInput:Long = Long(1) Shl 40
Global smallWide:Long = Long(1) Shl 20
Global doubleInput:Double = Double(Long(1) Shl 40)

Function DivideSigned:Long(value:Long, divisor:Long)
    Return value / divisor
End Function

Function DivideUnsigned:ULong(value:ULong, divisor:ULong)
    Return value / divisor
End Function

Local signedValue:Long = -(Long(1) Shl 40)
Local unsignedValue:ULong = ULong(1) Shl 50
signedQuotient = DivideSigned(signedValue, signedDivisor)
unsignedQuotient = DivideUnsigned(unsignedValue, unsignedDivisor)
floatResult = Float(6.5) / floatDivisor
doubleResult = Double(5.5) / doubleDivisor
float64Result = Float64(3.5) * Float64(2)
remainderResult = Float(7.5) Mod Float(2)
remainderAssigned = Double(7.5)
remainderAssigned :Mod Double(2)
Local StaticArray samples:SReading[2]
samples[0].ticks = Long(doubleInput)
samples[0].volts = doubleResult
samples[0].fraction = Float(Long(1) Shl 19) / Float(Long(1) Shl 20)
reading = samples[0]
conversionPassed = Long(doubleInput) = wideInput And ULong(doubleInput) = ULong(wideInput)
conversionPassed :& Double(wideInput) = doubleInput
conversionPassed :& Float(smallWide) = Float(1048576)
conversionPassed :& Float(doubleResult) = Float(2.75) And Int(floatResult) = 3
Local ok:Int = signedQuotient * signedDivisor + (signedValue Mod signedDivisor) = signedValue
ok :& unsignedQuotient * unsignedDivisor + (unsignedValue Mod unsignedDivisor) = unsignedValue
ok :& floatResult = Float(3.25) And doubleResult = Double(2.75)
ok :& float64Result = Float64(7)
ok :& remainderResult = Float(1.5) And remainderAssigned = Double(1.5)
ok :& reading.ticks = Long(1) Shl 40 And reading.fraction = Float(0.5)
numericPassed = ok
complete = 1
LPStop()
