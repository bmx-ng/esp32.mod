SuperStrict
Import BRL.StandardIO

Import ESP32.LP

Global gpioPass:Int {lp_shared}
Global readResult:Int {lp_shared}
Global writeResult:Int {lp_shared}
Global combinedResult:Int {lp_shared}
Global missingResult:Int {lp_shared}
Global firstByte:Int {lp_shared}
Global combinedByte:Int {lp_shared}

Delay 1500
If LPWokeMainCPU() Then
    While True
        Print "LP I2C read=" + readResult + ", first=" + firstByte + ", write=" + writeResult + ", combined=" + combinedResult + ", combinedByte=" + combinedByte + ", missing=" + missingResult
        Print "LP GPIO loopback pass=" + gpioPass
        Delay 1000
    Wend
End If

If Not LPPrepareI2C(6, 7, 100000) Then RuntimeError "LP I2C setup failed"
If Not LPPrepareGPIOInput(0) Or Not LPPrepareGPIOInput(1) Then RuntimeError "LP GPIO setup failed"
If LPEnableWakeup() <> 0 Then RuntimeError "LP Core wakeup setup failed"
If LPStart() <> 0 Then RuntimeError "LP Core start failed"
Print "LP I2C transfer started; entering deep sleep"
LPDeepSleep()
