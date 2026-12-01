SuperStrict
Import ESP32.LP
Import Embedded.Hardware.GPIO
Include "shared.bmx"

Local ok:Int = GPIOInit(4) And GPIOSetInput(4)
observedLevel = GPIOGet(4)
ok :& observedLevel = 0
ok :& GPIOIsPullCapable(4) And GPIOIsPullUpCapable(4) And GPIOIsPullDownCapable(4)
ok :& GPIOPullUp(4) And GPIOIsPulledUp(4) And Not GPIOIsPulledDown(4)
ok :& GPIOPullDown(4) And GPIOIsPulledDown(4) And Not GPIOIsPulledUp(4)
ok :& GPIODisablePulls(4) And Not GPIOIsPulledUp(4) And Not GPIOIsPulledDown(4)
ok :& GPIOSetPulls(4, 1, 0) And GPIOIsPulledUp(4)
ok :& GPIOInit(5) And GPIOSetDirection(5, GPIOOutput)
ok :& GPIOGetDirection(5) And LPSetGPIOOpenDrain(5, True)
ok :& GPIOPut(5, 0) And Not GPIOGetOutput(5)
Delay 2
ok :& Not GPIOGet(4)
ok :& GPIOPut(5, 1) And GPIOGetOutput(5)
Delay 2
ok :& GPIOGet(4)
ok :& GPIOPut(5, 0)
ok :& LPSetGPIOOpenDrain(5, False) And GPIOSetInput(5)
passed = ok
complete = 1
LPStop()
