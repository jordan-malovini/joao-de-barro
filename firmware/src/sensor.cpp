// JOÃO DE BARRO - leitura do sensor capacitivo e da bateria.
//
// O sensor só recebe energia durante a leitura: liga, espera estabilizar,
// tira 16 amostras, usa a mediana e desliga. Assim ele não gasta nada
// enquanto o ESP dorme.

#include <time.h>

#include "pinos.h"
#include "sistema.h"

namespace jdb {

static constexpr uint32_t ESPERA_SENSOR_MS = 200;
static constexpr size_t AMOSTRAS = 16;

static uint16_t lerMediana(uint8_t pino) {
  uint16_t a[AMOSTRAS];
  for (size_t i = 0; i < AMOSTRAS; i++) {
    a[i] = static_cast<uint16_t>(analogReadMilliVolts(pino));
    delay(2);
  }
  return mediana(a, AMOSTRAS);
}

uint16_t lerSensorBruto() {
  pinMode(PINO_LIGA_SENSOR, OUTPUT);
  digitalWrite(PINO_LIGA_SENSOR, HIGH);
  delay(ESPERA_SENSOR_MS);
  const uint16_t mV = lerMediana(PINO_SENSOR);
  digitalWrite(PINO_LIGA_SENSOR, LOW);
  pinMode(PINO_LIGA_SENSOR, INPUT);  // solto durante o sono
  return mV;
}

uint16_t lerBateria() {
  return static_cast<uint16_t>(lerMediana(PINO_BATERIA) * DIVISOR_BATERIA);
}

Leitura medir() {
  analogSetAttenuation(ADC_11db);
  Leitura l{};
  l.tempo = static_cast<uint32_t>(time(nullptr));
  l.bruto_mV = lerSensorBruto();
  l.bateria_mV = lerBateria();
  l.umidade = umidadePercentual(l.bruto_mV, config.cal);
  l.estado = classificar(l.umidade, config.lim);
  return l;
}

}  // namespace jdb
