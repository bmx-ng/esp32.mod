Const TestBaud:UInt = 100000
Const TestMode:UInt = 0
Const TestBitOrder:UInt = 1

Global spiPassed:Int {lp_shared}
Global testCount:Int {lp_shared}
Global totalTransferred:Int {lp_shared}
Global failedLength:Int {lp_shared}
Global actualBaud:UInt {lp_shared}
Global StaticArray captured:Byte[5] {lp_shared}
