#include <unity.h>
#include "Medicao.h"

using namespace jdb;

void setUp() {}
void tearDown() {}

static const Calibracao CAL{2600, 1100};
static const Limites LIM{85, 45, 30};

void test_umidade_extremos() {
  TEST_ASSERT_FLOAT_WITHIN(0.01, 0.0, umidadePercentual(2600, CAL));
  TEST_ASSERT_FLOAT_WITHIN(0.01, 100.0, umidadePercentual(1100, CAL));
  TEST_ASSERT_FLOAT_WITHIN(0.01, 50.0, umidadePercentual(1850, CAL));
}

void test_umidade_limita_0_a_100() {
  TEST_ASSERT_FLOAT_WITHIN(0.01, 0.0, umidadePercentual(3000, CAL));
  TEST_ASSERT_FLOAT_WITHIN(0.01, 100.0, umidadePercentual(500, CAL));
}

void test_calibracao_invalida() {
  TEST_ASSERT_FLOAT_WITHIN(0.01, 0.0, umidadePercentual(1500, Calibracao{1500, 1500}));
}

void test_classificar() {
  TEST_ASSERT_EQUAL(Estado::Encharcado, classificar(90, LIM));
  TEST_ASSERT_EQUAL(Estado::Ideal, classificar(85, LIM));
  TEST_ASSERT_EQUAL(Estado::Ideal, classificar(45, LIM));
  TEST_ASSERT_EQUAL(Estado::Atencao, classificar(44.9f, LIM));
  TEST_ASSERT_EQUAL(Estado::Atencao, classificar(30, LIM));
  TEST_ASSERT_EQUAL(Estado::Critico, classificar(29.9f, LIM));
  TEST_ASSERT_EQUAL_STRING("atencao", nomeEstado(Estado::Atencao));
}

void test_limites_validos() {
  TEST_ASSERT_TRUE(limitesValidos(LIM));
  TEST_ASSERT_FALSE(limitesValidos(Limites{40, 45, 30}));
  TEST_ASSERT_FALSE(limitesValidos(Limites{85, 30, 30}));
  TEST_ASSERT_FALSE(limitesValidos(Limites{101, 45, 30}));
}

void test_bateria() {
  TEST_ASSERT_EQUAL(NivelBateria::Boa, nivelBateria(4100));
  TEST_ASSERT_EQUAL(NivelBateria::Media, nivelBateria(3600));
  TEST_ASSERT_EQUAL(NivelBateria::Fraca, nivelBateria(3400));
}

void test_mediana() {
  uint16_t a[] = {5, 1, 9, 3, 7};
  TEST_ASSERT_EQUAL_UINT16(5, mediana(a, 5));
  uint16_t b[] = {4, 1, 3, 2};
  TEST_ASSERT_EQUAL_UINT16(2, mediana(b, 4));  // (2+3)/2 = 2 (inteiro)
  TEST_ASSERT_EQUAL_UINT16(0, mediana(b, 0));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_umidade_extremos);
  RUN_TEST(test_umidade_limita_0_a_100);
  RUN_TEST(test_calibracao_invalida);
  RUN_TEST(test_classificar);
  RUN_TEST(test_limites_validos);
  RUN_TEST(test_bateria);
  RUN_TEST(test_mediana);
  return UNITY_END();
}
