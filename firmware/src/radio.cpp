// JOÃO-DE-BARRO - rádio LoRa (opcional; o código do rádio é o da base comum, comum/firmware/ComumRadio).
//
// A cada leitura: liga o rádio, manda a leitura (a mesma mensagem de 16 bytes do ecossistema),
// escuta 1,5 s a resposta do Ninho e volta a dormir junto com a placa. Na resposta podem vir:
//   - a hora certa (Pedido::Hora): acerta o relógio se estiver fora;
//   - uma leitura extra antes de uma rega (Pedido::LerAs).
// Os pinos ficam em Ajustes > Rádio LoRa (desligado até a placa ter o rádio).
//
// O número deste sensor no rádio vem do endereço (MAC) da placa: dois sensores nunca têm o mesmo.

#include <Arduino.h>
#include <esp_mac.h>
#include <math.h>
#include <time.h>

#include "Mensagem.h"
#include "RadioLora.h"
#include "pinos.h"
#include "sistema.h"

namespace jdb {

namespace {
RTC_DATA_ATTR uint16_t numeroMensagem = 0;
bool iniciado = false;

uint16_t meuId() {
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  const uint16_t id = static_cast<uint16_t>(((mac[4] << 8) | mac[5]) & 0x7FFF);
  return id ? id : 1;
}

void aoReceber(const uint8_t* m, size_t n) {
  comum::Cabecalho c;
  if (n != comum::TAMANHO_MENSAGEM || !comum::lerCabecalho(m, n, c) || c.tipo != comum::TipoMensagem::Ordem) return;
  const comum::DadosOrdem o = comum::lerOrdem(m);
  if (!comum::ordemValeParaMim(c, o, meuId())) return;
  if (o.pedido == comum::Pedido::Hora) {
    const int64_t agora = static_cast<int64_t>(time(nullptr));
    if (!horaValida() || llabs(static_cast<int64_t>(o.hora) - agora) > 60) acertarRelogio(static_cast<int64_t>(o.hora));
  } else if (o.pedido == comum::Pedido::LerAs) {
    pedirLeituraAs(o.hora);
    Serial.printf("[lora] o Ninho pediu uma leitura as %lu\n", static_cast<unsigned long>(o.hora));
  }
}

bool iniciar() {
  if (iniciado) return comum::loraLigado();
  iniciado = true;
  comum::PinosLora p;  // pinos de include/pinos.h (docs/hardware.md); desligado até a placa ter o rádio
  p.ligado = false;
  p.sck = PINO_LORA_SCK;
  p.mosi = PINO_LORA_MOSI;
  p.miso = PINO_LORA_MISO;
  p.cs = PINO_LORA_CS;
  p.dio1 = PINO_LORA_DIO1;
  p.busy = PINO_LORA_BUSY;
  p.reset = PINO_LORA_RESET;
  return comum::loraIniciar(p);
}
}  // namespace

void radioMandarLeitura(const Leitura& l) {
  if (!iniciar()) return;
  comum::DadosSolo d{};
  d.umidade1_x10 = isnan(l.umidade) ? comum::SEM_VALOR : static_cast<uint16_t>(lroundf(l.umidade * 10));
  d.umidade2_x10 = comum::SEM_VALOR;
  d.bateria_mV = l.bateria_mV;
  d.estado = static_cast<uint8_t>(l.estado);
  d.avisos = l.bateria_mV < 3500 ? 2 : 0;
  uint8_t m[comum::TAMANHO_MENSAGEM];
  comum::montarSolo(m, comum::Cabecalho{comum::TipoMensagem::Solo, meuId(), ++numeroMensagem, 0}, d);
  if (comum::loraEnviar(m, sizeof(m))) comum::loraEscutar(1500, aoReceber);  // a resposta do Ninho vem logo
}

void radioDormir() {
  if (iniciado) comum::loraDormir();
}

uint16_t radioId() { return meuId(); }

}  // namespace jdb
