SuperStrict
Import BRL.StandardIO
Import ESP32.LP
Import Embedded.Hardware.GPIO
Include "shared.bmx"

If Not LPPrepareGPIOOutput(5) Then RuntimeError "LP GPIO5 output setup failed"
If Not LPSetGPIOOpenDrain(5, False) Then RuntimeError "LP GPIO5 output mode setup failed"
If Not LPSetGPIOLevel(5, 1) Then RuntimeError "LP GPIO5 high failed"
If Not LPPrepareGPIOWake(4, GPIOIRQEdgeFall, True, False) Then RuntimeError "LP GPIO4 wake setup failed"
If LPStartOnGPIO() <> 0 Then RuntimeError "LP GPIO wake start failed"
Delay 100
If Not LPSetGPIOLevel(5, 0) Then RuntimeError "LP GPIO5 low failed"
For Local i:Int = 0 Until 3000
    If complete Then Exit
    Delay 1
Next
Local ok:Int = complete = 1 And passed = 1 And observedLevel = 0
While True
    Print "LP GPIO wake pass=" + ok + ", complete=" + complete + ", LP=" + passed + ", level=" + observedLevel
    Delay 1000
Wend
