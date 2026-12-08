// JOÃO DE BARRO - relógio: RTC DS3231 e acerto da hora pelo celular.
//
// O ESP conta a hora sozinho no deep sleep, mas o oscilador interno erra
// alguns minutos por dia e a hora some se a bateria for desligada. O DS3231
// tem pilha própria (CR2032) e erra poucos segundos por mês.
//
// Para não gastar, o DS3231 só recebe energia (pino PINO_LIGA_RTC) durante a
// leitura ou a gravação; no resto do tempo ele roda na pilha. A hora fica em
// UTC no DS3231. Sem o módulo ligado, tudo continua funcionando com a hora
// do celular.
//
// Atenção ao módulo ZS-042 (o mais comum): ele tenta carregar a pilha. Com
// CR2032 (não recarregável), tire o resistor de 200 Ω perto do diodo, ou use
// uma LIR2032.

#include <Wire.h>
#include <sys/time.h>
#include <time.h>

#include "Data.h"
#include "pinos.h"
#include "sistema.h"

namespace jdb {

static constexpr uint8_t END_DS3231 = 0x68;
static constexpr uint8_t REG_STATUS = 0x0F;
static constexpr uint8_t BIT_OSF = 0x80;  // oscilador parou: hora não confiável

static uint8_t deBcd(uint8_t v) { return static_cast<uint8_t>((v >> 4) * 10 + (v & 0x0F)); }
static uint8_t paraBcd(uint8_t v) { return static_cast<uint8_t>(((v / 10) << 4) | (v % 10)); }

static void ligarRtc() {
  pinMode(PINO_LIGA_RTC, OUTPUT);
  digitalWrite(PINO_LIGA_RTC, HIGH);
  delay(3);
  Wire.begin(PINO_SDA, PINO_SCL, 100000);
}

static void desligarRtc() {
  Wire.end();
  digitalWrite(PINO_LIGA_RTC, LOW);
  pinMode(PINO_LIGA_RTC, INPUT);
  pinMode(PINO_SDA, INPUT);  // sem corrente pelos resistores de pull-up do módulo
  pinMode(PINO_SCL, INPUT);
}

static bool lerRegistros(uint8_t inicio, uint8_t* dados, uint8_t n) {
  Wire.beginTransmission(END_DS3231);
  Wire.write(inicio);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(END_DS3231, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) dados[i] = static_cast<uint8_t>(Wire.read());
  return true;
}

static bool lerRtc(uint32_t& epoch) {
  ligarRtc();
  uint8_t r[7];
  uint8_t status = 0;
  bool ok = lerRegistros(0x00, r, 7) && lerRegistros(REG_STATUS, &status, 1);
  desligarRtc();
  if (!ok || (status & BIT_OSF)) return false;
  DataHora d;
  d.segundo = deBcd(r[0] & 0x7F);
  d.minuto = deBcd(r[1] & 0x7F);
  d.hora = deBcd(r[2] & 0x3F);  // modo 24 h
  d.dia = deBcd(r[4] & 0x3F);
  d.mes = deBcd(r[5] & 0x1F);
  d.ano = static_cast<uint16_t>(2000 + deBcd(r[6]));
  if (!dataValida(d)) return false;
  epoch = paraEpoch(d);
  return epoch >= HORA_MINIMA_VALIDA;
}

static bool gravarRtc(uint32_t epoch) {
  const DataHora d = deEpoch(epoch);
  ligarRtc();
  Wire.beginTransmission(END_DS3231);
  Wire.write(0x00);
  Wire.write(paraBcd(d.segundo));
  Wire.write(paraBcd(d.minuto));
  Wire.write(paraBcd(d.hora));  // bit 6 = 0: modo 24 h
  Wire.write(1);                // dia da semana (não usado)
  Wire.write(paraBcd(d.dia));
  Wire.write(paraBcd(d.mes));
  Wire.write(paraBcd(static_cast<uint8_t>(d.ano - 2000)));
  bool ok = Wire.endTransmission() == 0;
  if (ok) {
    // limpa o aviso de "oscilador parou"
    uint8_t status = 0;
    if (lerRegistros(REG_STATUS, &status, 1)) {
      Wire.beginTransmission(END_DS3231);
      Wire.write(REG_STATUS);
      Wire.write(status & ~BIT_OSF);
      ok = Wire.endTransmission() == 0;
    }
  }
  desligarRtc();
  return ok;
}

// Acerta o relógio do ESP se a diferença passar do limiar (segundos).
static void aplicarHora(int64_t novo, int64_t limiar) {
  const int64_t antigo = time(nullptr);
  const int64_t delta = novo - antigo;
  if (delta <= limiar && delta >= -limiar) return;
  if (antigo < HORA_MINIMA_VALIDA) {
    // primeira vez com hora real: as leituras feitas antes ganham hora
    descarregarPendentes();
    if (Historico* h = abrirHistorico()) h->corrigirHora(delta);
    corrigirHoraPendentes(delta);
  }
  struct timeval tv{static_cast<time_t>(novo), 0};
  settimeofday(&tv, nullptr);
  relogioAcertado(delta);
}

bool sincronizarComRtc() {
  uint32_t epoch = 0;
  if (!lerRtc(epoch)) return false;
  aplicarHora(epoch, 2);
  return true;
}

bool acertarRelogio(int64_t agora) {
  if (agora < HORA_MINIMA_VALIDA || agora > 0xFFFFFFFFLL) return false;
  aplicarHora(agora, 60);
  return gravarRtc(static_cast<uint32_t>(agora));
}

}  // namespace jdb
