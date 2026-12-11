#include <unity.h>
#include "Janelas.h"

using namespace jdb;

void setUp() {}
void tearDown() {}

static const Janela J[MAX_JANELAS] = {{7 * 60, 30}, {17 * 60, 30}, {0, 0}};
static uint32_t h(uint32_t hora, uint32_t min) { return hora * 3600 + min * 60; }

void test_dentro_da_janela() {
  TEST_ASSERT_EQUAL_UINT32(30 * 60, segundosRestantesNaJanela(J, MAX_JANELAS, h(7, 0)));
  TEST_ASSERT_EQUAL_UINT32(10 * 60, segundosRestantesNaJanela(J, MAX_JANELAS, h(7, 20)));
  TEST_ASSERT_EQUAL_UINT32(0, segundosRestantesNaJanela(J, MAX_JANELAS, h(7, 30)));
  TEST_ASSERT_EQUAL_UINT32(0, segundosRestantesNaJanela(J, MAX_JANELAS, h(12, 0)));
}

void test_proxima_janela() {
  TEST_ASSERT_EQUAL_UINT32(h(1, 0), segundosAteProximaJanela(J, MAX_JANELAS, h(6, 0)));
  TEST_ASSERT_EQUAL_UINT32(h(5, 0), segundosAteProximaJanela(J, MAX_JANELAS, h(12, 0)));
  // depois da última, a próxima é a das 7h do dia seguinte
  TEST_ASSERT_EQUAL_UINT32(h(8, 0), segundosAteProximaJanela(J, MAX_JANELAS, h(23, 0)));
  // dentro da janela das 7h, a próxima é a das 17h
  TEST_ASSERT_EQUAL_UINT32(h(9, 50), segundosAteProximaJanela(J, MAX_JANELAS, h(7, 10)));
}

void test_passa_da_meia_noite() {
  const Janela n[1] = {{23 * 60 + 50, 20}};
  TEST_ASSERT_EQUAL_UINT32(15 * 60, segundosRestantesNaJanela(n, 1, h(23, 55)));
  TEST_ASSERT_EQUAL_UINT32(5 * 60, segundosRestantesNaJanela(n, 1, h(0, 5)));
  TEST_ASSERT_EQUAL_UINT32(0, segundosRestantesNaJanela(n, 1, h(0, 10)));
}

void test_sem_janelas() {
  const Janela n[2] = {{0, 0}, {600, 0}};
  TEST_ASSERT_EQUAL_UINT32(NENHUMA, segundosAteProximaJanela(n, 2, h(5, 0)));
  TEST_ASSERT_EQUAL_UINT32(0, segundosRestantesNaJanela(n, 2, h(10, 0)));
}

void test_faixa_longa() {
  // das 6h às 20h (14 h) e das 22h às 6h (passa da meia-noite)
  const Janela n[2] = {{6 * 60, 14 * 60}, {22 * 60, 8 * 60}};
  TEST_ASSERT_TRUE(janelaValida(n[0]));
  TEST_ASSERT_EQUAL_UINT32(h(8, 0), segundosRestantesNaJanela(n, 1, h(12, 0)));
  TEST_ASSERT_EQUAL_UINT32(h(1, 0), segundosRestantesNaJanela(n, 2, h(5, 0)));
  TEST_ASSERT_EQUAL_UINT32(0, segundosRestantesNaJanela(n, 2, h(21, 0)));
  const Janela dia{0, 1440};
  TEST_ASSERT_FALSE(janelaValida(dia));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_dentro_da_janela);
  RUN_TEST(test_proxima_janela);
  RUN_TEST(test_passa_da_meia_noite);
  RUN_TEST(test_sem_janelas);
  RUN_TEST(test_faixa_longa);
  return UNITY_END();
}
