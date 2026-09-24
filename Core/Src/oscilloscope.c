//--------------------------------------------------------------
// File     : oscilloscope.c
// Brief    : 2-Channel Digital Oscilloscope for STM32F429 Discovery
//
// Features : - Dual channel (PA5=CH1, PA7=CH2) simultaneous sampling
//            - 17 timebase settings (5s/div to 25us/div)
//            - 7 voltage scale settings (5V/div to 50mV/div)
//            - Auto / Normal / Single trigger modes
//            - Rising / Falling edge trigger
//            - Touch screen & blue button controls
//            - 500Hz test signal output on PB2
//--------------------------------------------------------------

//--------------------------------------------------------------
// Includes
//--------------------------------------------------------------
#include "oscilloscope.h"
#include "stm32_ub_lcd_ili9341.h"
#include "stm32_ub_graphic2d.h"
#include "stm32_ub_font.h"
#include "stm32_ub_touch_stmpe811.h"
#include "stm32_ub_button.h"
#include "stm32_ub_led.h"
#include <string.h>
#include <stdio.h>

//--------------------------------------------------------------
// Font dimensions (7x10 Arial bitmap font from ub_lib)
//--------------------------------------------------------------
#define FONT_H  10
#define FONT_W  7

//--------------------------------------------------------------
// External HAL handles (defined in CubeMX-generated main.c)
//--------------------------------------------------------------
extern TIM_HandleTypeDef  htim2;
extern ADC_HandleTypeDef  hadc1;
extern ADC_HandleTypeDef  hadc2;
extern DMA_HandleTypeDef  hdma_adc1;

//--------------------------------------------------------------
// Timebase lookup table
// TIM2 clock = 90 MHz (APB1*2 at 180MHz SYSCLK)
// Sample rate = 90MHz / (prescaler+1) / (period+1)
// Each entry gives samples-per-second for the given time/div
//--------------------------------------------------------------
typedef struct {
    uint32_t prescaler;
    uint32_t period;
    const char *label;
} TimebaseEntry_t;

static const TimebaseEntry_t TB[] = {
    { 499, 35999, "5s  " },   //  0:  5 s/div =>   5 Hz
    { 499, 14399, "2s  " },   //  1:  2 s/div =>  12.5 Hz
    { 499,  7199, "1s  " },   //  2:  1 s/div =>  25 Hz
    { 499,  3599, "500m" },   //  3:  500ms   =>  50 Hz
    { 499,  1439, "200m" },   //  4:  200ms   => 125 Hz
    { 499,   719, "100m" },   //  5:  100ms   => 250 Hz
    { 499,   359, "50ms" },   //  6:  50ms    => 500 Hz
    { 499,   143, "20ms" },   //  7:  20ms    => 1.25 kHz
    { 499,    71, "10ms" },   //  8:  10ms    => 2.5 kHz
    { 499,    35, "5ms " },   //  9:  5ms     =>  5 kHz
    {   0,  7199, "2ms " },   // 10:  2ms     => 12.5 kHz
    {   0,  3599, "1ms " },   // 11:  1ms     =>  25 kHz
    {   0,  1799, "500u" },   // 12:  500us   =>  50 kHz
    {   0,   719, "200u" },   // 13:  200us   => 125 kHz
    {   0,   359, "100u" },   // 14:  100us   => 250 kHz
    {   0,   179, "50us" },   // 15:  50us    => 500 kHz
    {   0,    89, "25us" },   // 16:  25us    =>   1 MHz
};

//--------------------------------------------------------------
// Voltage-per-division lookup table
//--------------------------------------------------------------
typedef struct {
    float volts;
    const char *label;
} VdivEntry_t;

static const VdivEntry_t VD[] = {
    { 5.0f,  "5V  " },   // 0
    { 2.0f,  "2V  " },   // 1
    { 1.0f,  "1V  " },   // 2
    { 0.5f,  "0.5V" },   // 3
    { 0.2f,  "0.2V" },   // 4
    { 0.1f,  "0.1V" },   // 5
    { 0.05f, "50mV" },   // 6
};

//--------------------------------------------------------------
// Trigger mode labels
//--------------------------------------------------------------
static const char *TRIG_MODE_LABEL[] = { "Auto  ", "Normal", "Single" };
static const char *TRIG_EDGE_LABEL[] = { "Hi", "Lo" };
static const char *TRIG_SRC_LABEL[]  = { "CH1", "CH2" };

