// JOÃO DE BARRO - conversão entre data/hora do calendário e segundos desde 1970 (UTC).
//
// Usado com o RTC DS3231, que guarda a data em campos (ano, mês, dia...).
#pragma once

#include <stdint.h>

namespace jdb {

struct DataHora {
  uint16_t ano;  // 2000..2099
  uint8_t mes;   // 1..12
  uint8_t dia;   // 1..31
  uint8_t hora, minuto, segundo;
};

uint32_t paraEpoch(const DataHora& d);
DataHora deEpoch(uint32_t epoch);
bool dataValida(const DataHora& d);

}  // namespace jdb
