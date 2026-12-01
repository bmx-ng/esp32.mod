SuperStrict
Import ESP32.LP
Import Embedded.Hardware.ADC
Include "shared.bmx"

Function OnADC() {lp_interrupt="adc"}
    adcEvents = LPInterruptEvents(LPIrqADC)
End Function

Function OnTouch() {lp_interrupt="touch"}
    Local events:UInt = LPInterruptEvents(LPIrqTouch)
    touchEvents :| events
    If events & LPTouchEventActive Then touchActiveCount :+ 1
    If events & LPTouchEventInactive Then touchInactiveCount :+ 1
    Local smooth:UInt
    If LPTouchReadSmooth(2, smooth) Then
        touchSmooth = smooth
        If touchReads = 0 Or smooth < touchMin Then touchMin = smooth
        If touchReads = 0 Or smooth > touchMax Then touchMax = smooth
        touchReads :+ 1
    End If
End Function

If Not LPEnableTouchInterrupt(LPTouchEventScanDone | LPTouchEventActive | LPTouchEventInactive) Then LPStop()
LPEnableInterrupts()
If Not LPADCStartInterrupt(20) Then LPStop()
For Local i:Int = 0 Until 10000
    If adcResult = 0 Then adcResult = LPADCInterruptPoll(adcValue)
    Delay 1
Next
If touchEvents Then
    Local benchmark:UInt
    If LPTouchReadBenchmark(2, benchmark) Then
        touchBenchmark = benchmark
    End If
End If
LPADCInterruptCancel()
done = 1
LPStop()