//--------------------------------------------------------------
// Scope configuration (all user-adjustable parameters)
//--------------------------------------------------------------
typedef struct {
    // Channel settings
    uint8_t  ch1_vdiv;       // Index into VD[] (0-6)
    uint8_t  ch2_vdiv;       // Index into VD[] (0-6)
    uint8_t  ch1_on;         // 1=visible, 0=hidden
    uint8_t  ch2_on;         // 1=visible, 0=hidden
    int16_t  ch1_pos;        // Vertical pixel offset
    int16_t  ch2_pos;        // Vertical pixel offset
    // Timebase
    uint8_t  timebase;       // Index into TB[] (0-16)
    // Trigger
    TrigMode_t trig_mode;    // Auto / Normal / Single
    TrigEdge_t trig_edge;    // Rising / Falling
    uint8_t    trig_src;     // 0=CH1, 1=CH2
    uint16_t   trig_level;   // ADC value 0-4095
    // Runtime state
    uint8_t  running;        // 1=sampling, 0=stopped
    uint8_t  single_armed;   // For single trigger: 1=waiting, 0=done
} ScopeConfig_t;

//--------------------------------------------------------------
// ADC DMA buffers
//--------------------------------------------------------------
static volatile uint16_t adc_buffer[BUFFER_SAMPLES * NUM_ADC_CHANNELS];
static uint16_t display_buf[DISPLAY_SAMPLES * NUM_ADC_CHANNELS];

//--------------------------------------------------------------
// State variables
//--------------------------------------------------------------
static ScopeConfig_t cfg;
static volatile ADCState_t adc_state = ADC_ST_IDLE;
static volatile int32_t trigger_pos = -1;   // Trigger position in buffer (-1 = none)
volatile uint32_t gui_timer_ms = 0;         // Decremented in SysTick

//--------------------------------------------------------------
// Text formatting buffer
//--------------------------------------------------------------
static char txt[40];

//--------------------------------------------------------------
// Private function prototypes
//--------------------------------------------------------------
static void init_defaults(void);
static void start_adc(void);
static void stop_adc(void);
static void set_timebase(uint8_t idx);
static void prepare_display_data(void);
static int16_t adc_to_pixel(uint16_t adc_val, uint8_t vdiv_idx);

static void draw_all(void);
static void draw_grid(void);
static void draw_dotted_hline(uint16_t xp, uint16_t color, uint8_t style);
static void draw_dotted_vline(uint16_t yp, uint16_t color, uint8_t style);
static void draw_waveforms(void);
static void draw_trigger_line(void);
static void draw_top_bar(void);
static void draw_bottom_bar(void);

static void handle_button(void);
static void handle_touch(void);


// =============================================================
//  PUBLIC FUNCTIONS
// =============================================================

//--------------------------------------------------------------
// scope_init: Initialize all hardware and set defaults
//--------------------------------------------------------------
void scope_init(void)
{
    // ---- Initialize board peripherals via ub_lib ----
    UB_Touch_Init();
    UB_Led_Init();
    UB_Button_Init();

    // ---- Initialize LCD ----
    UB_LCD_Init();
    UB_LCD_LayerInit_Fullscreen();
    UB_LCD_SetMode(LANDSCAPE);

    // Clear all framebuffer layers
    UB_LCD_SetLayer_1();
    UB_LCD_FillLayer(COL_BG);
    UB_LCD_SetLayer_2();
    UB_LCD_SetTransparency(255);
    UB_LCD_FillLayer(COL_BG);
    UB_LCD_SetLayer_Menu();
    UB_LCD_FillLayer(COL_BG);
    UB_LCD_SetLayer_ADC();
    UB_LCD_FillLayer(COL_BG);
    UB_LCD_SetLayer_Back();

    // ---- Set default oscilloscope parameters ----
    init_defaults();

    // ---- Start ADC subsystem ----
    // Start ADC2 (slave) first
    HAL_ADC_Start(&hadc2);
    // Start ADC1 (master) with DMA in circular mode
    HAL_ADCEx_MultiModeStart_DMA(&hadc1,
        (uint32_t *)adc_buffer, BUFFER_SAMPLES);

    // Configure initial timebase
    set_timebase(cfg.timebase);

    // ---- Begin sampling ----
    start_adc();
}


