#include "Janelas.h"

namespace jdb {

bool janelaValida(const Janela& j) {
  return j.duracao_min > 0 && j.duracao_min < 1440 && j.inicio_min < 1440;
}

uint32_t segundosRestantesNaJanela(const Janela* janelas, int n, uint32_t segDoDia) {
  segDoDia %= SEG_DIA;
  uint32_t melhor = 0;
  for (int i = 0; i < n; i++) {
    const Janela& j = janelas[i];
    if (!janelaValida(j)) continue;
    const uint32_t inicio = j.inicio_min * 60u;
    const uint32_t dur = j.duracao_min * 60u;
    // quanto tempo desde o início da janela, contando a volta do dia
    const uint32_t desde = (segDoDia + SEG_DIA - inicio) % SEG_DIA;
    if (desde < dur) {
      const uint32_t resta = dur - desde;
      if (resta > melhor) melhor = resta;
    }
  }
  return melhor;
}

uint32_t segundosAteProximaJanela(const Janela* janelas, int n, uint32_t segDoDia) {
  segDoDia %= SEG_DIA;
  uint32_t melhor = NENHUMA;
  for (int i = 0; i < n; i++) {
    const Janela& j = janelas[i];
    if (!janelaValida(j)) continue;
    const uint32_t inicio = j.inicio_min * 60u;
    uint32_t ate = (inicio + SEG_DIA - segDoDia) % SEG_DIA;
    if (ate == 0) ate = SEG_DIA;  // começa agora: a próxima é amanhã
    if (ate < melhor) melhor = ate;
  }
  return melhor;
}

}  // namespace jdb
