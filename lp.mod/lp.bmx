' Copyright (c) 2026 Bruce A Henderson and contributors
' SPDX-License-Identifier: Zlib

SuperStrict

Rem
bbdoc: ESP32 low-power coprocessor services.
End Rem
Module ESP32.LP
?esp32ulp
Const LPIrqUART:Int = 1
Const LPIrqI2C:Int = 2
Const LPIrqADC:Int = 3
Const LPIrqTouch:Int = 4

Const LPUARTEventReceive:UInt = 1
Const LPUARTEventError:UInt = 2
Const LPI2CEventComplete:UInt = 1
Const LPI2CEventNack:UInt = 2
Const LPI2CEventTimeout:UInt = 4
Const LPI2CEventArbitrationLost:UInt = 8
Const LPI2CEventEndDetect:UInt = 16
Const LPADCEventDone:UInt = 1
Const LPADCEventError:UInt = 2
Const LPTouchEventScanDone:UInt = 1
Const LPTouchEventDone:UInt = 2
Const LPTouchEventActive:UInt = 4
Const LPTouchEventInactive:UInt = 8
Const LPTouchEventTimeout:UInt = 16
Const LPTouchEventProximityDone:UInt = 32
Extern "C"
    Rem
    bbdoc: Busy-wait for the requested number of milliseconds on the LP Core.
    End Rem
    Function Delay(milliseconds:Int) = "bmx_esp32_lp_delay_ms"
    Rem
    bbdoc: Request a wakeup of the main CPU.
    End Rem
    Function LPWakeMainCPU() = "ulp_lp_core_wakeup_main_processor"

    Rem
    bbdoc: Powers down the LP Core until its next enabled wake source.
    about: Does not return. The next wake starts the LP program again.
    End Rem
    Function LPSleep() = "bmx_esp32_lp_sleep"

    Rem
    bbdoc: Stops the LP Core and disables all LP wake sources.
    about: Does not return.
    End Rem
    Function LPStop() = "bmx_esp32_lp_stop"

    Rem
    bbdoc: Arms a one-shot LP timer alarm after the given milliseconds.
    returns: True on success.
    about: For interrupt-driven code, enable the timer interrupt and global interrupts.
    End Rem
    Function LPSetTimer:Int(milliseconds:Int) = "bmx_esp32_lp_set_timer"
    Function LPEnableTimerInterrupt(enabled:Int) = "bmx_esp32_lp_timer_interrupt"
    Function LPEnableInterrupts() = "ulp_lp_core_intr_enable"
    Function LPDisableInterrupts() = "ulp_lp_core_intr_disable"

    Rem
    bbdoc: Wait for the next enabled interrupt using the LP CPU wait instruction.
    about: Use an interrupt handler to record events. This is a returning wait, unlike LPSleep.
    End Rem
    Function LPWaitForInterrupt() = "ulp_lp_core_wait_for_intr"

    Rem
    bbdoc: Last acknowledged event bits for an LP peripheral interrupt.
    about: Read inside a matching {lp_interrupt} handler. The generated ISR captures and clears the peripheral status before calling the handler.
    End Rem
    Function LPInterruptEvents:UInt(source:Int) = "bmx_esp32_lp_irq_events"
    Function LPEnableUARTInterrupt:Int(enabled:Int) = "bmx_esp32_lp_irq_uart_enable"
    Function LPEnableI2CInterrupt:Int(enabled:Int) = "bmx_esp32_lp_irq_i2c_enable"
    Rem
    bbdoc: Starts one LP I²C write of at most 15 bytes without waiting for the peripheral.
    about: Pass Null with length zero to probe an address. Do not use the blocking I²C calls until this transfer is reset.
    End Rem
    Function LPI2CWriteStart:Int(address:UInt, data:Byte Ptr, length:Int) = "bmx_esp32_lp_irq_i2c_write_start"
    Function LPI2CReadStart:Int(address:UInt, length:Int) = "bmx_esp32_lp_irq_i2c_read_start"
    Rem
    bbdoc: Returns 0 while an interrupt-driven I²C transfer is pending, 1 on completion, or -1 on error.
    about: Inspect LPInterruptEvents(LPIrqI2C) for NACK, timeout, arbitration loss or completion.
    End Rem
    Function LPI2CInterruptPoll:Int() = "bmx_esp32_lp_irq_i2c_poll"
    Function LPI2CReadResult:Int(data:Byte Ptr, capacity:Int) = "bmx_esp32_lp_irq_i2c_read_result"
    Function LPI2CInterruptReset:Int() = "bmx_esp32_lp_irq_i2c_reset"
    Function LPEnableADCInterrupt:Int(enabled:Int) = "bmx_esp32_lp_irq_adc_enable"
    Rem
    bbdoc: Starts a prepared P4 ADC1 conversion and reports completion through the LP ADC interrupt.
    about: Declare one {lp_interrupt="adc"} handler. The call returns False for an unprepared pin or an active conversion.
    End Rem
    Function LPADCStartInterrupt:Int(pin:UInt) = "bmx_esp32_lp_irq_adc_start"
    Rem
    bbdoc: Polls an interrupt-driven ADC conversion.
    returns: 1 with a new raw value, 0 while pending, -1 on hardware error, or -2 for invalid arguments or unsupported chips.
    End Rem
    Function LPADCInterruptPoll:Int(value:UInt Var) = "bmx_esp32_lp_irq_adc_poll"
    Function LPADCInterruptCancel:Int() = "bmx_esp32_lp_irq_adc_cancel"
    Rem
    bbdoc: Enables selected P4 touch events after the HP core configures the touch sensor.
    End Rem
    Function LPEnableTouchInterrupt:Int(events:UInt) = "bmx_esp32_lp_irq_touch_enable"
    Function LPTouchReadSmooth:Int(pin:UInt, value:UInt Var) = "bmx_esp32_lp_touch_read_smooth"
    Function LPTouchReadBenchmark:Int(pin:UInt, value:UInt Var) = "bmx_esp32_lp_touch_read_benchmark"

    Rem
    bbdoc: Selects normal or open-drain output mode for an LP GPIO.
    about: Configure the pin as output before driving it. Returns False for a non-LP pin.
    End Rem
    Function LPSetGPIOOpenDrain:Int(pin:UInt, enabled:Int) = "bmx_esp32_lp_gpio_set_open_drain"