//--------------------------------------------------------------
// scope_run: Main oscilloscope loop (never returns)
//--------------------------------------------------------------
void scope_run(void)
{
    // Draw initial screen
    draw_all();
    UB_Graphic2D_Copy1DMA();
    UB_LCD_Refresh();

    while (1) {
        // Wait for GUI refresh interval (50ms)
        if (gui_timer_ms != 0) continue;
        gui_timer_ms = GUI_REFRESH_MS;

        // ---- 1. Handle user input ----
        handle_button();
        handle_touch();

        // ---- 2. Process ADC data ----
        if (cfg.trig_mode == TRIG_AUTO && cfg.running) {
            // AUTO mode: grab latest data every GUI tick
            __HAL_TIM_DISABLE(&htim2);
            prepare_display_data();
            __HAL_TIM_ENABLE(&htim2);

            draw_all();
            UB_Led_Toggle(LED_RED);
        }
        else if (cfg.trig_mode == TRIG_NORMAL && cfg.running) {
            // NORMAL mode: only update display when trigger found
            if (adc_state == ADC_ST_READY) {
                // Timer already stopped by ISR
                prepare_display_data();
                draw_all();

                // Restart sampling
                adc_state = ADC_ST_WARMUP;
                __HAL_TIM_ENABLE(&htim2);
                UB_Led_Toggle(LED_RED);
            } else {
                // No trigger yet, just refresh status bars
                draw_all();
            }
        }
        else if (cfg.trig_mode == TRIG_SINGLE && cfg.running) {
            if (adc_state == ADC_ST_READY && cfg.single_armed) {
                // Timer already stopped by ISR
                prepare_display_data();
                cfg.single_armed = 0;  // Disarm trigger
                draw_all();
                UB_Led_Toggle(LED_RED);
            } else if (!cfg.single_armed) {
                // Single already triggered, just show static
                draw_all();
            } else {
                // Waiting for trigger
                draw_all();
            }
        }
        else {
            // STOPPED or unknown: show last captured data
            draw_all();
        }

        // ---- 3. Refresh LCD ----
        UB_Graphic2D_Copy1DMA();
        UB_LCD_Refresh();
    }
}


// =============================================================
//  ADC / DMA / TRIGGER FUNCTIONS
// =============================================================

//--------------------------------------------------------------
// init_defaults: Set default oscilloscope parameters
//--------------------------------------------------------------
static void init_defaults(void)
{
    cfg.ch1_vdiv    = 2;        // 1V/div
    cfg.ch2_vdiv    = 2;        // 1V/div
    cfg.ch1_on      = 1;        // CH1 visible
    cfg.ch2_on      = 1;        // CH2 visible
    cfg.ch1_pos     = 0;        // CH1 centered
    cfg.ch2_pos     = -80;      // CH2 offset down

    cfg.timebase    = 12;       // 500us/div

    cfg.trig_mode   = TRIG_AUTO;
    cfg.trig_edge   = TRIG_RISING;
    cfg.trig_src    = 0;        // Trigger on CH1
    cfg.trig_level  = 2048;     // ~1.65V (midpoint)

    cfg.running     = 1;
    cfg.single_armed = 1;

    trigger_pos   = -1;
    adc_state     = ADC_ST_IDLE;

    memset(display_buf, 0, sizeof(display_buf));
}


//--------------------------------------------------------------
// start_adc: Enable TIM2 to begin ADC conversions
//--------------------------------------------------------------
static void start_adc(void)
{
    adc_state = ADC_ST_WARMUP;
    __HAL_TIM_ENABLE(&htim2);
}


//--------------------------------------------------------------
// stop_adc: Disable TIM2 to stop ADC conversions
//--------------------------------------------------------------
static void stop_adc(void)
{
    __HAL_TIM_DISABLE(&htim2);
}


