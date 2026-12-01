SuperStrict
Import ESP32.LP

Include "shared.bmx"

Delay 1000

report.sequence = 123456
report.reading.flags = $A5
report.reading.value = -1234
report.reading.channel = 60000

For Local i:Int = 0 Until 3
    report.samples[i] = 1000 + i * 17
    readings[i].flags = Byte($80 + i)
    readings[i].value = -2000 - i * 33
    readings[i].channel = Short(50000 + i)
Next

For Local i:Int = 0 Until 4
    samples[i] = Short(10000 + i * 100)
Next

For Local i:Int = 0 Until 5
    report.codes[i] = Byte($F0 + i)
    bytes[i] = Byte($E0 + i)
Next

LPWakeMainCPU()
LPStop()
