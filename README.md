# SimpleScope — STM32F429 Discovery Oscilloscope

A simplified 2-channel digital oscilloscope for the **STM32F429I-DISC1** board.
Built as a clean, understandable embedded systems course project.

## Features

- **2 analog channels**: CH1 on PA5, CH2 on PA7 (simultaneous sampling)
- **17 timebase settings**: 5s/div down to 25µs/div
- **7 voltage scales**: 5V/div down to 50mV/div per channel
- **3 trigger modes**: Auto, Normal, Single
- **Rising / Falling edge** trigger with adjustable level
- **Touch screen controls** for all settings
- **Blue button** for Run/Stop
- **500 Hz test signal** on PB2 (connect to PA5 with a jumper to self-test)
- **Dotted grid display** with status bars

## Pin Connections

| Pin | Function | Notes |
|-----|----------|-------|
| PA5 | CH1 input (ADC1 CH5) | 0–3.3V range, do NOT exceed 3.3V |
| PA7 | CH2 input (ADC2 CH7) | 0–3.3V range, do NOT exceed 3.3V |
| PB2 | 500Hz test signal output | Connect to PA5 for testing |
| PA0 | Blue user button | Run/Stop toggle |

## How to Build & Flash

### 1. Import into STM32CubeIDE

1. Open **STM32CubeIDE**
2. Go to **File → Import → General → Existing Projects into Workspace**
3. Set **Root Directory** to `C:\Users\bblac\Desktop\SimpleScope`
4. Check the **SimpleScope** project → click **Finish**

### 2. Build

1. Right-click the project in Project Explorer → **Build Project** (or Ctrl+B)
2. Wait for the build to complete (should be 0 errors)

### 3. Flash & Run

1. Connect the STM32F429 Discovery board via USB (use the ST-LINK USB port)
2. Click **Run → Run As → STM32 C/C++ Application**
3. Or click the green **Run** button in the toolbar
4. The oscilloscope should appear on the LCD immediately

### 4. Test It

1. Connect a jumper wire from **PB2** to **PA5**
2. You should see a **500Hz square wave** on CH1
3. Use the touch screen or blue button to adjust settings

## Touch Screen Controls

### Top Bar (tap to cycle)
- **Left area (y < 70)**: Cycle CH1 voltage scale
- **Center-left (70-150)**: Cycle CH2 voltage scale
- **Center-right (150-240)**: Cycle timebase
- **Right area (> 240)**: Toggle channel visibility

### Bottom Bar (tap to cycle)
- **Left (< 50)**: Trigger source (CH1/CH2)
- **Center-left (50-100)**: Trigger edge (Hi/Lo)
- **Center (100-170)**: Trigger mode (Auto/Normal/Single)
- **Center-right (170-260)**: Adjust trigger level
- **Right (> 260)**: Run/Stop toggle

### Grid Area
- **Tap upper half**: Increase trigger level
- **Tap lower half**: Decrease trigger level

## Project Structure

```
SimpleScope/
├── Core/
│   ├── Inc/
│   │   ├── main.h                  ← Pin definitions (CubeMX)
│   │   ├── oscilloscope.h          ← Scope constants & API
│   │   ├── stm32f4xx_hal_conf.h    ← HAL config (CubeMX)
│   │   └── stm32f4xx_it.h          ← ISR declarations (CubeMX)
│   ├── Src/
│   │   ├── main.c                  ← Entry point, peripheral init (CubeMX)
│   │   ├── oscilloscope.c          ← ★ ALL oscilloscope logic ★
│   │   ├── stm32f4xx_it.c          ← Interrupt handlers
│   │   ├── stm32f4xx_hal_msp.c     ← HAL pin config (CubeMX)
│   │   └── system_stm32f4xx.c      ← System init (CubeMX)
│   └── Startup/
│       └── startup_stm32f429zitx.s ← Boot code (CubeMX)
├── Drivers/
│   ├── CMSIS/                      ← ARM core headers
│   ├── STM32F4xx_HAL_Driver/       ← ST HAL library
│   └── ub_lib/                     ← Board support (LCD, touch, SDRAM)
├── SimpleScope.ioc                 ← CubeMX configuration
└── STM32F429ZITX_FLASH.ld          ← Linker script
```

> **Key file**: `Core/Src/oscilloscope.c` contains ALL the oscilloscope logic
> in a single ~500-line file. This is the file you wrote.

## Architecture

```
TIM2 (sample clock) → triggers ADC1+ADC2 simultaneously
                     → DMA transfers dual results to adc_buffer[]
                     → HT/TC interrupts search for trigger
                     → display_buf[] filled with 300 samples
                     → drawn as connected line segments on LCD
                     → LCD refreshed every 50ms
```