//--------------------------------------------------------------
// set_timebase: Reconfigure TIM2 prescaler and period
//--------------------------------------------------------------
static void set_timebase(uint8_t idx)
{
    if (idx >= NUM_TIMEBASES) idx = NUM_TIMEBASES - 1;

    stop_adc();

    htim2.Instance            = TIM2;
    htim2.Init.Prescaler      = TB[idx].prescaler;
    htim2.Init.Period         = TB[idx].period;
    htim2.Init.CounterMode    = TIM_COUNTERMODE_UP;
    htim2.Init.ClockDivision  = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;

    __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);
    HAL_TIM_Base_Init(&htim2);

    if (cfg.running) {
        start_adc();
    }
}


//--------------------------------------------------------------
// HAL DMA Half-Transfer Callback (called from DMA ISR)
// Fires when DMA has filled the first half of adc_buffer
//--------------------------------------------------------------
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc != &hadc1) return;
    if (adc_state != ADC_ST_SAMPLING) return;
    if (cfg.trig_mode == TRIG_AUTO) return;    // Auto doesn't search

    // --- Search for trigger in the first half (samples 0..299) ---
    uint8_t ch = cfg.trig_src;  // 0=CH1, 1=CH2
    uint16_t level = cfg.trig_level;
    uint32_t half = BUFFER_SAMPLES / 2;

    for (uint32_t i = 1; i < half; i++) {
        uint16_t prev = adc_buffer[((i - 1) * 2) + ch];
        uint16_t curr = adc_buffer[(i * 2) + ch];

        if (cfg.trig_edge == TRIG_RISING) {
            if (prev < level && curr >= level) {
                trigger_pos = (int32_t)i;
                __HAL_TIM_DISABLE(&htim2);
                adc_state = ADC_ST_READY;
                return;
            }
        } else {
            if (prev > level && curr <= level) {
                trigger_pos = (int32_t)i;
                __HAL_TIM_DISABLE(&htim2);
                adc_state = ADC_ST_READY;
                return;
            }
        }
    }
}


//--------------------------------------------------------------
// HAL DMA Transfer-Complete Callback (called from DMA ISR)
// Fires when DMA has filled the entire adc_buffer
//--------------------------------------------------------------
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc != &hadc1) return;

    // First frame after start: skip (warmup)
    if (adc_state == ADC_ST_WARMUP) {
        adc_state = ADC_ST_SAMPLING;
        return;
    }

    if (adc_state != ADC_ST_SAMPLING) return;

    if (cfg.trig_mode == TRIG_AUTO) {
        // Auto mode: always signal ready at TC
        trigger_pos = BUFFER_SAMPLES / 2;   // Center of buffer
        adc_state = ADC_ST_READY;
        // Don't stop timer: main loop will briefly pause it
        return;
    }

    // --- Normal/Single: search trigger in second half (300..599) ---
    uint8_t ch = cfg.trig_src;
    uint16_t level = cfg.trig_level;
    uint32_t half = BUFFER_SAMPLES / 2;

    for (uint32_t i = half + 1; i < BUFFER_SAMPLES; i++) {
        uint16_t prev = adc_buffer[((i - 1) * 2) + ch];
        uint16_t curr = adc_buffer[(i * 2) + ch];

        if (cfg.trig_edge == TRIG_RISING) {
            if (prev < level && curr >= level) {
                trigger_pos = (int32_t)i;
                __HAL_TIM_DISABLE(&htim2);
                adc_state = ADC_ST_READY;
                return;
            }
        } else {
            if (prev > level && curr <= level) {
                trigger_pos = (int32_t)i;
                __HAL_TIM_DISABLE(&htim2);
                adc_state = ADC_ST_READY;
                return;
            }
        }
    }

    // No trigger found in this frame: keep sampling
    UB_Led_Toggle(LED_GREEN);
}


//--------------------------------------------------------------
// prepare_display_data: Copy 300 samples centered on trigger
//                       from adc_buffer to display_buf
//--------------------------------------------------------------
static void prepare_display_data(void)
{
    int32_t start;

    if (trigger_pos >= 0) {
        // Center display around trigger point
        start = trigger_pos - (DISPLAY_SAMPLES / 2);
    } else {
        // No trigger: show center of buffer
        start = (BUFFER_SAMPLES - DISPLAY_SAMPLES) / 2;
    }

    // Clamp to valid range
    if (start < 0) start = 0;
    if (start + DISPLAY_SAMPLES > BUFFER_SAMPLES)
        start = BUFFER_SAMPLES - DISPLAY_SAMPLES;

    // Copy interleaved CH1+CH2 data
    memcpy(display_buf,
           (const void *)&adc_buffer[start * NUM_ADC_CHANNELS],
           DISPLAY_SAMPLES * NUM_ADC_CHANNELS * sizeof(uint16_t));
}


