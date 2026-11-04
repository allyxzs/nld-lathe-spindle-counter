/**
 * @file config.h
 * @brief Pin definitions and hardware parameters for the NLD Spindle Counter
 * @repository https://github.com/allyxzs/nld-lathe-spindle-counter
 */

#ifndef NLD_CONFIG_H
#define NLD_CONFIG_H

// ============================================================================
// GPIO PIN DEFINITIONS (ESP32 WROOM-32 DevKit V1)
// ============================================================================
#define PIN_HALL_SENSOR     27    // A3144 Hall Sensor Output (Active LOW with Pull-up)
#define PIN_RED_PULSE_LED   25    // High-Power Red Strobe Indicator LED
#define PIN_RESET_BUTTON    26    // Tactile Pushbutton to Reset Turn Counter (Active LOW)
#define PIN_BATTERY_ADC     34    // 18650 Battery Voltage Divider Monitor (ADC1_CH6)
#define PIN_I2C_SDA         21    // HD44780 16x2 LCD I2C Data
#define PIN_I2C_SCL         22    // HD44780 16x2 LCD I2C Clock

// ============================================================================
// LCD DISPLAY CONFIGURATION
// ============================================================================
#define LCD_I2C_ADDR        0x27  // Standard PCF8574 I2C address (use 0x3F if alternate)
#define LCD_COLS            16
#define LCD_ROWS            2

// ============================================================================
// TIMING, DEBOUNCE & HIGH-SPEED PULSE CALIBRATION
// ============================================================================
// Minimum microseconds between magnetic pulses (5,000 us = up to 12,000 RPM max ceiling)
// Filters high-frequency electrical switching noise from lathe spindle motors
#define ISR_DEBOUNCE_US     5000UL

// Timeout in milliseconds to reset RPM to 0 when lathe chuck stops spinning
#define SPINDLE_TIMEOUT_MS  2500UL

// LCD refresh rate in milliseconds (10 Hz smooth human-readable update)
#define LCD_UPDATE_RATE_MS  100UL

// Adaptive Red Pulse Strobe Duration bounds (ms)
#define PULSE_MIN_MS        28UL  // Crisp strobe separation at high RPM (240-300+ RPM)
#define PULSE_MAX_MS        90UL  // Full bright flash at low RPM (10-60 RPM)

#endif // NLD_CONFIG_H
