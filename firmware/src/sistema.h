// JOÃO DE BARRO - estado e configuração compartilhados entre os módulos.
#pragma once

#include <Arduino.h>

#include "Historico.h"
#include "Janelas.h"
#include "Medicao.h"
#include "pinos.h"

namespace jdb {

// Modo bancada (-DJDB_MODO_BANCADA no platformio.ini): para testar na mesa,
// ligado no USB. O Wi-Fi e a página ficam sempre ligados, a placa nunca dorme
// e a bateria não é conferida (sem bateria o pino lê qualquer coisa).
#if defined(JDB_MODO_BANCADA)
constexpr bool MODO_BANCADA = true;
#else
constexpr bool MODO_BANCADA = false;
#endif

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
};

// config.cpp
extern Config config;
void carregarConfig();
bool salvarConfig();

// sensor.cpp
Leitura medir();             // liga o sensor, lê, desliga
uint16_t lerSensorBruto();   // só a tensão do sensor (calibração)
uint16_t lerBateria();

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

// rede.cpp
void iniciarRede(uint32_t duracao_s, const char* motivo);
void atenderRede();          // chamar no loop
bool redeAtiva();
void desligarRede();

}  // namespace jdb