//--------------------------------------------------------------
// adc_to_pixel: Convert raw ADC value to pixel offset from grid center
//   Returns signed pixel offset; positive = upward on screen
//--------------------------------------------------------------
static int16_t adc_to_pixel(uint16_t adc_val, uint8_t vdiv_idx)
{
    // Pixel per ADC unit = GRID_SPACING * VREF / (ADC_MAX_VAL * volts_per_div)
    float factor = (float)GRID_SPACING * VREF
                 / ((float)ADC_MAX_VAL * VD[vdiv_idx].volts);
    return (int16_t)((float)adc_val * factor);
}


// =============================================================
//  DRAWING FUNCTIONS
// =============================================================

//--------------------------------------------------------------
// draw_all: Redraw the entire oscilloscope screen
//--------------------------------------------------------------
static void draw_all(void)
{
    UB_LCD_SetLayer_Menu();
    UB_LCD_FillLayer(COL_BG);

    draw_top_bar();
    draw_bottom_bar();
    draw_grid();
    draw_trigger_line();
    draw_waveforms();

    UB_LCD_SetLayer_Back();
}


//--------------------------------------------------------------
// draw_grid: Draw the dotted oscilloscope grid
//--------------------------------------------------------------
static void draw_grid(void)
{
    uint32_t r, c;

    // --- Individual grid dots ---
    for (r = 0; r <= GRID_HEIGHT; r += GRID_SPACING) {
        for (c = 0; c <= GRID_WIDTH; c += GRID_SPACING) {
            UB_Graphic2D_DrawPixelNormal(
                r + GRID_X_START, c + GRID_Y_START, COL_GRID);
        }
    }

    // --- Center horizontal axis (dashed) ---
    draw_dotted_hline(GRID_X_CENTER + GRID_X_START, COL_GRID, 0);

    // --- Center vertical axis (dashed) ---
    draw_dotted_vline(GRID_Y_CENTER + GRID_Y_START, COL_GRID, 0);

    // --- Border rectangle ---
    // Bottom edge
    UB_Graphic2D_DrawStraightDMA(GRID_X_START - 1, GRID_Y_START - 1,
        GRID_WIDTH + 2, LCD_DIR_HORIZONTAL, COL_GRID);
    // Top edge
    UB_Graphic2D_DrawStraightDMA(GRID_X_MAX + 1, GRID_Y_START - 1,
        GRID_WIDTH + 2, LCD_DIR_HORIZONTAL, COL_GRID);
    // Left edge
    UB_Graphic2D_DrawStraightDMA(GRID_X_START - 1, GRID_Y_START - 1,
        GRID_HEIGHT + 2, LCD_DIR_VERTICAL, COL_GRID);
    // Right edge
    UB_Graphic2D_DrawStraightDMA(GRID_X_START - 1, GRID_Y_MAX + 1,
        GRID_HEIGHT + 2, LCD_DIR_VERTICAL, COL_GRID);
}


//--------------------------------------------------------------
// draw_dotted_hline: Horizontal dotted line at pixel row xp
//   style: 0 = "X----X----X" (sparse), 1 = "X-X-X-X" (dense)
//--------------------------------------------------------------
static void draw_dotted_hline(uint16_t xp, uint16_t color, uint8_t style)
{
    uint32_t step = (style == 0) ? 5 : 2;
    for (uint32_t n = 0; n <= GRID_WIDTH; n += step) {
        UB_Graphic2D_DrawPixelNormal(xp, n + GRID_Y_START, color);
    }
}


//--------------------------------------------------------------
// draw_dotted_vline: Vertical dotted line at pixel column yp
//   style: 0 = sparse, 1 = dense
//--------------------------------------------------------------
static void draw_dotted_vline(uint16_t yp, uint16_t color, uint8_t style)
{
    uint32_t step = (style == 0) ? 5 : 2;
    for (uint32_t n = 0; n <= GRID_HEIGHT; n += step) {
        UB_Graphic2D_DrawPixelNormal(n + GRID_X_START, yp, color);
    }
}


