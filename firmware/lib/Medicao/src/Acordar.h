// JOÃO-DE-BARRO - leituras extras pedidas pelo Ninho (antes de cada rega).
//
// Além da leitura a cada `intervalo_min` (30 min), o Ninho pode pedir uma leitura num horário
// certo: uns minutos antes de começar um setor que usa este sensor, para o Sabiá Lite decidir a
// rega com a umidade fresca. Guarda até 4 horários (no RTC, sobrevive ao sono).
#pragma once

#include <stdint.h>

namespace jdb {

constexpr uint8_t MAX_EXTRAS = 4;

struct LeiturasExtras {
  uint32_t em[MAX_EXTRAS] = {};  // horários (segundos desde 1970), 0 = vazio, em ordem
};

// Anota um pedido. Ignora o que já passou, o que é para depois de 2 dias e o repetido (5 min).
// Cheio: fica com os mais cedo.
void anotarExtra(LeiturasExtras& x, uint32_t quando, uint32_t agora);

// Há um extra vencido? Tira os vencidos e diz se havia algum.
bool vencerExtras(LeiturasExtras& x, uint32_t agora);

// Quando acordar: a próxima leitura normal ou o primeiro extra, o que vier antes.
uint32_t proximoAcordar(const LeiturasExtras& x, uint32_t proximaLeitura);

}  // namespace jdb
