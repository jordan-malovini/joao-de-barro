#include "Acordar.h"

namespace jdb {

static void ordenar(LeiturasExtras& x) {
  for (uint8_t i = 1; i < MAX_EXTRAS; i++)
    for (uint8_t j = i; j > 0; j--) {
      const uint32_t a = x.em[j - 1], b = x.em[j];
      if (b && (!a || b < a)) { x.em[j - 1] = b; x.em[j] = a; }
    }
}

void anotarExtra(LeiturasExtras& x, uint32_t quando, uint32_t agora) {
  if (quando <= agora || quando > agora + 2UL * 86400UL) return;
  for (uint32_t e : x.em)
    if (e && (e > quando ? e - quando : quando - e) < 300) return;
  uint8_t lugar = MAX_EXTRAS;
  for (uint8_t i = 0; i < MAX_EXTRAS; i++) if (!x.em[i]) { lugar = i; break; }
  if (lugar == MAX_EXTRAS) {  // cheio: troca o mais tarde, se o novo for antes
    if (quando >= x.em[MAX_EXTRAS - 1]) return;
    lugar = MAX_EXTRAS - 1;
  }
  x.em[lugar] = quando;
  ordenar(x);
}

bool vencerExtras(LeiturasExtras& x, uint32_t agora) {
  bool havia = false;
  for (uint32_t& e : x.em) if (e && e <= agora + 30) { e = 0; havia = true; }  // 30 s de folga do relógio
  if (havia) ordenar(x);
  return havia;
}

uint32_t proximoAcordar(const LeiturasExtras& x, uint32_t proximaLeitura) {
  return x.em[0] && x.em[0] < proximaLeitura ? x.em[0] : proximaLeitura;
}

}  // namespace jdb
