#include <Arduino.h>
#include <unity.h>
#include <string.h>

#include "../src/main/csv_format.h"
#include "../src/session/session_recorder.h"
#include "../src/session/session_recorder.cpp" // Enlaza la implementación para el test en esp32dev

// Una sola instancia global para no desbordar la DRAM del ESP32
static SessionRecorder r;

void setUp(void) {
  // Reinicia el estado de la única instancia antes de cada test
  new (&r) SessionRecorder();
}

void tearDown(void) {}

static ImuSample mk(uint32_t idx, uint32_t t, uint8_t flags = 0) {
  ImuSample s{};
  s.idx = idx;
  s.t_us = t;
  s.ax = 0.1f;
  s.az = 9.81f;
  s.qw = 1.0f;
  s.flags = flags;
  return s;
}

void test_csv_header_tiene_13_columnas() {
  int commas = 0;
  for (const char* p = csv::header(); *p; ++p) {
    if (*p == ',') ++commas;
  }
  TEST_ASSERT_EQUAL(12, commas);
}

void test_csv_linea_valida() {
  char b[200];
  const int n = csv::formatLine(b, sizeof b, mk(5, 3000), 1000);
  TEST_ASSERT_GREATER_THAN(0, n);
  TEST_ASSERT_EQUAL_STRING("5,2000,0.1000,0.0000,9.8100,0.0000,0.0000,0.0000,1.00000,0.00000,0.00000,0.00000,0\n", b);
}

void test_csv_no_desborda_buffer() {
  char b[8];
  TEST_ASSERT_EQUAL(-1, csv::formatLine(b, sizeof b, mk(1, 1), 0));
}

void test_recorder_ignora_muestras_si_no_graba() {
  r.push(mk(0, 100));
  TEST_ASSERT_EQUAL(0, r.count());
}

void test_recorder_graba_y_calcula_tasa() {
  TEST_ASSERT_TRUE(r.start("P01", 3));
  for (uint32_t i = 0; i < 101; ++i) {
    r.push(mk(i, 5000 + i * 10000, i == 50 ? FLAG_GAP : 0));
  }
  r.stop();
  TEST_ASSERT_EQUAL(101, r.count());
  TEST_ASSERT_EQUAL(1, r.gaps());
  TEST_ASSERT_EQUAL_STRING("P01", r.participant());
  TEST_ASSERT_EQUAL(3, r.jump());
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 100.0f, r.effectiveRateHz());
}

void test_recorder_no_inicia_dos_veces() {
  TEST_ASSERT_TRUE(r.start("A", 1));
  TEST_ASSERT_FALSE(r.start("B", 2));
}

void test_recorder_desborde_cierra_sesion() {
  r.start("P01", 1);
  for (size_t i = 0; i < cfg::MAX_SAMPLES + 5; ++i) {
    r.push(mk(0, i * 10000));
  }
  TEST_ASSERT_EQUAL(cfg::MAX_SAMPLES, r.count());
  TEST_ASSERT_TRUE(r.overflowed());
  TEST_ASSERT_TRUE(r.state() == SessionRecorder::State::Ready);
}

void setup() {
  delay(2000);
  UNITY_BEGIN();
  RUN_TEST(test_csv_header_tiene_13_columnas);
  RUN_TEST(test_csv_linea_valida);
  RUN_TEST(test_csv_no_desborda_buffer);
  RUN_TEST(test_recorder_ignora_muestras_si_no_graba);
  RUN_TEST(test_recorder_graba_y_calcula_tasa);
  RUN_TEST(test_recorder_no_inicia_dos_veces);
  RUN_TEST(test_recorder_desborde_cierra_sesion);
  UNITY_END();
}

void loop() {}