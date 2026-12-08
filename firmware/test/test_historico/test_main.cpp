#include <string.h>
#include <unity.h>
#include <vector>
#include "Historico.h"

using namespace jdb;

class Memoria : public Armazenamento {
 public:
  std::vector<uint8_t> dados;
  bool ler(uint32_t pos, void* d, size_t n) override {
    if (pos + n > dados.size()) return false;
    memcpy(d, dados.data() + pos, n);
    return true;
  }
  bool escrever(uint32_t pos, const void* d, size_t n) override {
    if (pos + n > dados.size()) dados.resize(pos + n, 0);
    memcpy(dados.data() + pos, d, n);
    return true;
  }
};

void setUp() {}
void tearDown() {}

static Registro reg(uint32_t t) { return Registro{t, 1500, 500, 3900, 0}; }

void test_vazio_e_adicionar() {
  Memoria m;
  Historico h(m, 4);
  TEST_ASSERT_TRUE(h.iniciar());
  TEST_ASSERT_EQUAL_UINT32(0, h.quantidade());
  h.adicionar(reg(10));
  h.adicionar(reg(20));
  Registro r{};
  TEST_ASSERT_EQUAL_UINT32(2, h.quantidade());
  TEST_ASSERT_TRUE(h.ler(0, r));
  TEST_ASSERT_EQUAL_UINT32(10, r.tempo);
  TEST_ASSERT_FALSE(h.ler(2, r));
}

void test_circular_sobrescreve_mais_antigo() {
  Memoria m;
  Historico h(m, 3);
  h.iniciar();
  for (uint32_t t = 1; t <= 5; t++) h.adicionar(reg(t));
  Registro r{};
  TEST_ASSERT_EQUAL_UINT32(3, h.quantidade());
  h.ler(0, r);
  TEST_ASSERT_EQUAL_UINT32(3, r.tempo);
  h.ler(2, r);
  TEST_ASSERT_EQUAL_UINT32(5, r.tempo);
}

void test_reabre_e_mantem() {
  Memoria m;
  {
    Historico h(m, 3);
    h.iniciar();
    for (uint32_t t = 1; t <= 4; t++) h.adicionar(reg(t));
  }
  Historico h2(m, 3);
  h2.iniciar();
  Registro r{};
  TEST_ASSERT_EQUAL_UINT32(3, h2.quantidade());
  h2.ler(0, r);
  TEST_ASSERT_EQUAL_UINT32(2, r.tempo);
}

void test_outra_capacidade_recomeca() {
  Memoria m;
  {
    Historico h(m, 3);
    h.iniciar();
    h.adicionar(reg(1));
  }
  Historico h2(m, 10);
  h2.iniciar();
  TEST_ASSERT_EQUAL_UINT32(0, h2.quantidade());
}

void test_corrigir_hora() {
  Memoria m;
  Historico h(m, 5);
  h.iniciar();
  h.adicionar(reg(100));                       // sem hora (desde o boot)
  h.adicionar(reg(1800));                      // sem hora
  h.adicionar(reg(HORA_MINIMA_VALIDA + 50));   // já com hora
  const int64_t delta = 1765000000LL - 2000;   // acertou o relógio
  TEST_ASSERT_EQUAL_UINT32(2, h.corrigirHora(delta));
  Registro r{};
  h.ler(0, r);
  TEST_ASSERT_EQUAL_UINT32(1765000000u - 1900, r.tempo);
  h.ler(2, r);
  TEST_ASSERT_EQUAL_UINT32(HORA_MINIMA_VALIDA + 50, r.tempo);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_vazio_e_adicionar);
  RUN_TEST(test_circular_sobrescreve_mais_antigo);
  RUN_TEST(test_reabre_e_mantem);
  RUN_TEST(test_outra_capacidade_recomeca);
  RUN_TEST(test_corrigir_hora);
  return UNITY_END();
}
