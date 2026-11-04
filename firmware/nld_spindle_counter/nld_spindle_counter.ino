/**
 * ============================================================================
 * NLD - Neodymium Lathe Digital Counter
 * ============================================================================
 * Non-Contact Magnetic Spindle Revolution Counter & Live Tachometer (RPM)
 * Target MCU: ESP32 Dual-Core (ESP-WROOM-32)
 * Sensor:     A3144 Hall Effect Switch + N52 Neodymium Magnet (2.5mm air gap)
 * Display:    HD44780 16x2 LCD with PCF8574 I2C Backpack
 * Power:      3.7V 18650 Li-Ion Cell with 5V Boost Converter
 *
 * Repository: https://github.com/allyxzs/nld-lathe-spindle-counter
 * License:    MIT License
 * ============================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "config.h"

// Initialize 16x2 I2C LCD
LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);

// ============================================================================
// VOLATILE INTERRUPT VARIABLES (IRAM_ATTR SAFE)
// ============================================================================
volatile uint32_t g_totalTurns = 0;
volatile uint64_t g_lastPulseTimeUs = 0;
volatile uint64_t g_pulseDeltaUs = 0;
volatile bool     g_newPulseTriggered = false;

// State variables for main loop
uint32_t lastLcdUpdateMs = 0;
uint32_t redPulseOffTimeMs = 0;
bool     redLedState = false;
float    filteredRpm = 0.0f;

// Spinlock for thread-safe multi-core variable access on ESP32
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;

// ============================================================================
// HARDWARE INTERRUPT SERVICE ROUTINE (Executes in < 2 microseconds in IRAM)
// ============================================================================
void IRAM_ATTR onHallSensorPass() {
  uint64_t nowUs = esp_timer_get_time();
  uint64_t diffUs = nowUs - g_lastPulseTimeUs;

  // Hardware noise filter / debounce
  if (diffUs >= ISR_DEBOUNCE_US) {
    portENTER_CRITICAL_ISR(&timerMux);
    g_totalTurns++;
    g_pulseDeltaUs = diffUs;
    g_lastPulseTimeUs = nowUs;
    g_newPulseTriggered = true;
    portEXIT_CRITICAL_ISR(&timerMux);
  }
}

// ============================================================================
// HELPER: READ 18650 BATTERY VOLTAGE (Returns Voltage in V)
// ============================================================================
float readBatteryVoltage() {
  int rawAdc = analogRead(PIN_BATTERY_ADC);
  // Assuming 100k/100k voltage divider (2:1 ratio) with 3.3V reference
  float voltage = (rawAdc / 4095.0f) * 3.3f * 2.0f;
  return voltage;
}

// ============================================================================
// SETUP
// ============================================================================
void setup() {
  Serial.begin(115200);
  Serial.println("====================================================");
  Serial.println("NLD - Neodymium Lathe Digital Counter Initializing..");
  Serial.println("Repo: https://github.com/allyxzs/nld-lathe-spindle-counter");
  Serial.println("====================================================");

  // Configure GPIO pins
  pinMode(PIN_HALL_SENSOR, INPUT_PULLUP);
  pinMode(PIN_RED_PULSE_LED, OUTPUT);
  pinMode(PIN_RESET_BUTTON, INPUT_PULLUP);
  digitalWrite(PIN_RED_PULSE_LED, LOW);

  // Initialize I2C and 16x2 LCD
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  lcd.init();
  lcd.backlight();

  // Boot Splash Screen
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("NLD LATHE SYSTEM");
  lcd.setCursor(0, 1);
  lcd.print("ESP32 + HALL ISR");

  // Self-test Red Strobe Flash
  digitalWrite(PIN_RED_PULSE_LED, HIGH);
  delay(400);
  digitalWrite(PIN_RED_PULSE_LED, LOW);
  delay(800);
  lcd.clear();

  // Attach Hardware Interrupt on Falling Edge (A3144 pulls LOW when N52 passes)
  attachInterrupt(digitalPinToInterrupt(PIN_HALL_SENSOR), onHallSensorPass, FALLING);

  Serial.println("[OK] Hardware Interrupt attached on GPIO 27 (FALLING).");
}

// ============================================================================
// MAIN LOOP
// ============================================================================
void loop() {
  uint32_t nowMs = millis();
  uint64_t nowUs = esp_timer_get_time();

  // 1. Check Reset Counter Pushbutton
  if (digitalRead(PIN_RESET_BUTTON) == LOW) {
    delay(40); // Simple button debounce
    if (digitalRead(PIN_RESET_BUTTON) == LOW) {
      portENTER_CRITICAL(&timerMux);
      g_totalTurns = 0;
      g_pulseDeltaUs = 0;
      portEXIT_CRITICAL(&timerMux);
      filteredRpm = 0.0f;
      Serial.println("[EVENT] Turn Counter Reset to 00000.");
      while (digitalRead(PIN_RESET_BUTTON) == LOW) {
        delay(10);
      }
    }
  }

  // 2. Safely copy volatile telemetry from ISR
  uint32_t currentTurns;
  uint64_t lastPulseUs;
  uint64_t deltaUs;
  bool     pulseTriggered;

  portENTER_CRITICAL(&timerMux);
  currentTurns   = g_totalTurns;
  lastPulseUs    = g_lastPulseTimeUs;
  deltaUs        = g_pulseDeltaUs;
  pulseTriggered = g_newPulseTriggered;
  g_newPulseTriggered = false;
  portEXIT_CRITICAL(&timerMux);

  // 3. Calculate Instantaneous & Filtered RPM
  float instantRpm = 0.0f;
  uint64_t timeSinceLastPulseMs = (nowUs - lastPulseUs) / 1000ULL;

  if (lastPulseUs > 0 && timeSinceLastPulseMs < SPINDLE_TIMEOUT_MS && deltaUs > 0) {
    instantRpm = 60000000.0f / (float)deltaUs;
    // Exponential moving average filter for jitter-free display
    if (filteredRpm == 0.0f) {
      filteredRpm = instantRpm;
    } else {
      filteredRpm = (0.70f * instantRpm) + (0.30f * filteredRpm);
    }
  } else {
    filteredRpm = 0.0f;
  }

  // 4. Trigger High-Power Red Pulse LED with Adaptive Strobe Timing
  // Shortens pulse width at high RPM so flashes never blur into a continuous light
  if (pulseTriggered) {
    uint32_t revPeriodMs = (deltaUs > 0) ? (uint32_t)(deltaUs / 1000ULL) : 250UL;
    uint32_t dynamicPulseMs = constrain((uint32_t)(revPeriodMs * 0.28f), PULSE_MIN_MS, PULSE_MAX_MS);

    digitalWrite(PIN_RED_PULSE_LED, HIGH);
    redLedState = true;
    redPulseOffTimeMs = nowMs + dynamicPulseMs;

    Serial.printf("TURN: %05lu | RPM: %6.1f | Strobe: %lu ms\n",
                  (unsigned long)currentTurns, filteredRpm, (unsigned long)dynamicPulseMs);
  }

  // Turn off Red Strobe LED after adaptive duration expires
  if (redLedState && (int32_t)(nowMs - redPulseOffTimeMs) >= 0) {
    digitalWrite(PIN_RED_PULSE_LED, LOW);
    redLedState = false;
  }

  // 5. Refresh 16x2 LCD Display at 10 Hz
  if (nowMs - lastLcdUpdateMs >= LCD_UPDATE_RATE_MS) {
    lastLcdUpdateMs = nowMs;

    char line0[17];
    char line1[17];
    uint16_t displayRpm = (uint16_t)(filteredRpm + 0.5f);

    // Line 1: TURNS: 00124
    snprintf(line0, sizeof(line0), "TURNS: %05lu    ", (unsigned long)(currentTurns % 100000UL));

    // Line 2: RPM:   060 [PULSE/OK]
    const char* statusTag = redLedState ? "PULSE!" : (displayRpm > 0 ? "ACTIVE" : "READY ");
    snprintf(line1, sizeof(line1), "RPM:%4u [%s]", displayRpm, statusTag);

    lcd.setCursor(0, 0);
    lcd.print(line0);
    lcd.setCursor(0, 1);
    lcd.print(line1);
  }
}
