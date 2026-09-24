//--------------------------------------------------------------
// File     : oscilloscope.h
// Brief    : STM32F429 Discovery - 2-Channel Digital Oscilloscope
//            Header with all constants, types, and public API
//--------------------------------------------------------------
#ifndef __OSCILLOSCOPE_H
#define __OSCILLOSCOPE_H

#include "main.h"
#include <stdint.h>

//--------------------------------------------------------------
// Grid / Display Constants (must match LCD layout in landscape)
//--------------------------------------------------------------
#define GRID_X_START      13       // Grid origin - pixel row (vertical pos)
#define GRID_Y_START      9        // Grid origin - pixel col (horizontal pos)
#define GRID_SPACING      25       // Pixels per division
#define GRID_COLS         12       // Number of horizontal divisions (time)
#define GRID_ROWS         8        // Number of vertical divisions (voltage)
#define GRID_WIDTH        (GRID_SPACING * GRID_COLS)    // 300 pixels
#define GRID_HEIGHT       (GRID_SPACING * GRID_ROWS)    // 200 pixels
#define GRID_X_CENTER     (GRID_HEIGHT / 2)             // 100
#define GRID_Y_CENTER     (GRID_WIDTH / 2)              // 150
#define GRID_X_MAX        (GRID_X_START + GRID_HEIGHT)  // 213
#define GRID_Y_MAX        (GRID_Y_START + GRID_WIDTH)   // 309

//--------------------------------------------------------------
// ADC Parameters
//--------------------------------------------------------------
#define VREF              3.3f     // ADC reference voltage (VDDA)
#define ADC_MAX_VAL       4095     // 12-bit ADC maximum
#define DISPLAY_SAMPLES   GRID_WIDTH  // 300 samples shown on screen
#define BUFFER_SAMPLES    600      // DMA buffer (2x display for trigger margin)
#define NUM_ADC_CHANNELS  2        // CH1 (ADC1) + CH2 (ADC2)

//--------------------------------------------------------------
// DMA Stream used by ADC1
//--------------------------------------------------------------
#define ADC1_DMA_STREAM   DMA2_Stream0

//--------------------------------------------------------------
// Colors (RGB565 format)
//--------------------------------------------------------------
#define COL_BG            0x0000   // Black   - background
#define COL_GRID          0xF7DE   // Grey    - grid dots
#define COL_CH1           0x07FF   // Cyan    - channel 1 waveform
#define COL_CH2           0xFFE0   // Yellow  - channel 2 waveform
#define COL_TRIGGER       0x07E0   // Green   - trigger level line
#define COL_TEXT_FG       0xFFFF   // White   - status bar text
#define COL_TEXT_BG       0x001F   // Blue    - status bar background
#define COL_ACTIVE        0xF800   // Red     - active/selected item
#define COL_RUN           0x07E0   // Green   - RUN indicator
#define COL_STOP          0xF800   // Red     - STOP indicator

//--------------------------------------------------------------
// GUI Timing
//--------------------------------------------------------------
#define GUI_REFRESH_MS    50       // Screen refresh interval (ms)

//--------------------------------------------------------------
// Number of settings entries
//--------------------------------------------------------------
#define NUM_TIMEBASES     17
#define NUM_VDIV          7

//--------------------------------------------------------------
// Trigger modes
//--------------------------------------------------------------
typedef enum {
    TRIG_AUTO = 0,       // Always display, no trigger needed
    TRIG_NORMAL,         // Display only on trigger event
    TRIG_SINGLE          // Display once on trigger, then stop
} TrigMode_t;

//--------------------------------------------------------------
// Trigger edge
//--------------------------------------------------------------
typedef enum {
    TRIG_RISING = 0,     // Trigger on rising edge
    TRIG_FALLING         // Trigger on falling edge
} TrigEdge_t;

//--------------------------------------------------------------
// ADC state machine
//--------------------------------------------------------------
typedef enum {
    ADC_ST_IDLE = 0,     // Not sampling
    ADC_ST_WARMUP,       // First DMA fill (ignore data)
    ADC_ST_SAMPLING,     // Actively sampling, waiting for trigger
    ADC_ST_READY         // Data ready for display
} ADCState_t;

//--------------------------------------------------------------
// Public Functions
//--------------------------------------------------------------
void scope_init(void);   // Initialize oscilloscope (call once)
void scope_run(void);    // Main loop (never returns)

//--------------------------------------------------------------
// Timer variable (decremented every 1ms in SysTick ISR)
//--------------------------------------------------------------
extern volatile uint32_t gui_timer_ms;

#endif // __OSCILLOSCOPE_H
