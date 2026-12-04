# SimpleScope: a 2-channel oscilloscope on the STM32F429 Discovery

A simple 2-channel digital oscilloscope for the STM32F429I-DISC1 board, written as an embedded systems
course project.

## Features

- 2 analog channels sampled at the same instant: CH1 on PA5, CH2 on PA7
- 17 timebase settings, from 5 s/div down to 25 us/div
- 7 voltage scales per channel, from 5 V/div down to 50 mV/div
- Trigger modes Auto, Normal and Single, on a rising or falling edge, with an adjustable level
- All settings on the touch screen; the blue button is Run/Stop
- 500 Hz test signal on PB2 (jumper it to PA5 to test the scope)
- Dotted grid with status bars at the top and bottom

## Pins

| Pin | Function | Notes |
|-----|----------|-------|
| PA5 | CH1 input (ADC1 channel 5) | 0 to 3.3 V, do not exceed 3.3 V |
| PA7 | CH2 input (ADC2 channel 7) | 0 to 3.3 V, do not exceed 3.3 V |
| PB2 | 500 Hz test signal output | Connect to PA5 to test |
| PA0 | Blue user button | Run/Stop |

## Build and flash

1. In STM32CubeIDE: File -> Import -> General -> Existing Projects into Workspace, set the root directory
   to this folder, select SimpleScope and click Finish.
2. Build the project (Ctrl+B).
3. Connect the board through the ST-LINK USB port and run it (Run -> Run As -> STM32 C/C++
   Application). The scope comes up on the LCD.
4. To test, connect PB2 to PA5 with a jumper wire: CH1 shows a 500 Hz square wave.

## Touch controls

Top bar (each tap moves to the next value):
- left (y < 70): CH1 volts/div
- centre left (70 to 150): CH2 volts/div
- centre right (150 to 240): timebase
- right (> 240): which channels are shown

Bottom bar:
- left (< 50): trigger source, CH1 or CH2
- centre left (50 to 100): trigger edge
- centre (100 to 170): trigger mode (Auto, Normal, Single)
- centre right (170 to 260): trigger level
- right (> 260): Run/Stop

Grid: tap the upper half to raise the trigger level, the lower half to lower it.

## Files

```
Core/Inc/main.h                  pin definitions (CubeMX)
Core/Inc/oscilloscope.h          scope constants and API
Core/Src/main.c                  entry point, peripheral init (CubeMX)
Core/Src/oscilloscope.c          the oscilloscope: sampling, trigger, display, touch
Core/Src/stm32f4xx_it.c          interrupt handlers
Core/Src/stm32f4xx_hal_msp.c     HAL pin configuration (CubeMX)
Core/Startup/                    startup code (CubeMX)
Drivers/CMSIS, Drivers/STM32F4xx_HAL_Driver   ARM and ST libraries
Drivers/ub_lib                   board support for the LCD, touch screen and SDRAM
SimpleScope.ioc                  CubeMX configuration
STM32F429ZITX_FLASH.ld           linker script
report.tex                       project report
```

Almost all of the scope is in `Core/Src/oscilloscope.c` (about 500 lines).

## How it works

TIM2 sets the sample rate and triggers ADC1 and ADC2 together. DMA writes each pair of results into a
600-sample circular buffer, and the half-transfer and transfer-complete interrupts search the new half
for the trigger. Once it is found, 300 samples around it are copied to the display buffer and drawn as
connected line segments. The screen is redrawn every 50 ms.
