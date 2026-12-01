' Shared declarations are compiled into both processors.

Struct SReading
    Field flags:Byte
    Field value:Int
    Field channel:Short
End Struct

Struct SReport
    Field sequence:UInt
    Field reading:SReading
    Field StaticArray samples:Int[3]
    Field StaticArray codes:Byte[5]
End Struct

Global report:SReport {lp_shared}
Global StaticArray readings:SReading[3] {lp_shared}
Global StaticArray samples:Short[4] {lp_shared}
Global StaticArray bytes:Byte[5] {lp_shared}