//--------------------------------------------------------------
// draw_trigger_line: Draw horizontal dashed line at the trigger level
//--------------------------------------------------------------
static void draw_trigger_line(void)
{
    uint8_t vdiv = (cfg.trig_src == 0) ? cfg.ch1_vdiv : cfg.ch2_vdiv;
    int16_t  pos = (cfg.trig_src == 0) ? cfg.ch1_pos   : cfg.ch2_pos;

    int16_t pixel = adc_to_pixel(cfg.trig_level, vdiv);
    pixel += GRID_X_CENTER + GRID_X_START + pos;

    // Clamp to grid bounds
    if (pixel < GRID_X_START) pixel = GRID_X_START;
    if (pixel > GRID_X_MAX)  pixel = GRID_X_MAX;

    draw_dotted_hline((uint16_t)pixel, COL_TRIGGER, 1);
    UB_Font_DrawString(pixel - 3, 0, "T", &Arial_7x10,
                       COL_TRIGGER, COL_BG);
}


//--------------------------------------------------------------
// draw_waveforms: Draw CH1 and CH2 waveform traces
//--------------------------------------------------------------
static void draw_waveforms(void)
{
    int16_t ch1_prev, ch1_curr;
    int16_t ch2_prev, ch2_curr;

    // --- Starting point (sample 0) ---
    ch1_prev = adc_to_pixel(display_buf[0], cfg.ch1_vdiv);
    ch1_prev += GRID_X_CENTER + GRID_X_START + cfg.ch1_pos;
    if (ch1_prev < GRID_X_START) ch1_prev = GRID_X_START;
    if (ch1_prev > GRID_X_MAX)  ch1_prev = GRID_X_MAX;

    ch2_prev = adc_to_pixel(display_buf[1], cfg.ch2_vdiv);
    ch2_prev += GRID_X_CENTER + GRID_X_START + cfg.ch2_pos;
    if (ch2_prev < GRID_X_START) ch2_prev = GRID_X_START;
    if (ch2_prev > GRID_X_MAX)  ch2_prev = GRID_X_MAX;

    // --- Draw connected line segments for each sample ---
    for (uint32_t n = 1; n < DISPLAY_SAMPLES; n++) {
        // Channel 1
        if (cfg.ch1_on) {
            ch1_curr = adc_to_pixel(display_buf[n * 2], cfg.ch1_vdiv);
            ch1_curr += GRID_X_CENTER + GRID_X_START + cfg.ch1_pos;
            if (ch1_curr < GRID_X_START) ch1_curr = GRID_X_START;
            if (ch1_curr > GRID_X_MAX)  ch1_curr = GRID_X_MAX;

            UB_Graphic2D_DrawLineNormal(
                ch1_prev, GRID_Y_START + n,
                ch1_curr, GRID_Y_START + n + 1,
                COL_CH1);
            ch1_prev = ch1_curr;
        }

        // Channel 2
        if (cfg.ch2_on) {
            ch2_curr = adc_to_pixel(display_buf[n * 2 + 1], cfg.ch2_vdiv);
            ch2_curr += GRID_X_CENTER + GRID_X_START + cfg.ch2_pos;
            if (ch2_curr < GRID_X_START) ch2_curr = GRID_X_START;
            if (ch2_curr > GRID_X_MAX)  ch2_curr = GRID_X_MAX;

            UB_Graphic2D_DrawLineNormal(
                ch2_prev, GRID_Y_START + n,
                ch2_curr, GRID_Y_START + n + 1,
                COL_CH2);
            ch2_prev = ch2_curr;
        }
    }
}


