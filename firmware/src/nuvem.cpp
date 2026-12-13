// JOÃO DE BARRO - envio do histórico ao Google Drive (igual ao Sabiá).
//
// Manda as leituras ainda não enviadas para um Google Apps Script
// (tools/drive/Codigo.gs), que grava numa planilha por mês. Uma leitura só
// conta como enviada depois de o script responder {"ok":true}; enquanto não
// responde, o envio é tentado de novo na próxima vez.
//
// O histórico na placa não é apagado depois do envio: ele é circular (a
// leitura nova ocupa o lugar da mais antiga, ~60 dias lendo a cada 30 min),
// então a memória nunca lota, e os gráficos da página continuam com o mês.
// O que o envio garante é que nada se perde quando a leitura antiga sai.
//
// Quando envia:
//  - com a rede ligada e o Wi-Fi da casa conectado (rede.cpp chama);
//  - no campo, ao acordar, se passou o intervalo: entra só no Wi-Fi da casa,
//    envia e volta a dormir (main.cpp).

#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>

#include "sistema.h"

namespace jdb {

static constexpr uint32_t LINHAS_POR_ENVIO = 300;
static constexpr uint32_t ENVIOS_POR_VEZ = 12;   // até 3600 leituras de uma vez
static constexpr uint16_t ESPERA_DRIVE_MS = 45000;  // o Apps Script pode demorar

// Sobrevive ao deep sleep: não tenta de novo a cada acordada se falhou.
RTC_DATA_ATTR static uint32_t ultimaTentativa = 0;
static char ultimoErro[96] = "";
// O que aconteceu na última tentativa, dê certo ou não, para a página mostrar.
static char ultimoResultado[112] = "nenhuma tentativa desde que ligou";
static uint32_t ultimoResultadoEm = 0;

static void anotar(const char* texto) {
  strlcpy(ultimoResultado, texto, sizeof(ultimoResultado));
  ultimoResultadoEm = static_cast<uint32_t>(time(nullptr));
  Serial.printf("[nuvem] %s\n", texto);
}

static uint32_t lerU32(const char* chave) {
  Preferences p;
  uint32_t v = 0;
  if (p.begin("jdb", true)) {
    v = p.getULong(chave, 0);
    p.end();
  }
  return v;
}

static void gravarU32(const char* chave, uint32_t v) {
  Preferences p;
  if (p.begin("jdb", false)) {
    p.putULong(chave, v);
    p.end();
  }
}

uint32_t nuvemEnviadoAte() { return lerU32("nuvemAte"); }
uint32_t nuvemUltimoEnvio() { return lerU32("nuvemOk"); }
const char* nuvemErro() { return ultimoErro; }
const char* nuvemResultado() { return ultimoResultado; }
uint32_t nuvemResultadoEm() { return ultimoResultadoEm; }

bool nuvemNaHora() {
  if (!extras.nuvem || strncmp(extras.nuvem_url, "https://", 8) != 0 || !horaValida()) return false;
  const uint32_t agora = static_cast<uint32_t>(time(nullptr));
  return ultimaTentativa == 0 || agora < ultimaTentativa ||
         agora - ultimaTentativa >= extras.nuvem_min * 60u;
}

uint32_t nuvemSemHora() {
  Historico* h = abrirHistorico();
  if (!h) return 0;
  uint32_t n = 0;
  Registro r;
  for (uint32_t i = 0; i < h->quantidade(); i++) {
    if (h->ler(i, r) && r.tempo < HORA_MINIMA_VALIDA) n++;
  }
  return n;
}

uint32_t nuvemPendentes() {
  Historico* h = abrirHistorico();
  if (!h) return 0;
  const uint32_t ate = nuvemEnviadoAte();
  uint32_t n = 0;
  Registro r;
  for (uint32_t i = 0; i < h->quantidade(); i++) {
    if (h->ler(i, r) && r.tempo >= HORA_MINIMA_VALIDA && r.tempo > ate) n++;
  }
  return n;
}

static String codificar(const char* texto) {
  String s;
  for (const char* c = texto; *c; c++) {
    if (isalnum(static_cast<unsigned char>(*c)) || *c == '-' || *c == '_' || *c == '.') {
      s += *c;
    } else {
      char hex[4];
      snprintf(hex, sizeof(hex), "%%%02X", static_cast<unsigned char>(*c));
      s += hex;
    }
  }
  return s;
}

static bool transmitir(const String& corpo) {
  String destino = String(extras.nuvem_url) + (strchr(extras.nuvem_url, '?') ? "&" : "?") +
                   "ponto=" + codificar(config.nome) + "&modulo=joaodebarro&nome=" + codificar(config.nome) +
                   // limites da página, para o painel pintar as mesmas faixas de cor
                   "&enc=" + String(config.lim.encharcado, 0) + "&ate=" + String(config.lim.atencao, 0) +
                   "&cri=" + String(config.lim.critico, 0);
  String confirmacao, resposta;
  int codigo;
  {
    WiFiClientSecure cliente;
    cliente.setInsecure();  // sem conferir o certificado: o ESP não guarda as autoridades do Google
    HTTPClient http;
    // O redirecionamento é seguido à mão: a biblioteca repetiria no GET o
    // Content-Length do POST, sem corpo, e o Google recusa ou fica esperando.
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    http.setTimeout(ESPERA_DRIVE_MS);
    if (!http.begin(cliente, destino)) {
      snprintf(ultimoErro, sizeof(ultimoErro), "endereco invalido");
      return false;
    }
    http.addHeader("Content-Type", "text/plain; charset=utf-8");
    codigo = http.POST(corpo);
    if (codigo == 302 || codigo == 303) confirmacao = http.getLocation();
    else if (codigo > 0) resposta = http.getString();
    http.end();
  }
  // O Apps Script já gravou; a resposta dele fica em outro endereço.
  if (confirmacao.length() > 0) {
    WiFiClientSecure cliente;
    cliente.setInsecure();
    HTTPClient http;
    http.setTimeout(ESPERA_DRIVE_MS);
    if (!http.begin(cliente, confirmacao)) {
      snprintf(ultimoErro, sizeof(ultimoErro), "endereco de confirmacao invalido");
      return false;
    }
    codigo = http.GET();
    if (codigo > 0) resposta = http.getString();
    http.end();
  }
  if (codigo != 200) {
    snprintf(ultimoErro, sizeof(ultimoErro), "sem resposta do Drive (codigo %d)", codigo);
    return false;
  }
  if (resposta.indexOf("\"ok\":true") < 0) {
    // Mostra o que o script disse, se disse; senão, o endereço não é de um
    // App da Web (ex.: página de login do Google por acesso errado).
    const int i = resposta.indexOf("\"erro\":\"");
    if (i >= 0) {
      const int f = resposta.indexOf('"', i + 8);
      snprintf(ultimoErro, sizeof(ultimoErro), "script: %s", resposta.substring(i + 8, f > 0 ? f : i + 60).c_str());
    } else if (resposta.indexOf("<html") >= 0 || resposta.indexOf("<!DOCTYPE") >= 0) {
      snprintf(ultimoErro, sizeof(ultimoErro), "o endereco abriu uma pagina, nao o script (acesso Qualquer pessoa?)");
    } else {
      snprintf(ultimoErro, sizeof(ultimoErro), "o script nao confirmou o envio");
    }
    return false;
  }
  ultimoErro[0] = 0;
  return true;
}

bool nuvemEnviar() {
  ultimaTentativa = static_cast<uint32_t>(time(nullptr));
  if (!extras.nuvem || !extras.nuvem_url[0]) {
    snprintf(ultimoErro, sizeof(ultimoErro), "envio ao Drive desligado");
    anotar(ultimoErro);
    return false;
  }
  if (WiFi.status() != WL_CONNECTED) {
    snprintf(ultimoErro, sizeof(ultimoErro), "sem Wi-Fi da casa");
    anotar(ultimoErro);
    return false;
  }
  descarregarPendentes();
  Historico* h = abrirHistorico();
  if (!h) {
    snprintf(ultimoErro, sizeof(ultimoErro), "historico indisponivel");
    anotar(ultimoErro);
    return false;
  }
  uint32_t ate = nuvemEnviadoAte();
  uint32_t enviadas = 0;
  for (uint32_t envio = 0; envio < ENVIOS_POR_VEZ; envio++) {
    // Uma linha por leitura, na hora local: "2026-12-11;14:30;63.5;1520;3980"
    String corpo;
    uint32_t maior = ate, n = 0;
    Registro r;
    char linha[48];
    for (uint32_t i = 0; i < h->quantidade() && n < LINHAS_POR_ENVIO; i++) {
      if (!h->ler(i, r) || r.tempo < HORA_MINIMA_VALIDA || r.tempo <= ate) continue;
      const time_t local = static_cast<time_t>(r.tempo) + config.fuso_min * 60;
      struct tm t;
      gmtime_r(&local, &t);
      snprintf(linha, sizeof(linha), "%04d-%02d-%02d;%02d:%02d;%u.%u;%u;%u\n", t.tm_year + 1900,
               t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, r.umidade_x10 / 10,
               r.umidade_x10 % 10, r.bruto_mV, r.bateria_mV);
      corpo += linha;
      if (r.tempo > maior) maior = r.tempo;
      n++;
    }
    if (n == 0) break;
    if (!transmitir(corpo)) {
      char t[112];
      snprintf(t, sizeof(t), "falhou: %s", ultimoErro);
      anotar(t);
      return false;
    }
    ate = maior;
    gravarU32("nuvemAte", ate);
    gravarU32("nuvemOk", static_cast<uint32_t>(time(nullptr)));
    enviadas += n;
  }
  ultimoErro[0] = 0;
  char t[112];
  if (enviadas > 0) {
    snprintf(t, sizeof(t), "%u leituras enviadas", static_cast<unsigned>(enviadas));
  } else {
    const uint32_t semHora = nuvemSemHora();
    if (semHora > 0)
      snprintf(t, sizeof(t), "nada a enviar: %u leituras sem data certa", static_cast<unsigned>(semHora));
    else
      snprintf(t, sizeof(t), "nada a enviar: todas as leituras ja foram");
  }
  anotar(t);
  return true;
}

}  // namespace jdb
