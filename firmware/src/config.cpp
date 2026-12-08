// JOÃO DE BARRO - configuração guardada na NVS (Preferences).
//
// A struct inteira é gravada como um bloco. Se o tamanho mudar entre versões
// do firmware, volta para os valores padrão.

#include <Preferences.h>

#include "sistema.h"

namespace jdb {

Config config;

static const char* const ESPACO = "jdb";
static const char* const CHAVE = "config";

void carregarConfig() {
  Preferences p;
  if (!p.begin(ESPACO, true)) return;  // primeira vez: ainda não existe
  if (p.getBytesLength(CHAVE) == sizeof(Config)) {
    Config lida;
    p.getBytes(CHAVE, &lida, sizeof(lida));
    lida.nome[sizeof(lida.nome) - 1] = 0;
    lida.cultura[sizeof(lida.cultura) - 1] = 0;
    lida.senha_wifi[sizeof(lida.senha_wifi) - 1] = 0;
    lida.senha_ajustes[sizeof(lida.senha_ajustes) - 1] = 0;
    if (limitesValidos(lida.lim) && lida.intervalo_min >= 5) config = lida;
  }
  p.end();
}

bool salvarConfig() {
  Preferences p;
  if (!p.begin(ESPACO, false)) return false;
  const bool ok = p.putBytes(CHAVE, &config, sizeof(config)) == sizeof(config);
  p.end();
  return ok;
}

}  // namespace jdb