//--------------------------------------------------------------
// draw_top_bar: Draw settings display at the top of the screen
//   Shows: CH1=XX  CH2=XX  T=XX  Mode
//--------------------------------------------------------------
static void draw_top_bar(void)
{
    uint16_t bar_x = LCD_MAXX - FONT_H - 2;  // 228
    uint16_t bar_y = 0;

    // Background bar
    UB_Graphic2D_DrawFullRectDMA(bar_x, bar_y,
        LCD_MAXY, FONT_H + 2, COL_TEXT_BG);

    uint16_t row = bar_x + 1;
    uint16_t col;

    // CH1 scale
    col = 1;
    sprintf(txt, "CH1=%s", VD[cfg.ch1_vdiv].label);
    UB_Font_DrawString(row, col, txt, &Arial_7x10,
                       cfg.ch1_on ? COL_CH1 : COL_GRID, COL_TEXT_BG);

    // CH2 scale
    col = 10 * FONT_W;
    sprintf(txt, "CH2=%s", VD[cfg.ch2_vdiv].label);
    UB_Font_DrawString(row, col, txt, &Arial_7x10,
                       cfg.ch2_on ? COL_CH2 : COL_GRID, COL_TEXT_BG);

    // Timebase
    col = 20 * FONT_W;
    sprintf(txt, "T=%s", TB[cfg.timebase].label);
    UB_Font_DrawString(row, col, txt, &Arial_7x10,
                       COL_TEXT_FG, COL_TEXT_BG);

    // Trigger mode
    col = 28 * FONT_W;
    UB_Font_DrawString(row, col, (char*)TRIG_MODE_LABEL[cfg.trig_mode],
                       &Arial_7x10, COL_TEXT_FG, COL_TEXT_BG);
}


//--------------------------------------------------------------
// draw_bottom_bar: Draw trigger info and run/stop at screen bottom
//   Shows: S=CH1 E=Hi  V=X.XXV   [RUN] or [STOP]
//--------------------------------------------------------------
static void draw_bottom_bar(void)
{
    uint16_t bar_x = 0;

    // Background bar
    UB_Graphic2D_DrawFullRectDMA(bar_x, 0,
        LCD_MAXY, FONT_H + 2, COL_TEXT_BG);

    uint16_t row = bar_x + 1;
    uint16_t col;

    // Trigger source
    col = 1;
    sprintf(txt, "S=%s", TRIG_SRC_LABEL[cfg.trig_src]);
    UB_Font_DrawString(row, col, txt, &Arial_7x10,
                       COL_TEXT_FG, COL_TEXT_BG);

    // Trigger edge
    col = 6 * FONT_W;
    sprintf(txt, "E=%s", TRIG_EDGE_LABEL[cfg.trig_edge]);
    UB_Font_DrawString(row, col, txt, &Arial_7x10,
                       COL_TEXT_FG, COL_TEXT_BG);

    // Trigger voltage (convert ADC value to voltage string)
    {
        float volts = (float)cfg.trig_level * VREF / (float)ADC_MAX_VAL;
        int whole = (int)volts;
        int frac  = (int)((volts - (float)whole) * 100.0f);
        if (frac < 0) frac = -frac;

        col = 11 * FONT_W;
        sprintf(txt, "V=%d.%02dV", whole, frac);
        UB_Font_DrawString(row, col, txt, &Arial_7x10,
                           COL_TRIGGER, COL_TEXT_BG);
    }

    // Run / Stop indicator
    col = 38 * FONT_W;
    if (cfg.running) {
        if (cfg.trig_mode == TRIG_SINGLE && !cfg.single_armed) {
            UB_Font_DrawString(row, col, "DONE", &Arial_7x10,
                               COL_CH2, COL_TEXT_BG);
        } else {
            UB_Font_DrawString(row, col, "RUN ", &Arial_7x10,
                               COL_RUN, COL_TEXT_BG);
        }
    } else {
        UB_Font_DrawString(row, col, "STOP", &Arial_7x10,
                           COL_STOP, COL_TEXT_BG);
    }
}


// =============================================================
//  USER INPUT HANDLING
// =============================================================

//--------------------------------------------------------------
// handle_button: Process blue user button press
//   Short press cycles: RUN -> STOP -> RUN
//   In single mode: rearms the trigger
//--------------------------------------------------------------
static void handle_button(void)
{
    if (!UB_Button_OnClick(BLUE_BTN)) return;

    if (cfg.trig_mode == TRIG_SINGLE) {
        // Re-arm single trigger
        if (!cfg.single_armed) {
            cfg.single_armed = 1;
            cfg.running = 1;
            adc_state = ADC_ST_WARMUP;
            start_adc();
        } else {
            // Stop while waiting
            cfg.running = 0;
            stop_adc();
        }
    } else {
        // Toggle Run/Stop
        if (cfg.running) {
            cfg.running = 0;
            stop_adc();
        } else {
            cfg.running = 1;
            adc_state = ADC_ST_WARMUP;
            start_adc();
        }
    }
}


