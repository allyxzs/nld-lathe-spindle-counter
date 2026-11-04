# NLD Technical Architecture & High-Speed Calibration

**Repository:** [https://github.com/allyxzs/nld-lathe-spindle-counter](https://github.com/allyxzs/nld-lathe-spindle-counter)

---

## 1. Why Hardware Interrupts (`IRAM_ATTR`) Matter on Metal Lathes

Conventional hobbyist tachometers poll `digitalRead()` inside the main `loop()`. When driving an I2C character LCD (`LiquidCrystal_I2C`), each screen refresh takes **12 ms to 25 ms** over the 100 kHz I2C bus.

At **240 RPM** (4 revolutions/second), the N52 magnet passes the 8 mm sensing window in less than **4 milliseconds**. A software polling loop blocked by an I2C LCD transaction completely misses the magnet pass, leading to dropped counts and erratic RPM readings.

### The NLD Solution:
- **Zero-Latency Hardware ISR:** By attaching a falling-edge interrupt (`attachInterrupt(..., FALLING)`) stored in internal instruction RAM (`IRAM_ATTR`), the ESP32 preempts any ongoing I2C transaction and captures the exact microsecond timestamp (`esp_timer_get_time()`) in **< 2 microseconds**.
- **Critical Section Spinlocks (`portMUX_TYPE`):** Guarantees atomic 64-bit timestamp transfers between the ISR and main loop without race conditions.

---

## 2. Adaptive Red Pulse Strobe Algorithm

If the visual indicator LED uses a fixed `150 ms` turn-on delay, at speeds above **200 RPM** (period $\le 300\text{ ms}$) the LED stays illuminated for more than half the cycle, blurring into a continuous glow.

The NLD firmware dynamically scales the red pulse duration $T_{\text{pulse}}$ as a function of the measured revolution period $T_{\text{rev}}$:

$$T_{\text{pulse}} = \text{clamp}\left(0.28 \times T_{\text{rev}},\; 28\text{ ms},\; 90\text{ ms}\right)$$

| Spindle Speed (RPM) | Revolution Period ($T_{\text{rev}}$) | Adaptive Red Pulse Width ($T_{\text{pulse}}$) | Duty Cycle | Visual Appearance |
| :---: | :---: | :---: | :---: | :--- |
| **30 RPM** | 2000 ms | 90 ms | 4.5% | Full bright flash |
| **60 RPM** | 1000 ms | 90 ms | 9.0% | Crisp 1 Hz strobe |
| **120 RPM** | 500 ms | 90 ms | 18.0% | Sharp 2 Hz strobe |
| **240 RPM** | 250 ms | 70 ms | 28.0% | Distinct high-speed pulse |
| **300 RPM** | 200 ms | 56 ms | 28.0% | Zero blur, clean separation |
| **600 RPM** | 100 ms | 28 ms | 28.0% | Ultra-crisp micro-strobe |