End Extern
?esp32 And Not esp32ulp
Const LPWakeSourceMainCPU:UInt = 1
Const LPWakeSourceUART:UInt = 2
Const LPWakeSourceGPIO:UInt = 4
Const LPWakeSourceETM:UInt = 8
Const LPWakeSourceTimer:UInt = 16
Const LPWakeSourceVAD:UInt = 32
Extern "C"
    Rem
    bbdoc: Loads the embedded LP image and starts the LP Core.
    returns: Zero on success, otherwise an ESP-IDF error code.
    about: Build the main program with -ulp-source to embed the LP image.
    End Rem
    Function LPStart:Int() = "bmx_esp32_lp_start"

    Rem
    bbdoc: Starts the LP Core periodically, with the first execution after the requested interval.
    returns: Zero on success, otherwise an ESP-IDF error code.
    about: The LP entry runs afresh each time. Returning or calling LPSleep schedules the next interval.
    End Rem
    Function LPStartPeriodic:Int(milliseconds:Int) = "bmx_esp32_lp_start_periodic"
    Rem
    bbdoc: Starts the LP Core with one or more configured wake sources.
    about: Combine LPWakeSource constants. Supply a positive timer interval in milliseconds exactly when LPWakeSourceTimer is selected. GPIO and UART sources require their preparation calls first. ETM and VAD require their peripherals to be configured separately; VAD is P4-only.
    End Rem
    Function LPStartWithWakeSources:Int(sources:UInt, timerMilliseconds:Int = 0) = "bmx_esp32_lp_start_wake_sources"
    Rem
    bbdoc: Starts the LP Core when a prepared LP GPIO wake event occurs.
    about: Call LPPrepareGPIOWake first. Returning from the LP entry or calling LPSleep permits another GPIO wake; LPStop disables wake sources.
    End Rem
    Function LPStartOnGPIO:Int() = "bmx_esp32_lp_start_on_gpio"
    Rem
    bbdoc: Starts the LP Core when the prepared LP UART receives enough bytes.
    about: Call LPPrepareUART and LPPrepareUARTWakeBytes first.
    End Rem
    Function LPStartOnUART:Int() = "bmx_esp32_lp_start_on_uart"
    Rem
    bbdoc: Enables LP Core wakeup of the main CPU.
    returns: Zero on success.
    End Rem
    Function LPEnableWakeup:Int() = "bmx_esp32_lp_enable_wakeup"
    Rem
    bbdoc: Returns True if the LP Core woke the main CPU.
    End Rem
    Function LPWokeMainCPU:Int() = "bmx_esp32_lp_woke_hp"
    Rem
    bbdoc: Enters deep sleep. The main program restarts when woken.
    End Rem
    Function LPDeepSleep() = "bmx_esp32_lp_deep_sleep"
    Rem
    bbdoc: Prepares an LP-capable GPIO as an input before starting the LP Core.
    returns: True on success.
    End Rem
    Function LPPrepareGPIOInput:Int(pin:UInt) = "bmx_esp32_lp_gpio_prepare_input"
    Rem
    bbdoc: Prepares an LP-capable GPIO as an output before starting the LP Core.
    returns: True on success.
    End Rem
    Function LPPrepareGPIOOutput:Int(pin:UInt) = "bmx_esp32_lp_gpio_prepare_output"

    Rem
    bbdoc: Selects normal or open-drain output mode for an LP GPIO from the main CPU.
    End Rem
    Function LPSetGPIOOpenDrain:Int(pin:UInt, enabled:Int) = "bmx_esp32_lp_gpio_set_open_drain"
    Function LPSetGPIOLevel:Int(pin:UInt, level:Int) = "bmx_esp32_lp_gpio_set_level"
    Rem
    bbdoc: Configures an LP input pin to start the LP Core on a level or edge.
    about: Use GPIOIRQLevelLow, GPIOIRQLevelHigh, GPIOIRQEdgeFall, GPIOIRQEdgeRise, or both edge flags. Only one internal pull may be selected.
    End Rem
    Function LPPrepareGPIOWake:Int(pin:UInt, eventMask:UInt, pullUp:Int = False, pullDown:Int = False) = "bmx_esp32_lp_gpio_prepare_wake"
    Function LPDisableGPIOWake:Int(pin:UInt) = "bmx_esp32_lp_gpio_disable_wake"
    Rem
    bbdoc: Configures the dedicated LP I2C pins and bus speed before starting the LP Core.
    returns: True on success.
    End Rem
    Function LPPrepareI2C:Int(sdaPin:UInt, sclPin:UInt, baudrate:UInt) = "bmx_esp32_lp_i2c_prepare"
    Rem
    bbdoc: Prepares the LP I²C master on the chip's fixed pins.
    about: C5 uses GPIO2 SDA and GPIO3 SCL; C6 uses GPIO6/GPIO7; P4 uses GPIO5/GPIO4. Call before LPStart.
    End Rem
    Function LPPrepareDefaultI2C:Int(baudrate:UInt = 100000) = "bmx_esp32_lp_i2c_prepare_default"
    Rem
    bbdoc: Configures the dedicated LP UART before starting the LP Core.
    about: Configures 8 data bits, no parity, one stop bit, no flow control.
    returns: True on success.
    End Rem
    Function LPPrepareUART:Int(txPin:UInt, rxPin:UInt, baudrate:UInt) = "bmx_esp32_lp_uart_prepare"
    Rem
    bbdoc: Configures LP UART receive FIFO threshold wakeup.
    about: Call LPPrepareUART first. Count must be 1 through the LP UART FIFO capacity.
    End Rem
    Function LPPrepareUARTWakeBytes:Int(count:UInt) = "bmx_esp32_lp_uart_prepare_wake_bytes"
    Rem
    bbdoc: Configures one P4 LP ADC1 pin at 12 dB attenuation before starting the LP Core.
    returns: True on success, False for unsupported chips or pins.
    End Rem
    Function LPPrepareADC:Int(pin:UInt) = "bmx_esp32_lp_adc_prepare"
    Rem
    bbdoc: Prepares one ESP32-P4 touch pin (GPIO2 through GPIO15) for LP scanning and interrupts.
    about: Call before LPStart. Threshold is the smooth reading above its benchmark, in raw touch units. Only one prepared pin is supported at a time; call LPStopTouch after stopping LP to release it.
    End Rem
    Function LPPrepareTouch:Int(pin:UInt, threshold:UInt = 100) = "bmx_esp32_lp_touch_prepare"
    Function LPStopTouch:Int() = "bmx_esp32_lp_touch_stop"
    Rem
    bbdoc: Configures the P4 LP SPI master before starting the LP Core.
    about: Eight-bit transfers, mode 0..3, MSB-first by default. CS is a GPIO initially driven high.
    returns: True on success.
    End Rem
    Function LPPrepareSPI:Int(rxPin:UInt, txPin:UInt, clockPin:UInt, chipSelectPin:UInt, baudrate:UInt, mode:UInt = 0, bitOrder:UInt = 1) = "bmx_esp32_lp_spi_prepare"
End Extern
?
