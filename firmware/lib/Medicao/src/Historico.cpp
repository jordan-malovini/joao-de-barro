#include "Historico.h"

namespace jdb {

static constexpr uint32_t MAGICA = 0x4A444231;  // "JDB1"

Historico::Historico(Armazenamento& meio, uint32_t capacidade)
    : meio_(meio), capacidade_(capacidade), cab_{MAGICA, capacidade, 0, 0} {}

bool Historico::iniciar() {
  Cabecalho lido{};
  if (meio_.ler(0, &lido, sizeof(lido)) && lido.magica == MAGICA &&
      lido.capacidade == capacidade_ && lido.inicio < capacidade_ &&
      lido.quantidade <= capacidade_) {
    cab_ = lido;
    return true;
  }
  return limpar();
}

bool Historico::limpar() {
  cab_ = Cabecalho{MAGICA, capacidade_, 0, 0};
  return gravarCabecalho();
}

bool Historico::gravarCabecalho() {
  return meio_.escrever(0, &cab_, sizeof(cab_));
}

bool Historico::adicionar(const Registro& r) {
  if (capacidade_ == 0) return false;
  const uint32_t slot = (cab_.inicio + cab_.quantidade) % capacidade_;
  if (!meio_.escrever(posicao(slot), &r, sizeof(r))) return false;
  if (cab_.quantidade < capacidade_) {
    cab_.quantidade++;
  } else {
    cab_.inicio = (cab_.inicio + 1) % capacidade_;  // sobrescreveu o mais antigo
  }
  return gravarCabecalho();
}

bool Historico::ler(uint32_t i, Registro& r) const {
  if (i >= cab_.quantidade) return false;
  const uint32_t slot = (cab_.inicio + i) % capacidade_;
  return meio_.ler(posicao(slot), &r, sizeof(r));
}

uint32_t Historico::corrigirHora(int64_t delta) {
  uint32_t corrigidos = 0;
  for (uint32_t i = 0; i < cab_.quantidade; i++) {
    const uint32_t slot = (cab_.inicio + i) % capacidade_;
    Registro r{};
    if (!meio_.ler(posicao(slot), &r, sizeof(r))) continue;
    if (r.tempo >= HORA_MINIMA_VALIDA) continue;
    const int64_t novo = static_cast<int64_t>(r.tempo) + delta;
    if (novo < 0 || novo > 0xFFFFFFFFLL) continue;
    r.tempo = static_cast<uint32_t>(novo);
    if (meio_.escrever(posicao(slot), &r, sizeof(r))) corrigidos++;
  }
  return corrigidos;
}

}  // namespace jdb
