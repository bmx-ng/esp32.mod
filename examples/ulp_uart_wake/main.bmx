SuperStrict
Import BRL.StandardIO
Import ESP32.LP

Global complete:UInt {lp_shared}

Local valid:Int = LPStartOnUART() <> 0
valid :& LPStartWithWakeSources(0) <> 0
valid :& LPStartWithWakeSources(LPWakeSourceTimer) <> 0
valid :& Not LPPrepareUARTWakeBytes(1)
valid :& LPPrepareUART(5, 4, 9600)
valid :& Not LPPrepareUARTWakeBytes(0)
valid :& LPPrepareUARTWakeBytes(1)
If valid Then valid :& LPStartWithWakeSources(LPWakeSourceUART) = 0
While True
    Print "LP UART wake configured=" + valid + ", received=" + complete
    Delay 1000
Wend
