Struct SReading
    Field ticks:Long
    Field volts:Double
    Field fraction:Float
End Struct

Global complete:UInt {lp_shared}
Global numericPassed:Int {lp_shared}
Global conversionPassed:Int {lp_shared}
Global signedQuotient:Long {lp_shared}
Global unsignedQuotient:ULong {lp_shared}
Global floatResult:Float {lp_shared}
Global doubleResult:Double {lp_shared}
Global float64Result:Float64 {lp_shared}
Global remainderResult:Float {lp_shared}
Global remainderAssigned:Double {lp_shared}
Global reading:SReading {lp_shared}
