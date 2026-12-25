// JOÃO DE BARRO - registro das leituras.
//
// Cada leitura vai primeiro para a RAM do RTC, que sobrevive ao deep sleep.
// A cada 12 leituras (6 h, com leitura a cada 30 min) ou quando o Wi-Fi liga,
// elas são gravadas no arquivo /historico.bin do LittleFS. Isso evita montar
// o sistema de arquivos e gastar a flash a cada acordada. Se a bateria for
// desligada, perdem-se no máximo as leituras ainda não gravadas.

#include <LittleFS.h>
#include <time.h>

#include "sistema.h"

namespace jdb {

static constexpr uint8_t MAX_PENDENTES = 24;
static constexpr uint8_t DESCARREGAR_COM = 12;
static const char* const ARQUIVO = "/historico.bin";

RTC_DATA_ATTR static Registro pendentes[MAX_PENDENTES];
RTC_DATA_ATTR static uint8_t nPendentes = 0;
RTC_DATA_ATTR static Registro ultimo;
RTC_DATA_ATTR static bool temUltimo = false;

class ArquivoLittleFS : public Armazenamento {
 public:
  bool abrir(uint32_t tamanho) {
    if (!LittleFS.exists(ARQUIVO)) {
      File novo = LittleFS.open(ARQUIVO, "w");
      if (!novo) return false;
      // reserva o arquivo inteiro de uma vez
      uint8_t zeros[256] = {0};
      for (uint32_t escrito = 0; escrito < tamanho; escrito += sizeof(zeros)) {
        const size_t n = min<uint32_t>(sizeof(zeros), tamanho - escrito);
        novo.write(zeros, n);
      }
      novo.close();
    }
    arquivo_ = LittleFS.open(ARQUIVO, "r+");
    return static_cast<bool>(arquivo_);
  }
  bool ler(uint32_t pos, void* dados, size_t n) override {
    return arquivo_.seek(pos) && arquivo_.read(static_cast<uint8_t*>(dados), n) == n;
  }
  bool escrever(uint32_t pos, const void* dados, size_t n) override {
    if (!arquivo_.seek(pos)) return false;
    const bool ok = arquivo_.write(static_cast<const uint8_t*>(dados), n) == n;
    arquivo_.flush();
    return ok;
  }

 private:
  File arquivo_;
};

static ArquivoLittleFS meio;
static Historico historico(meio, CAPACIDADE_HISTORICO);
static bool aberto = false;

Historico* abrirHistorico() {
  if (aberto) return &historico;
  if (!LittleFS.begin(true)) return nullptr;  // true: formata se estiver vazio
  const uint32_t tamanho = 16 + CAPACIDADE_HISTORICO * sizeof(Registro);
  if (!meio.abrir(tamanho) || !historico.iniciar()) return nullptr;
  aberto = true;
  return &historico;
}

static Registro paraRegistro(const Leitura& l) {
  Registro r{};
  r.tempo = l.tempo;
  r.bruto_mV = l.bruto_mV;
  r.umidade_x10 = static_cast<uint16_t>(l.umidade * 10.0f + 0.5f);
  r.bateria_mV = l.bateria_mV;
  return r;
}

void registrar(const Leitura& l) {
  ultimo = paraRegistro(l);
  temUltimo = true;
  // Leitura com defeito (sensor sem sinal ou sonda solta) aparece na tela, mas não entra no histórico,
  // no CSV nem no Drive: lá ela viraria um 100 % ou 0 % de mentira.
  if (l.falha != FalhaSensor::Nenhuma) return;
  if (nPendentes < MAX_PENDENTES) {
    pendentes[nPendentes++] = ultimo;
  } else {
    // não conseguiu gravar antes: descarta o mais antigo dos pendentes
    memmove(pendentes, pendentes + 1, sizeof(Registro) * (MAX_PENDENTES - 1));
    pendentes[MAX_PENDENTES - 1] = ultimo;
  }
  if (nPendentes >= DESCARREGAR_COM) descarregarPendentes();
}

bool descarregarPendentes() {
  if (nPendentes == 0) return true;
  Historico* h = abrirHistorico();
  if (!h) return false;
  for (uint8_t i = 0; i < nPendentes; i++) h->adicionar(pendentes[i]);
  nPendentes = 0;
  return true;
}

bool ultimaLeitura(Leitura& l) {
  if (!temUltimo) return false;
  l.tempo = ultimo.tempo;
  l.bruto_mV = ultimo.bruto_mV;
  l.bateria_mV = ultimo.bateria_mV;
  l.umidade = ultimo.umidade_x10 / 10.0f;
  l.estado = classificar(l.umidade, config.lim);
  l.falha = falhaDoSensor();
  return true;
}

void corrigirHoraPendentes(int64_t delta) {
  for (uint8_t i = 0; i < nPendentes; i++) {
    if (pendentes[i].tempo < HORA_MINIMA_VALIDA) pendentes[i].tempo += delta;
  }
  if (temUltimo && ultimo.tempo < HORA_MINIMA_VALIDA) ultimo.tempo += delta;
}

bool horaValida() { return time(nullptr) >= static_cast<time_t>(HORA_MINIMA_VALIDA); }

uint32_t segundosDoDiaLocal() {
  const int64_t local = static_cast<int64_t>(time(nullptr)) + config.fuso_min * 60;
  return static_cast<uint32_t>(((local % 86400) + 86400) % 86400);
}

}  // namespace jdb
