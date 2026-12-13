// Leituras extras pedidas pelo Ninho. Rodar no PC: pio test -e native
#include <unity.h>

#include "Acordar.h"

using namespace jdb;

void setUp() {}
void tearDown() {}

static const uint32_t T = 1800000000;

static void anotaEmOrdem() {
  LeiturasExtras x;
  anotarExtra(x, T + 3000, T);
  anotarExtra(x, T + 1000, T);
  TEST_ASSERT_EQUAL_UINT32(T + 1000, x.em[0]);
  TEST_ASSERT_EQUAL_UINT32(T + 3000, x.em[1]);
}

static void ignoraPassadoLongeERepetido() {
  LeiturasExtras x;
  anotarExtra(x, T - 10, T);
  anotarExtra(x, T + 3 * 86400, T);
  anotarExtra(x, T + 1000, T);
  anotarExtra(x, T + 1100, T);  // 100 s do outro: repetido
  TEST_ASSERT_EQUAL_UINT32(T + 1000, x.em[0]);
  TEST_ASSERT_EQUAL_UINT32(0, x.em[1]);
}

static void cheioFicaComOsMaisCedo() {
  LeiturasExtras x;
  for (uint32_t i = 1; i <= 4; i++) anotarExtra(x, T + i * 1000, T);
  anotarExtra(x, T + 9000, T);  // mais tarde: fica de fora
  TEST_ASSERT_EQUAL_UINT32(T + 4000, x.em[3]);
  anotarExtra(x, T + 500, T);   // mais cedo: entra no lugar do último
  TEST_ASSERT_EQUAL_UINT32(T + 500, x.em[0]);
  TEST_ASSERT_EQUAL_UINT32(T + 3000, x.em[3]);
}

static void acordaNoQueVemAntes() {
  LeiturasExtras x;
  TEST_ASSERT_EQUAL_UINT32(T + 1800, proximoAcordar(x, T + 1800));
  anotarExtra(x, T + 600, T);
  TEST_ASSERT_EQUAL_UINT32(T + 600, proximoAcordar(x, T + 1800));
  TEST_ASSERT_EQUAL_UINT32(T + 300, proximoAcordar(x, T + 300));
}

static void venceETira() {
  LeiturasExtras x;
  anotarExtra(x, T + 600, T);
  anotarExtra(x, T + 1200, T);
  TEST_ASSERT_FALSE(vencerExtras(x, T + 500));
  TEST_ASSERT_TRUE(vencerExtras(x, T + 590));  // folga de 30 s
  TEST_ASSERT_EQUAL_UINT32(T + 1200, x.em[0]);
  TEST_ASSERT_EQUAL_UINT32(0, x.em[1]);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(anotaEmOrdem);
  RUN_TEST(ignoraPassadoLongeERepetido);
  RUN_TEST(cheioFicaComOsMaisCedo);
  RUN_TEST(acordaNoQueVemAntes);
  RUN_TEST(venceETira);
  return UNITY_END();
}
