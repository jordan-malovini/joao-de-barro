// JOÃO-DE-BARRO - rádio: manda cada leitura ao Ninho sem precisar do Wi-Fi da casa.
//
// A mensagem é a mesma de 16 bytes do ecossistema e vai por dois caminhos:
//   - ESP-NOW (o próprio rádio Wi-Fi da placa, sem peça extra, alcance de dezenas de metros);
//   - LoRa (opcional, quilômetros), se a placa tiver o rádio e ele estiver ligado em Ajustes.
// Na resposta do Ninho podem vir:
//   - a hora certa (Pedido::Hora): acerta o relógio se estiver fora;
//   - uma leitura extra antes de uma rega (Pedido::LerAs).
//
// O Ninho ouve no canal do Wi-Fi em que ele está (o do roteador), que o sensor não sabe.
// Acordado só para ler, o sensor manda canal por canal até o Ninho responder; o canal que
// respondeu fica na memória do RTC e é tentado primeiro na próxima vez.
//
// O número deste sensor no rádio vem do endereço (MAC) da placa: dois sensores nunca têm o mesmo.

#include <Arduino.h>
#include <WiFi.h>
#include <esp_mac.h>
#include <esp_now.h>
#include <esp_random.h>
#include <esp_wifi.h>
#include <math.h>
#include <time.h>

#include "Mensagem.h"
#include "RadioLora.h"
#include "RadioPerto.h"
#include "pinos.h"
#include "sistema.h"

namespace jdb {

namespace {
RTC_DATA_ATTR uint16_t numeroMensagem = 0;
RTC_DATA_ATTR uint8_t canalBom = 0;  // onde o Ninho respondeu da última vez (0 = não sabe)
bool iniciado = false;

constexpr uint32_t ESPERA_RESPOSTA_MS = 120;  // por canal
constexpr uint32_t ESPERA_RESTO_MS = 250;     // depois da hora vem o pedido de leitura
constexpr uint8_t ULTIMO_CANAL = 13;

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
    Serial.printf("[radio] o Ninho pediu uma leitura as %lu\n", static_cast<unsigned long>(o.hora));
  }
}

// ---------------------------------------------------------------- ESP-NOW

// O ESP-NOW entrega na tarefa do Wi-Fi: só copia o que é para este sensor; o resto é depois.
uint8_t chegada[4][comum::TAMANHO_MENSAGEM];
volatile uint8_t quantas = 0;
uint16_t idNaEscuta = 0;

void aoReceberPerto(const esp_now_recv_info_t*, const uint8_t* dados, int n) {
  if (n != static_cast<int>(comum::TAMANHO_MENSAGEM) || quantas >= 4) return;
  comum::Cabecalho c;
  if (!comum::lerCabecalho(dados, n, c) || c.tipo != comum::TipoMensagem::Ordem) return;
  if (!comum::ordemValeParaMim(c, comum::lerOrdem(dados), idNaEscuta)) return;
  // O Ninho repete cada ordem 3 vezes, iguais: guarda uma de cada.
  if (quantas && memcmp(chegada[quantas - 1], dados, n) == 0) return;
  memcpy(chegada[quantas], dados, n);
  quantas = quantas + 1;
}

bool esperarResposta(uint32_t ms) {
  const uint32_t inicio = millis();
  while (!quantas && millis() - inicio < ms) delay(5);
  if (!quantas) return false;
  delay(ESPERA_RESTO_MS);
  return true;
}

void mandarPerto(const uint8_t* m, size_t n) {
  // Com a rede ligada (página aberta, janela, bancada) o canal é o dela: não troca.
  const bool redeLigada = WiFi.getMode() != WIFI_MODE_NULL;
  if (!redeLigada) {
    WiFi.persistent(false);
    if (!WiFi.mode(WIFI_STA)) return;
  }
  quantas = 0;
  idNaEscuta = meuId();
  if (esp_now_init() == ESP_OK) {
    esp_now_register_recv_cb(aoReceberPerto);
    if (redeLigada) {
      if (comum::pertoEnviar(m, n)) esperarResposta(ESPERA_RESPOSTA_MS);
    } else {
      const uint8_t primeiro = canalBom;
      canalBom = 0;
      for (uint8_t i = 0; i <= ULTIMO_CANAL; i++) {
        const uint8_t canal = i == 0 ? primeiro : i;
        if (!canal || (i && canal == primeiro)) continue;
        if (esp_wifi_set_channel(canal, WIFI_SECOND_CHAN_NONE) != ESP_OK) continue;
        if (comum::pertoEnviar(m, n) && esperarResposta(ESPERA_RESPOSTA_MS)) {
          canalBom = canal;
          break;
        }
      }
    }
    esp_now_deinit();
  }
  if (!redeLigada) WiFi.mode(WIFI_OFF);
  for (uint8_t i = 0; i < quantas; i++) aoReceber(chegada[i], comum::TAMANHO_MENSAGEM);
  quantas = 0;
}

// ---------------------------------------------------------------- LoRa

bool iniciarLora() {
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
  comum::DadosSolo d{};
  // Leitura com defeito vai sem a umidade, para ninguém regar (ou deixar de regar) por ela.
  d.umidade1_x10 = isnan(l.umidade) || l.falha != FalhaSensor::Nenhuma
                       ? comum::SEM_VALOR
                       : static_cast<uint16_t>(lroundf(l.umidade * 10));
  d.umidade2_x10 = comum::SEM_VALOR;
  d.bateria_mV = l.bateria_mV;
  d.estado = static_cast<uint8_t>(l.estado);
  d.avisos = (bateriaPermite(l.bateria_mV, BATERIA_SEM_JANELAS_mV) ? 0 : 2) |
             (l.falha != FalhaSensor::Nenhuma ? 4 : 0);
  uint8_t m[comum::TAMANHO_MENSAGEM];
  // Depois de desligar, começa num número qualquer: senão o Ninho acharia a leitura repetida.
  if (!numeroMensagem) numeroMensagem = static_cast<uint16_t>(esp_random());
  comum::montarSolo(m, comum::Cabecalho{comum::TipoMensagem::Solo, meuId(), ++numeroMensagem, 0}, d);
  mandarPerto(m, sizeof(m));
  // Pelos dois caminhos vai a mesma mensagem (mesmo número): o Ninho conta uma vez só.
  if (iniciarLora() && comum::loraEnviar(m, sizeof(m))) comum::loraEscutar(1500, aoReceber);
}

void radioDormir() {
  if (iniciado) comum::loraDormir();
}

uint16_t radioId() { return meuId(); }

}  // namespace jdb
