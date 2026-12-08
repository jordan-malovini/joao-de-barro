// JOÃO DE BARRO - lógica de medição, sem dependência do hardware.
//
// Tudo aqui roda igual no ESP32 e no computador (pio test -e native).
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace jdb {

// Calibração do sensor capacitivo: tensão no solo seco ao ar e no solo
// saturado. No capacitivo, quanto mais seco, maior a tensão.
struct Calibracao {
  uint16_t seco_mV;
  uint16_t molhado_mV;
};

// Converte a tensão do sensor em umidade relativa de 0 a 100 %.
// 0 % = solo seco ao ar, 100 % = solo saturado (não é umidade volumétrica).
float umidadePercentual(uint16_t mV, const Calibracao& cal);

// Limites entre os estados, em % da escala acima.
//   umidade > encharcado          -> Encharcado
//   atencao <= umidade <= encharcado -> Ideal
//   critico <= umidade < atencao  -> Atencao
//   umidade < critico             -> Critico
struct Limites {
  float encharcado;
  float atencao;
  float critico;
};

enum class Estado : uint8_t { Encharcado, Ideal, Atencao, Critico };

Estado classificar(float umidade, const Limites& lim);
const char* nomeEstado(Estado e);   // "encharcado", "ideal", ...
bool limitesValidos(const Limites& lim);

// Bateria Li-ion 18650, tensão em repouso.
enum class NivelBateria : uint8_t { Boa, Media, Fraca };
NivelBateria nivelBateria(uint16_t mV);
const char* nomeNivelBateria(NivelBateria n);  // "boa", "media", "fraca"

// Mediana de n amostras (reordena o vetor). n = 0 devolve 0.
uint16_t mediana(uint16_t* amostras, size_t n);

}  // namespace jdb
