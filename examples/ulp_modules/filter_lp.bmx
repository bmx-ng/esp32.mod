SuperStrict
Import Embedded.Math.Filters
Import ESP32.LP
Include "shared.bmx"

' Let the main CPU enter deep sleep before waking it.
Delay 1000
Local state:SFilterState
state.previous = 600
filteredReading = FilterNext(state, 1250)
LPWakeMainCPU()
LPStop()
