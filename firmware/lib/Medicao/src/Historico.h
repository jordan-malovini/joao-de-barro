// JOÃO DE BARRO - histórico de leituras num arquivo circular de tamanho fixo.
//
// O arquivo tem um cabeçalho e N posições de registro. Quando enche, a
// leitura nova sobrescreve a mais antiga. O acesso ao meio de armazenamento
// passa por uma interface, para os testes rodarem com memória comum.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace jdb {

// Antes desta data o relógio ainda não foi acertado (sem hora real).
constexpr uint32_t HORA_MINIMA_VALIDA = 1704067200u;  // 01/01/2024

struct Registro {
  uint32_t tempo;        // segundos desde 1970 (UTC), ou desde o boot se sem hora
  uint16_t bruto_mV;     // tensão do sensor, para recalibrar depois
  uint16_t umidade_x10;  // % x 10 (0..1000)
  uint16_t bateria_mV;
  uint16_t reservado;
};
static_assert(sizeof(Registro) == 12, "Registro deve ter 12 bytes");

class Armazenamento {
 public:
  virtual ~Armazenamento() = default;
  virtual bool ler(uint32_t posicao, void* dados, size_t tamanho) = 0;
  virtual bool escrever(uint32_t posicao, const void* dados, size_t tamanho) = 0;
};

class Historico {
 public:
  Historico(Armazenamento& meio, uint32_t capacidade);

  // Lê o cabeçalho; se não existir ou for de outra versão, começa vazio.
  bool iniciar();
  bool adicionar(const Registro& r);
  uint32_t quantidade() const { return cab_.quantidade; }
  uint32_t capacidade() const { return capacidade_; }
  // i = 0 é o registro mais antigo.
  bool ler(uint32_t i, Registro& r) const;
  // Soma delta a todo registro com tempo < HORA_MINIMA_VALIDA. Usado quando o
  // relógio é acertado pela primeira vez: as leituras feitas antes ganham hora.
  uint32_t corrigirHora(int64_t delta);
  bool limpar();

 private:
  struct Cabecalho {
    uint32_t magica;
    uint32_t capacidade;
    uint32_t inicio;      // posição do registro mais antigo
    uint32_t quantidade;
  };
  bool gravarCabecalho();
  uint32_t posicao(uint32_t slot) const {
    return sizeof(Cabecalho) + slot * sizeof(Registro);
  }

  Armazenamento& meio_;
  uint32_t capacidade_;
  Cabecalho cab_;
};

}  // namespace jdb
