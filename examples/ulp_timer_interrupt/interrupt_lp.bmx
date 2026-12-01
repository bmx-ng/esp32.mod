SuperStrict
Import ESP32.LP

Global ticks:Int {lp_shared}
Global failed:Int {lp_shared}

' The compiler generates the chip-appropriate ISR entry and acknowledges the alarm.
Function OnTimer() {lp_interrupt="timer"}
    If ticks < 3 Then ticks :+ 1
    If Not LPSetTimer(500) Then failed = True
End Function

Delay 1000
If LPSetTimer(500) Then
    LPEnableTimerInterrupt(True)
    LPEnableInterrupts()
    While ticks < 3 And Not failed
        LPWaitForInterrupt()
    Wend
    LPDisableInterrupts()
    LPEnableTimerInterrupt(False)
Else
    failed = True
End If
LPWakeMainCPU()
LPStop()
