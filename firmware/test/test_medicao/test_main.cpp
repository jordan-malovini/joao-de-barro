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

void test_corte_de_bateria() {
  TEST_ASSERT_TRUE(bateriaPermite(4100, BATERIA_SEM_WIFI_mV));
  TEST_ASSERT_TRUE(bateriaPermite(3500, BATERIA_SEM_JANELAS_mV));
  TEST_ASSERT_FALSE(bateriaPermite(3499, BATERIA_SEM_JANELAS_mV));
  TEST_ASSERT_FALSE(bateriaPermite(3300, BATERIA_SEM_WIFI_mV));
  TEST_ASSERT_TRUE(bateriaPermite(0, BATERIA_SEM_WIFI_mV));     // sem divisor: não corta
  TEST_ASSERT_TRUE(bateriaPermite(2499, BATERIA_SEM_WIFI_mV));
}

void test_sensor_sem_sinal() {
  VigiaSensor v;
  TEST_ASSERT_EQUAL(FalhaSensor::SemSinal, conferirSensor(v, 0, 100.0f, 1000));
  TEST_ASSERT_EQUAL(FalhaSensor::Nenhuma, conferirSensor(v, 1800, 55.0f, 2800));
  TEST_ASSERT_EQUAL(FalhaSensor::SemSinal, conferirSensor(v, 99, 100.0f, 4600));
  TEST_ASSERT_EQUAL_FLOAT(55.0f, v.ultima);  // a leitura ruim não vira referência
}

void test_sonda_solta() {
  VigiaSensor v;
  TEST_ASSERT_EQUAL(FalhaSensor::Nenhuma, conferirSensor(v, 1800, 60.0f, 1000));
  TEST_ASSERT_EQUAL(FalhaSensor::Solto, conferirSensor(v, 2600, 0.0f, 2800));
  // continua marcada enquanto ler zero, mesmo dias depois
  TEST_ASSERT_EQUAL(FalhaSensor::Solto, conferirSensor(v, 2600, 0.0f, 300000));
  TEST_ASSERT_EQUAL(FalhaSensor::Nenhuma, conferirSensor(v, 1900, 50.0f, 301800));
}

void test_solo_secando_devagar() {
  VigiaSensor v;
  uint32_t t = 1000;
  for (float u = 60.0f; u >= 0.0f; u -= 4.0f, t += 1800)  // seca aos poucos até zero
    TEST_ASSERT_EQUAL(FalhaSensor::Nenhuma, conferirSensor(v, 2000, u, t));
  VigiaSensor w;  // seco desde o começo (ainda sem rega) não é falha
  TEST_ASSERT_EQUAL(FalhaSensor::Nenhuma, conferirSensor(w, 2600, 0.0f, 1000));
  VigiaSensor x;  // e depois de muito tempo sem medir, não dá para saber
  conferirSensor(x, 1800, 60.0f, 1000);
  TEST_ASSERT_EQUAL(FalhaSensor::Nenhuma, conferirSensor(x, 2600, 0.0f, 1000 + 2 * 86400));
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
  RUN_TEST(test_corte_de_bateria);
  RUN_TEST(test_sensor_sem_sinal);
  RUN_TEST(test_sonda_solta);
  RUN_TEST(test_solo_secando_devagar);
  return UNITY_END();
}
