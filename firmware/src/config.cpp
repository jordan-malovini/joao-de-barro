// JOÃO DE BARRO - configuração guardada na NVS (Preferences).
//
// A struct inteira é gravada como um bloco. Se o tamanho mudar entre versões
// do firmware, volta para os valores padrão.

#include <Preferences.h>

#include "sistema.h"

namespace jdb {

Config config;
Extras extras;

static const char* const ESPACO = "jdb";
static const char* const CHAVE = "config";

static void carregarExtras() {
  Preferences p;
  if (!p.begin(ESPACO, true)) return;
  if (p.isKey("casaNome")) p.getString("casaNome", extras.casa_nome, sizeof(extras.casa_nome));
  if (p.isKey("casaSenha")) p.getString("casaSenha", extras.casa_senha, sizeof(extras.casa_senha));
  if (p.isKey("nuvemUrl")) p.getString("nuvemUrl", extras.nuvem_url, sizeof(extras.nuvem_url));
  extras.ap_sempre = p.getBool("apSempre", true);
  extras.ntp = p.getBool("ntp", true);
  extras.nuvem = p.getBool("nuvem", false);
  extras.nuvem_min = p.getUShort("nuvemMin", 360);
  extras.bancada = p.getBool("bancada", false);
  p.end();
}

bool salvarExtras() {
  Preferences p;
  if (!p.begin(ESPACO, false)) return false;
  p.putString("casaNome", extras.casa_nome);
  p.putString("casaSenha", extras.casa_senha);
  p.putString("nuvemUrl", extras.nuvem_url);
  p.putBool("apSempre", extras.ap_sempre);
  p.putBool("ntp", extras.ntp);
  p.putBool("nuvem", extras.nuvem);
  p.putBool("bancada", extras.bancada);
  const bool ok = p.putUShort("nuvemMin", extras.nuvem_min) == sizeof(uint16_t);
  p.end();
  return ok;
}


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
  carregarExtras();
}

bool salvarConfig() {
  Preferences p;
  if (!p.begin(ESPACO, false)) return false;
  const bool ok = p.putBytes(CHAVE, &config, sizeof(config)) == sizeof(config);
  p.end();
  return ok;
}

}  // namespace jdb
