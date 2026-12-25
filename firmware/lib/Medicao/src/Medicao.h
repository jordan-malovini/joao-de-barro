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

// Corte por bateria fraca. O HT7833 precisa de uns 3,5 V para segurar os 3,3 V nos picos do
// Wi-Fi. Leitura abaixo de 2,5 V não é a bateria: é o divisor que não foi ligado (USB, bancada).
constexpr uint16_t BATERIA_SEM_LEITURA_mV = 2500;
constexpr uint16_t BATERIA_SEM_JANELAS_mV = 3500;  // abaixo disto, sem as janelas de Wi-Fi
constexpr uint16_t BATERIA_SEM_WIFI_mV = 3400;     // abaixo disto, só mede e dorme
bool bateriaPermite(uint16_t mV, uint16_t minimo);

// Leituras que a terra não produz.
//   SemSinal: saída em zero (sensor sem alimentação ou em curto); pareceria 100 %.
//   Solto: caiu de úmido para quase 0 % de repente; é o que uma sonda desligada lê.
enum class FalhaSensor : uint8_t { Nenhuma = 0, SemSinal = 1, Solto = 2 };
constexpr uint16_t SENSOR_SEM_SINAL_mV = 100;
struct VigiaSensor {     // fica na memória do RTC entre uma leitura e outra
  float ultima = -1.0f;  // última umidade boa
  uint32_t quando = 0;   // e quando foi
  bool solto = false;
};
FalhaSensor conferirSensor(VigiaSensor& v, uint16_t mV, float umidade, uint32_t agora);
const char* textoFalha(FalhaSensor f);  // "" se não há falha

// Mediana de n amostras (reordena o vetor). n = 0 devolve 0.
uint16_t mediana(uint16_t* amostras, size_t n);

}  // namespace jdb
