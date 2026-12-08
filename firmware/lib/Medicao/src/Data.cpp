#include "Data.h"

namespace jdb {

// Algoritmo de dias desde 1970 a partir da data civil (Howard Hinnant).
static int32_t diasDesde1970(int32_t a, uint32_t m, uint32_t d) {
  a -= m <= 2;
  const int32_t era = a / 400;
  const uint32_t yoe = static_cast<uint32_t>(a - era * 400);
  const uint32_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const uint32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<int32_t>(doe) - 719468;
}

uint32_t paraEpoch(const DataHora& d) {
  const int32_t dias = diasDesde1970(d.ano, d.mes, d.dia);
  return static_cast<uint32_t>(dias) * 86400u + d.hora * 3600u + d.minuto * 60u + d.segundo;
}

DataHora deEpoch(uint32_t epoch) {
  const int32_t z = static_cast<int32_t>(epoch / 86400u) + 719468;
  const uint32_t resto = epoch % 86400u;
  const int32_t era = z / 146097;
  const uint32_t doe = static_cast<uint32_t>(z - era * 146097);
  const uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const uint32_t mp = (5 * doy + 2) / 153;
  const uint32_t d = doy - (153 * mp + 2) / 5 + 1;
  const uint32_t m = mp < 10 ? mp + 3 : mp - 9;
  const int32_t a = static_cast<int32_t>(yoe) + era * 400 + (m <= 2);
  DataHora r;
  r.ano = static_cast<uint16_t>(a);
  r.mes = static_cast<uint8_t>(m);
  r.dia = static_cast<uint8_t>(d);
  r.hora = static_cast<uint8_t>(resto / 3600);
  r.minuto = static_cast<uint8_t>(resto / 60 % 60);
  r.segundo = static_cast<uint8_t>(resto % 60);
  return r;
}

bool dataValida(const DataHora& d) {
  static const uint8_t diasMes[12] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (d.ano < 2000 || d.ano > 2099 || d.mes < 1 || d.mes > 12 || d.dia < 1) return false;
  if (d.dia > diasMes[d.mes - 1]) return false;
  if (d.mes == 2 && d.dia == 29 && d.ano % 4 != 0) return false;
  return d.hora < 24 && d.minuto < 60 && d.segundo < 60;
}

}  // namespace jdb
