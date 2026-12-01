SuperStrict
Import ESP32.LP

' The LP image is loaded once. This global retains its value between wakes.
Global count:Int {lp_shared}

count :+ 1
If count >= 3 Then
    LPWakeMainCPU()
    LPStop()
End If

' Powers down the LP until the next configured timer interval.
LPSleep()
