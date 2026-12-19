"""Testes da matemática do firmware NLD, sem hardware.

Lê as constantes reais de firmware/nld_spindle_counter/config.h e confere
as fórmulas usadas no .ino (RPM instantâneo, filtro EMA, strobe adaptativo
e teto de debounce) contra os valores documentados no README.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONFIG = (ROOT / "firmware/nld_spindle_counter/config.h").read_text(encoding="utf-8")
INO = (ROOT / "firmware/nld_spindle_counter/nld_spindle_counter.ino").read_text(encoding="utf-8")


def const(name):
    match = re.search(rf"#define\s+{name}\s+(0x[0-9A-Fa-f]+|\d+)(?:UL)?\b", CONFIG)
    assert match, f"{name} não encontrado em config.h"
    return int(match.group(1), 0)


def rpm_from_delta_us(delta_us):
    return 60_000_000.0 / delta_us


def strobe_ms(rev_period_ms):
    return max(const("PULSE_MIN_MS"), min(const("PULSE_MAX_MS"), int(rev_period_ms * 0.28)))


class ConfigTests(unittest.TestCase):
    def test_pins_match_readme_wiring(self):
        self.assertEqual(const("PIN_HALL_SENSOR"), 27)
        self.assertEqual(const("PIN_RED_PULSE_LED"), 25)
        self.assertEqual(const("PIN_RESET_BUTTON"), 26)
        self.assertEqual(const("PIN_I2C_SDA"), 21)
        self.assertEqual(const("PIN_I2C_SCL"), 22)
        pins = [const(n) for n in ("PIN_HALL_SENSOR", "PIN_RED_PULSE_LED",
                                   "PIN_RESET_BUTTON", "PIN_BATTERY_ADC",
                                   "PIN_I2C_SDA", "PIN_I2C_SCL")]
        self.assertEqual(len(pins), len(set(pins)), "pinos GPIO duplicados")

    def test_debounce_ceiling_is_12000_rpm(self):
        # 5.000 us entre pulsos => no máximo 12.000 RPM, como documentado.
        self.assertEqual(const("ISR_DEBOUNCE_US"), 5000)
        self.assertAlmostEqual(rpm_from_delta_us(const("ISR_DEBOUNCE_US")), 12000.0)

    def test_pulse_bounds_documented(self):
        self.assertEqual(const("PULSE_MIN_MS"), 28)
        self.assertEqual(const("PULSE_MAX_MS"), 90)
        self.assertLess(const("PULSE_MIN_MS"), const("PULSE_MAX_MS"))


class FormulaTests(unittest.TestCase):
    def test_rpm_formula_present_in_firmware(self):
        self.assertIn("60000000.0f / (float)deltaUs", INO)
        self.assertAlmostEqual(rpm_from_delta_us(200_000), 300.0)   # 300 RPM
        self.assertAlmostEqual(rpm_from_delta_us(1_000_000), 60.0)  # 60 RPM
        self.assertAlmostEqual(rpm_from_delta_us(6_000_000), 10.0)  # 10 RPM

    def test_ema_weights_sum_to_one(self):
        match = re.search(r"\(([\d.]+)f \* instantRpm\) \+ \(([\d.]+)f \* filteredRpm\)", INO)
        self.assertIsNotNone(match, "filtro EMA não encontrado no .ino")
        self.assertAlmostEqual(float(match.group(1)) + float(match.group(2)), 1.0)

    def test_strobe_scales_and_clamps(self):
        self.assertIn("revPeriodMs * 0.28f", INO)
        self.assertEqual(strobe_ms(200), 56)    # 300 RPM: período 200 ms
        self.assertEqual(strobe_ms(100), 28)    # rápido: piso de 28 ms
        self.assertEqual(strobe_ms(6000), 90)   # 10 RPM: teto de 90 ms
        for period in range(50, 6001, 50):
            self.assertGreaterEqual(strobe_ms(period), 28)
            self.assertLessEqual(strobe_ms(period), 90)

    def test_timeout_and_isr_guards_present(self):
        self.assertIn("SPINDLE_TIMEOUT_MS", INO)
        self.assertIn("diffUs >= ISR_DEBOUNCE_US", INO)
        self.assertIn("IRAM_ATTR onHallSensorPass", INO)
        # Timeout de 2,5 s zera o RPM quando o torno para (README).
        self.assertEqual(const("SPINDLE_TIMEOUT_MS"), 2500)


if __name__ == "__main__":
    unittest.main()
