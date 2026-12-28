// JOÃO DE BARRO - estado e configuração compartilhados entre os módulos.
#pragma once

#include <Arduino.h>

#include "Historico.h"
#include "Janelas.h"
#include "Medicao.h"
#include "pinos.h"

namespace jdb {

constexpr uint32_t CAPACIDADE_HISTORICO = 2880;  // 60 dias a cada 30 min (~34 kB)

struct Config {
  char nome[32] = "Ponto 1";
  char cultura[24] = "Café";
  uint16_t profundidade_cm = 20;
  Calibracao cal{SECO_PADRAO_mV, MOLHADO_PADRAO_mV};  // ajustar com "Solo seco" e "Solo molhado"
  Limites lim{85.0f, 45.0f, 30.0f};    // ponto de partida; ajustar no campo
  uint16_t intervalo_min = 30;         // entre leituras
  Janela janelas[MAX_JANELAS] = {{7 * 60, 30}, {17 * 60, 30}, {0, 0}};
  int16_t fuso_min = -180;             // Brasília; acertado pelo celular
  uint16_t tempo_ap_min = 5;           // Wi-Fi ligado depois do ímã/botão
  char senha_wifi[24] = "joaodebarro"; // rede própria (mínimo 8 caracteres)
  char senha_ajustes[24] = "joao1234"; // tela de Ajustes
};

struct Leitura {
  uint32_t tempo;
  uint16_t bruto_mV;
  uint16_t bateria_mV;
  float umidade;
  Estado estado;
  FalhaSensor falha;  // leitura que a terra não produz (sensor sem sinal, sonda solta)
};

// Ajustes guardados na NVS em chaves próprias, fora da Config: mudar o
// tamanho da Config apagaria os ajustes das placas que já estão em uso.
struct Extras {
  char casa_nome[33] = "";   // Wi-Fi da casa (vazio = não usa)
  char casa_senha[65] = "";
  bool ap_sempre = true;     // rede própria ligada junto com a da casa
  bool ntp = true;           // acertar a hora pela internet
  bool nuvem = false;        // enviar ao Google Drive
  char nuvem_url[192] = "";  // endereço do Apps Script (.../exec)
  uint16_t nuvem_min = 360;  // de quanto em quanto tempo enviar
  bool bancada = false;      // Wi-Fi sempre ligado, sem dormir (teste na mesa; gasta bateria)
};

// config.cpp
extern Config config;
extern Extras extras;
void carregarConfig();
bool salvarConfig();
bool salvarExtras();

// sensor.cpp
Leitura medir();             // liga o sensor, lê, desliga
uint16_t lerSensorBruto();   // só a tensão do sensor (calibração)
uint16_t lerBateria();
FalhaSensor falhaDoSensor();  // da última leitura (fica na memória do RTC)
void esquecerSensor();        // depois de calibrar: a escala mudou, não compara com antes

// registro.cpp: pendentes na RAM do RTC, descarregados no arquivo
void registrar(const Leitura& l);
bool descarregarPendentes();
Historico* abrirHistorico();  // monta o LittleFS e abre o arquivo (ou nullptr)
bool ultimaLeitura(Leitura& l);
void corrigirHoraPendentes(int64_t delta);

// registro.cpp: relógio do sistema
bool horaValida();
uint32_t segundosDoDiaLocal();

// relogio.cpp: RTC DS3231 e acerto da hora
bool sincronizarComRtc();               // lê o DS3231 e acerta o relógio do ESP
bool acertarRelogio(int64_t agora);     // hora vinda do celular; grava no DS3231

// main.cpp
Leitura medirAgora();                 // mede fora do intervalo (botão "Ler agora")
void relogioAcertado(int64_t delta);  // ajusta a próxima leitura
// radio.cpp: ESP-NOW (sem peça extra) e LoRa (opcional), com o código da base comum
void radioMandarLeitura(const Leitura& l);  // manda ao Ninho e escuta a resposta
void radioDormir();
uint16_t radioId();                          // o número deste sensor no rádio (do MAC)
void pedirLeituraAs(uint32_t quando);  // leitura extra pedida pelo Ninho (antes de uma rega)
uint32_t proximaLeituraExtra();        // 0 = nenhuma

// nuvem.cpp: envio do histórico ao Google Drive (tools/drive/Codigo.gs)
bool nuvemNaHora();          // ligado, com endereço, com hora certa e passou o intervalo
bool nuvemEnviar();          // manda o que falta; precisa do Wi-Fi da casa conectado
uint32_t nuvemEnviadoAte();  // tempo da última leitura que o script confirmou
uint32_t nuvemUltimoEnvio(); // quando foi o último envio confirmado
const char* nuvemErro();     // "" se o último deu certo
uint32_t nuvemPendentes();   // leituras com hora que ainda não foram
uint32_t nuvemSemHora();     // leituras guardadas sem data certa (não vão)
const char* nuvemResultado();  // o que houve na última tentativa
uint32_t nuvemResultadoEm();   // quando foi a última tentativa

// rede.cpp
bool conectarSoCasa(uint32_t espera_ms);  // envio no campo, sem rede própria
void desligarSoCasa();
bool acertarPelaInternet();               // NTP; grava no DS3231
void iniciarRede(uint32_t duracao_s, const char* motivo);
void atenderRede();          // chamar no loop
bool redeAtiva();
void desligarRede();

}  // namespace jdb
