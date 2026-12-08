#include "Medicao.h"

namespace jdb {

float umidadePercentual(uint16_t mV, const Calibracao& cal) {
  const float seco = cal.seco_mV;
  const float molhado = cal.molhado_mV;
  if (seco == molhado) return 0.0f;  // calibração inválida
  float u = (seco - static_cast<float>(mV)) / (seco - molhado) * 100.0f;
  if (u < 0.0f) u = 0.0f;
  if (u > 100.0f) u = 100.0f;
  return u;
}

Estado classificar(float umidade, const Limites& lim) {
  if (umidade > lim.encharcado) return Estado::Encharcado;
  if (umidade >= lim.atencao) return Estado::Ideal;
  if (umidade >= lim.critico) return Estado::Atencao;
  return Estado::Critico;
}

const char* nomeEstado(Estado e) {
  switch (e) {
    case Estado::Encharcado: return "encharcado";
    case Estado::Ideal: return "ideal";
    case Estado::Atencao: return "atencao";
    case Estado::Critico: return "critico";
  }
  return "ideal";
}

bool limitesValidos(const Limites& lim) {
  return lim.critico >= 0.0f && lim.critico < lim.atencao &&
         lim.atencao < lim.encharcado && lim.encharcado <= 100.0f;
}

NivelBateria nivelBateria(uint16_t mV) {
  if (mV >= 3750) return NivelBateria::Boa;
  if (mV >= 3500) return NivelBateria::Media;
  return NivelBateria::Fraca;
}

const char* nomeNivelBateria(NivelBateria n) {
  switch (n) {
    case NivelBateria::Boa: return "boa";
    case NivelBateria::Media: return "media";
    case NivelBateria::Fraca: return "fraca";
  }
  return "fraca";
}

uint16_t mediana(uint16_t* v, size_t n) {
  if (n == 0) return 0;
  // ordenação por inserção: n é pequeno (16 amostras)
  for (size_t i = 1; i < n; i++) {
    uint16_t x = v[i];
    size_t j = i;
    while (j > 0 && v[j - 1] > x) {
      v[j] = v[j - 1];
      j--;
    }
    v[j] = x;
  }
  if (n % 2) return v[n / 2];
  return static_cast<uint16_t>((static_cast<uint32_t>(v[n / 2 - 1]) + v[n / 2]) / 2);
}

}  // namespace jdb