//--------------------------------------------------------------
// handle_touch: Process touch screen input
//
// Touch zones (landscape coordinates):
//   Top bar    (x > 218):  cycle CH1, CH2, Timebase settings
//   Bottom bar (x < 12):   cycle Trigger settings, Run/Stop
//   Grid area:             adjust trigger level
//--------------------------------------------------------------
static void handle_touch(void)
{
    static uint8_t prev_touch = 0;
    uint16_t tx, ty;

    if (UB_Touch_Read() != SUCCESS) return;

    if (Touch_Data.status == TOUCH_PRESSED) {
        if (prev_touch) return;   // Already processed this press
        prev_touch = 1;

        tx = Touch_Data.xp;
        ty = Touch_Data.yp;

        // ---- TOP BAR touch zones ----
        if (tx > 218) {
            if (ty < 70) {
                // Cycle CH1 V/div
                cfg.ch1_vdiv++;
                if (cfg.ch1_vdiv >= NUM_VDIV) cfg.ch1_vdiv = 0;
            }
            else if (ty < 150) {
                // Cycle CH2 V/div
                cfg.ch2_vdiv++;
                if (cfg.ch2_vdiv >= NUM_VDIV) cfg.ch2_vdiv = 0;
            }
            else if (ty < 240) {
                // Cycle timebase
                cfg.timebase++;
                if (cfg.timebase >= NUM_TIMEBASES) cfg.timebase = 0;
                set_timebase(cfg.timebase);
            }
            else {
                // Toggle CH1/CH2 visibility
                // Alternate: first tap toggles CH1, second toggles CH2
                if (cfg.ch1_on && cfg.ch2_on) {
                    cfg.ch2_on = 0;   // Hide CH2
                } else if (cfg.ch1_on && !cfg.ch2_on) {
                    cfg.ch2_on = 1;
                    cfg.ch1_on = 0;   // Hide CH1
                } else if (!cfg.ch1_on && cfg.ch2_on) {
                    cfg.ch1_on = 1;   // Show both
                } else {
                    cfg.ch1_on = 1;   // Show both
                    cfg.ch2_on = 1;
                }
            }
        }
        // ---- BOTTOM BAR touch zones ----
        else if (tx < 12) {
            if (ty < 50) {
                // Cycle trigger source
                cfg.trig_src ^= 1;  // Toggle 0<->1
            }
            else if (ty < 100) {
                // Cycle trigger edge
                cfg.trig_edge = (cfg.trig_edge == TRIG_RISING)
                              ? TRIG_FALLING : TRIG_RISING;
            }
            else if (ty < 170) {
                // Cycle trigger mode
                cfg.trig_mode++;
                if (cfg.trig_mode > TRIG_SINGLE) cfg.trig_mode = TRIG_AUTO;
                // Re-arm if switching to single
                if (cfg.trig_mode == TRIG_SINGLE) {
                    cfg.single_armed = 1;
                    if (cfg.running) {
                        adc_state = ADC_ST_WARMUP;
                        start_adc();
                    }
                }
            }
            else if (ty < 260) {
                // Adjust trigger level UP (with wrap)
                cfg.trig_level += 200;
                if (cfg.trig_level > ADC_MAX_VAL)
                    cfg.trig_level = 0;
            }
            else {
                // Run / Stop toggle (same as button)
                if (cfg.running) {
                    cfg.running = 0;
                    stop_adc();
                } else {
                    cfg.running = 1;
                    if (cfg.trig_mode == TRIG_SINGLE)
                        cfg.single_armed = 1;
                    adc_state = ADC_ST_WARMUP;
                    start_adc();
                }
            }
        }
        // ---- GRID AREA touch zones ----
        else if (tx >= GRID_X_START && tx <= GRID_X_MAX
              && ty >= GRID_Y_START && ty <= GRID_Y_MAX) {
            // Touch upper half of grid: increase trigger level
            // Touch lower half of grid: decrease trigger level
            if (tx > (GRID_X_START + GRID_X_CENTER)) {
                if (cfg.trig_level + 100 <= ADC_MAX_VAL)
                    cfg.trig_level += 100;
            } else {
                if (cfg.trig_level >= 100)
                    cfg.trig_level -= 100;
            }
        }
    }
    else {
        // Touch released
        prev_touch = 0;
    }
}
