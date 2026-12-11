// JOÃO DE BARRO - faixas de horário em que o Wi-Fi fica ligado (por exemplo
// das 7h00 às 9h00). A página mostra "das HH:MM às HH:MM"; aqui a faixa é
// guardada como início + duração.
//
// Os horários são locais, em minutos desde a meia-noite. Uma janela pode
// passar da meia-noite (das 22h às 6h). Duração 0 = janela desligada.
#pragma once

#include <stdint.h>

namespace jdb {

constexpr int MAX_JANELAS = 3;
constexpr uint32_t SEG_DIA = 86400;
constexpr uint32_t NENHUMA = 0xFFFFFFFFu;

struct Janela {
  uint16_t inicio_min;   // 0..1439
  uint16_t duracao_min;  // 0 = desligada, máximo 1439 (quase o dia todo)
};

bool janelaValida(const Janela& j);

// Segundos que faltam para a janela atual terminar; 0 se fora de todas.
// Se duas janelas se sobrepõem, vale a que termina mais tarde.
uint32_t segundosRestantesNaJanela(const Janela* janelas, int n, uint32_t segDoDia);

// Segundos até o início da próxima janela; NENHUMA se não há janela ligada.
// Dentro de uma janela, devolve o início da próxima (não a atual).
uint32_t segundosAteProximaJanela(const Janela* janelas, int n, uint32_t segDoDia);

}  // namespace jdb
