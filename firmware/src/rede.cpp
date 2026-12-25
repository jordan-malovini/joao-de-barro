// JOÃO DE BARRO - rede Wi-Fi própria e página local.
//
// O ESP cria a rede "JoaoDeBarro-<nome>" e responde a qualquer endereço com a
// página (portal cativo): o celular abre a página sozinho ao conectar.
//
// Wi-Fi da casa (opcional, em Ajustes > Rede): enquanto a rede está ligada, o
// ESP também entra no Wi-Fi da casa, como o Sabiá. A página abre no computador
// por http://joaodebarro-<número>.local (ou pelo IP), sem trocar de rede; o número
// é o mesmo do rádio, para dois sensores não se confundirem no Ninho. A rede
// própria continua ligada junto, de reserva (é ela que o celular usa no campo).
// Se o Wi-Fi da casa não responder, tenta de novo a cada minuto. Com
// "rede própria sempre ligada" desligado, ela sai 1 min depois de conectar na
// casa e volta se a casa cair. Conectado na casa, acerta a hora pela internet
// (se ligado) e envia o histórico ao Google Drive no intervalo (nuvem.cpp).
//
// A rede desliga quando:
//  - passou o tempo pedido (ímã/botão: config.tempo_ap_min; janela: até o
//    fim dela) e não há celular conectado; cada pedido da página renova o
//    prazo por config.tempo_ap_min (os que o Ninho faz sozinho, não);
//  - ou, passado esse tempo, 30 min sem nenhum pedido com celular conectado.
// Dentro de uma faixa de horário ela fica ligada até o fim da faixa.
// No modo bancada (Ajustes > Leituras e Wi-Fi) ela nunca desliga sozinha.
//
// Endereços (todos em JSON, menos a página e o CSV):
//   GET  /                     página (embutida, ver embutir_pagina.py)
//   GET  /api/estado           última leitura, estado, bateria, limites
//   GET  /api/historico?dias=7 pontos [tempo, umidade x10]
//        /api/historico?desde=s&ate=s  (segundos desde 1970)
//   GET  /historico.csv        todo o histórico
//   POST /api/hora             {"agora": s, "fuso_min": -180}  (o celular manda; sem o token
//                              só acerta quem está sem hora ou com menos de 15 min de desvio)
//   POST /api/ler              mede agora
//   POST /api/entrar           {"senha": "..."} -> {"token": "..."}
//                              O token fica gravado na placa e vale até a
//                              senha mudar: o celular guarda e não pede de novo.
//   GET  /api/config           (token) configuração
//   POST /api/config           (token) altera a configuração
//   POST /api/calibrar         (token) {"ponto": "seco"|"molhado"}
//   POST /api/limpar           (token) apaga o histórico
//   POST /api/atualizar        (token) novo firmware (app .bin, multipart); reinicia
//   POST /api/nuvem            (token) envia ao Google Drive agora
//   POST /api/reiniciar        (token) reinicia a placa
// O token vai no cabeçalho X-Token.

#include <ArduinoJson.h>
#include <Preferences.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_random.h>
#include <time.h>

#include "MarcaFirmware.h"
#include "RadioLora.h"
#include "Texto.h"
#include "pagina_gz.h"
#include "pinos.h"
#include "sistema.h"

namespace jdb {

static constexpr uint32_t SEM_PEDIDOS_MAX_MS = 30u * 60u * 1000u;

static WebServer servidor(80);
static DNSServer dns;
static bool ativa = false;
static uint32_t fimMs = 0;
static uint32_t ultimoPedidoMs = 0;
static char token[17] = "";  // sessão dos ajustes, gravada na NVS

static const char* const TIPO_JSON = "application/json";
static char nomeNaRede[24] = "joaodebarro";  // http://joaodebarro-<número>.local

static bool casaConectada = false;
static uint32_t ultimaTentativaMs = 0, conectadaDesdeMs = 0, semCasaDesdeMs = 0;
static bool reconfigurar = false, apLigado = false, horaFeita = false;
static bool pedidoNuvem = false, reiniciar = false;
static char ssidAp[33] = "";

static void montarNomeNaRede() {
  snprintf(nomeNaRede, sizeof(nomeNaRede), "joaodebarro-%u", radioId());
}

static void conectarCasa() {
  casaConectada = false;
  ultimaTentativaMs = semCasaDesdeMs = millis();
  if (!extras.casa_nome[0]) return;
  WiFi.begin(extras.casa_nome, extras.casa_senha);
  Serial.printf("[rede] entrando no Wi-Fi da casa \"%s\"\n", extras.casa_nome);
}

static void ligarAp() {
  if (apLigado) return;
  WiFi.mode(extras.casa_nome[0] ? WIFI_AP_STA : WIFI_AP);
  apLigado = WiFi.softAP(ssidAp, config.senha_wifi);
  if (apLigado) dns.start(53, "*", WiFi.softAPIP());
}

static void desligarAp() {
  if (!apLigado) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apLigado = false;
}

static void preencherCasa(JsonObject o) {
  o["nome"] = extras.casa_nome;
  o["conectada"] = casaConectada;
  if (casaConectada) {
    o["ip"] = WiFi.localIP().toString();
    o["endereco"] = String("http://") + nomeNaRede + ".local";
  }
}

// Cada pedido de quem usa a página renova o prazo. Os que o Ninho faz sozinho (com o
// cabeçalho X-Ninho) não contam: senão o sensor nunca desligaria o Wi-Fi.
static void renovar() {
  if (servidor.hasHeader("X-Ninho")) return;
  ultimoPedidoMs = millis();
  const uint32_t novoFim = ultimoPedidoMs + config.tempo_ap_min * 60000u;
  if (static_cast<int32_t>(novoFim - fimMs) > 0) fimMs = novoFim;
}

static void responderJson(int codigo, const JsonDocument& doc) {
  String saida;
  serializeJson(doc, saida);
  servidor.send(codigo, TIPO_JSON, saida);
}

static void erro(int codigo, const char* mensagem) {
  JsonDocument doc;
  doc["erro"] = mensagem;
  responderJson(codigo, doc);
}

static bool lerCorpo(JsonDocument& doc) {
  if (deserializeJson(doc, servidor.arg("plain"))) {
    erro(400, "JSON invalido");
    return false;
  }
  return true;
}

static void carregarSessao() {
  Preferences p;
  if (p.begin("jdb", true)) {
    if (p.isKey("sessao")) p.getString("sessao", token, sizeof(token));
    p.end();
  }
}

// Gera um token novo e grava. Os celulares com o token antigo pedem a senha.
static void novaSessao() {
  snprintf(token, sizeof(token), "%08lx%08lx", static_cast<unsigned long>(esp_random()),
           static_cast<unsigned long>(esp_random()));
  Preferences p;
  if (p.begin("jdb", false)) {
    p.putString("sessao", token);
    p.end();
  }
}

static bool temSessao() { return token[0] && servidor.header("X-Token") == token; }

static bool autorizado() {
  if (temSessao()) return true;
  erro(401, "entre com a senha");
  return false;
}

static void tratarPagina() {
  renovar();
  servidor.sendHeader("Content-Encoding", "gzip");
  servidor.sendHeader("Cache-Control", "no-cache");
  servidor.send_P(200, "text/html; charset=utf-8", reinterpret_cast<const char*>(PAGINA_GZ),
                  PAGINA_GZ_TAMANHO);
}

// Portal cativo: Android, iPhone e Windows testam estes endereços.
static void redirecionar() {
  // Quem está na rede própria vai para 192.168.4.1; no Wi-Fi da casa, para "/".
  const bool pelaCasa = casaConectada && servidor.client().localIP() == WiFi.localIP();
  servidor.sendHeader("Location", pelaCasa ? "/" : "http://192.168.4.1/", true);
  servidor.send(302, "text/plain", "");
}

static void preencherLeitura(JsonObject o, const Leitura& l) {
  o["tempo"] = l.tempo;
  o["umidade"] = roundf(l.umidade * 10.0f) / 10.0f;
  o["estado"] = nomeEstado(l.estado);
  o["bruto_mV"] = l.bruto_mV;
  o["bateria_mV"] = l.bateria_mV;
  o["bateria"] = nomeNivelBateria(nivelBateria(l.bateria_mV));
  if (l.falha != FalhaSensor::Nenhuma) o["falha"] = textoFalha(l.falha);
}

static void tratarEstado() {
  renovar();
  JsonDocument doc;
  doc["nome"] = config.nome;
  doc["cultura"] = config.cultura;
  doc["profundidade_cm"] = config.profundidade_cm;
  doc["agora"] = static_cast<uint32_t>(time(nullptr));
  doc["hora_valida"] = horaValida();
  doc["intervalo_min"] = config.intervalo_min;
  doc["proxima_extra"] = proximaLeituraExtra();  // leitura pedida pelo Ninho (0 = nenhuma)
  doc["bancada"] = extras.bancada;
  doc["radio_id"] = radioId();
  doc["versao"] = __DATE__ " " __TIME__;
  const int32_t resta = static_cast<int32_t>(fimMs - millis());
  doc["desliga_em_s"] = extras.bancada || resta < 0 ? 0u : static_cast<uint32_t>(resta) / 1000u;
  JsonObject lim = doc["limites"].to<JsonObject>();
  lim["encharcado"] = config.lim.encharcado;
  lim["atencao"] = config.lim.atencao;
  lim["critico"] = config.lim.critico;
  Leitura l;
  if (ultimaLeitura(l)) preencherLeitura(doc["leitura"].to<JsonObject>(), l);
  preencherCasa(doc["casa"].to<JsonObject>());
  doc["ap_nome"] = ssidAp;
  doc["ap_ligado"] = apLigado;
  JsonObject nv = doc["nuvem"].to<JsonObject>();
  nv["ligada"] = extras.nuvem;
  nv["ultimo"] = nuvemUltimoEnvio();
  nv["erro"] = nuvemErro();
  nv["pendentes"] = nuvemPendentes();
  nv["sem_hora"] = nuvemSemHora();
  nv["resultado"] = nuvemResultado();
  nv["resultado_em"] = nuvemResultadoEm();
  if (Historico* h = abrirHistorico()) {
    doc["registros"] = h->quantidade();
    doc["capacidade"] = h->capacidade();
  }
  responderJson(200, doc);
}

static void tratarHistorico() {
  renovar();
  descarregarPendentes();
  Historico* h = abrirHistorico();
  if (!h) return erro(500, "historico indisponivel");
  uint32_t dias = servidor.hasArg("dias") ? servidor.arg("dias").toInt() : 7;
  if (dias < 1 || dias > 60) dias = 7;
  uint32_t agora = static_cast<uint32_t>(time(nullptr));
  uint32_t desde = agora > dias * 86400u ? agora - dias * 86400u : 0;
  if (servidor.hasArg("desde")) desde = strtoul(servidor.arg("desde").c_str(), nullptr, 10);
  if (servidor.hasArg("ate")) agora = strtoul(servidor.arg("ate").c_str(), nullptr, 10);

  servidor.setContentLength(CONTENT_LENGTH_UNKNOWN);
  servidor.send(200, TIPO_JSON, "");
  servidor.sendContent("{\"pontos\":[");
  String bloco;
  bool primeiro = true;
  Registro r;
  for (uint32_t i = 0; i < h->quantidade(); i++) {
    if (!h->ler(i, r) || r.tempo < desde || r.tempo > agora) continue;
    if (!primeiro) bloco += ',';
    primeiro = false;
    bloco += '[';
    bloco += r.tempo;
    bloco += ',';
    bloco += r.umidade_x10;
    bloco += ']';
    if (bloco.length() > 1024) {
      servidor.sendContent(bloco);
      bloco = "";
    }
  }
  bloco += "]}";
  servidor.sendContent(bloco);
  servidor.sendContent("");
}

static void tratarCsv() {
  renovar();
  descarregarPendentes();
  Historico* h = abrirHistorico();
  if (!h) return erro(500, "historico indisponivel");
  servidor.sendHeader("Content-Disposition", "attachment; filename=\"joao-de-barro.csv\"");
  servidor.setContentLength(CONTENT_LENGTH_UNKNOWN);
  servidor.send(200, "text/csv; charset=utf-8", "");
  servidor.sendContent("data_hora_local;umidade_pct;sensor_mV;bateria_mV\n");
  String bloco;
  Registro r;
  char linha[64];
  for (uint32_t i = 0; i < h->quantidade(); i++) {
    if (!h->ler(i, r)) continue;
    char quando[24] = "sem hora";
    if (r.tempo >= HORA_MINIMA_VALIDA) {
      const time_t local = static_cast<time_t>(r.tempo) + config.fuso_min * 60;
      struct tm t;
      gmtime_r(&local, &t);
      strftime(quando, sizeof(quando), "%d/%m/%Y %H:%M", &t);
    }
    // vírgula decimal: abre direto no Excel em português
    snprintf(linha, sizeof(linha), "%s;%u,%u;%u;%u\n", quando, r.umidade_x10 / 10,
             r.umidade_x10 % 10, r.bruto_mV, r.bateria_mV);
    bloco += linha;
    if (bloco.length() > 1024) {
      servidor.sendContent(bloco);
      bloco = "";
    }
  }
  servidor.sendContent(bloco);
  servidor.sendContent("");
}

static void tratarHora() {
  renovar();
  JsonDocument doc;
  if (!lerCorpo(doc)) return;
  const int64_t novo = doc["agora"] | 0LL;
  if (novo < HORA_MINIMA_VALIDA) return erro(400, "hora invalida");
  // Sem senha só acerta quem está sem hora ou tem um desvio pequeno (o Ninho faz isso
  // sozinho); o fuso, só quem está sem hora.
  const bool semHora = !horaValida(), dono = temSessao();
  const int64_t desvio = novo - static_cast<int64_t>(time(nullptr));
  if (!dono && !semHora && (desvio > 900 || desvio < -900)) return erro(403, "entre com a senha para mudar a hora");
  if ((dono || semHora) && doc["fuso_min"].is<int>()) {
    const int fuso = doc["fuso_min"];
    if (fuso >= -720 && fuso <= 840 && fuso != config.fuso_min) {
      config.fuso_min = fuso;
      salvarConfig();
    }
  }
  acertarRelogio(novo);
  JsonDocument resp;
  resp["ok"] = true;
  responderJson(200, resp);
}

static void tratarLer() {
  renovar();
  const Leitura l = medirAgora();
  JsonDocument doc;
  preencherLeitura(doc["leitura"].to<JsonObject>(), l);
  responderJson(200, doc);
}

static void tratarEntrar() {
  renovar();
  JsonDocument doc;
  if (!lerCorpo(doc)) return;
  const char* senha = doc["senha"] | "";
  if (strcmp(senha, config.senha_ajustes) != 0) {
    delay(800);  // atrapalha quem tenta adivinhar
    return erro(403, "senha errada");
  }
  if (!token[0]) novaSessao();
  JsonDocument resp;
  resp["token"] = token;
  responderJson(200, resp);
}

static void tratarConfigGet() {
  renovar();
  if (!autorizado()) return;
  JsonDocument doc;
  doc["nome"] = config.nome;
  comum::loraLerConfig(doc.as<JsonObject>());  // pinos do rádio LoRa (gravados à parte, base comum)
  doc["cultura"] = config.cultura;
  doc["profundidade_cm"] = config.profundidade_cm;
  doc["seco_mV"] = config.cal.seco_mV;
  doc["molhado_mV"] = config.cal.molhado_mV;
  doc["encharcado"] = config.lim.encharcado;
  doc["atencao"] = config.lim.atencao;
  doc["critico"] = config.lim.critico;
  doc["intervalo_min"] = config.intervalo_min;
  doc["tempo_ap_min"] = config.tempo_ap_min;
  doc["fuso_min"] = config.fuso_min;
  doc["bancada"] = extras.bancada;
  // As senhas (casa e rede própria) nunca saem da placa.
  doc["casa_nome"] = extras.casa_nome;
  doc["ap_nome"] = ssidAp;
  doc["ap_sempre"] = extras.ap_sempre;
  doc["ntp"] = extras.ntp;
  doc["nuvem"] = extras.nuvem;
  doc["nuvem_url"] = extras.nuvem_url;
  doc["nuvem_min"] = extras.nuvem_min;
  JsonArray js = doc["janelas"].to<JsonArray>();
  for (const Janela& j : config.janelas) {
    JsonObject o = js.add<JsonObject>();
    o["inicio_min"] = j.inicio_min;
    o["duracao_min"] = j.duracao_min;
  }
  responderJson(200, doc);
}

static void copiarTexto(char* destino, size_t tamanho, JsonVariantConst v) {
  if (!v.is<const char*>()) return;
  strlcpy(destino, v.as<const char*>(), tamanho);
}

static void tratarConfigPost() {
  renovar();
  if (!autorizado()) return;
  JsonDocument doc;
  if (!lerCorpo(doc)) return;
  Config nova = config;
  copiarTexto(nova.nome, sizeof(nova.nome), doc["nome"]);
  copiarTexto(nova.cultura, sizeof(nova.cultura), doc["cultura"]);
  nova.profundidade_cm = doc["profundidade_cm"] | nova.profundidade_cm;
  nova.cal.seco_mV = doc["seco_mV"] | nova.cal.seco_mV;
  nova.cal.molhado_mV = doc["molhado_mV"] | nova.cal.molhado_mV;
  nova.lim.encharcado = doc["encharcado"] | nova.lim.encharcado;
  nova.lim.atencao = doc["atencao"] | nova.lim.atencao;
  nova.lim.critico = doc["critico"] | nova.lim.critico;
  nova.intervalo_min = doc["intervalo_min"] | nova.intervalo_min;
  nova.tempo_ap_min = doc["tempo_ap_min"] | nova.tempo_ap_min;
  if (doc["fuso_min"].is<int>()) {
    const int fuso = doc["fuso_min"];
    if (fuso >= -720 && fuso <= 840) nova.fuso_min = fuso;
  }
  if (doc["janelas"].is<JsonArrayConst>()) {
    JsonArrayConst js = doc["janelas"];
    for (int i = 0; i < MAX_JANELAS; i++) {
      nova.janelas[i] = Janela{0, 0};
      if (i < static_cast<int>(js.size())) {
        nova.janelas[i].inicio_min = js[i]["inicio_min"] | 0;
        nova.janelas[i].duracao_min = js[i]["duracao_min"] | 0;
      }
    }
  }
  const bool senhaNova = doc["senha_ajustes"].is<const char*>() &&
                         strlen(doc["senha_ajustes"]) >= 4 &&
                         strcmp(doc["senha_ajustes"], config.senha_ajustes) != 0;
  if (senhaNova)
    copiarTexto(nova.senha_ajustes, sizeof(nova.senha_ajustes), doc["senha_ajustes"]);
  if (doc["senha_wifi"].is<const char*>() && strlen(doc["senha_wifi"]) >= 8)
    copiarTexto(nova.senha_wifi, sizeof(nova.senha_wifi), doc["senha_wifi"]);

  if (!limitesValidos(nova.lim)) return erro(400, "limites fora de ordem");
  if (nova.cal.seco_mV <= nova.cal.molhado_mV)
    return erro(400, "a tensao do solo seco deve ser maior que a do molhado");
  if (nova.intervalo_min < 5 || nova.intervalo_min > 240)
    return erro(400, "intervalo entre 5 e 240 min");
  if (nova.tempo_ap_min < 1 || nova.tempo_ap_min > 60)
    return erro(400, "tempo do Wi-Fi entre 1 e 60 min");

  // Rede, hora e nuvem (Extras). Senha vazia mantém a gravada.
  Extras ex = extras;
  if (doc["casa_nome"].is<const char*>()) {
    const char* nome = doc["casa_nome"];
    if (strlen(nome) >= sizeof(ex.casa_nome)) return erro(400, "nome da rede muito longo");
    const bool mesmoNome = strcmp(nome, ex.casa_nome) == 0;
    strlcpy(ex.casa_nome, nome, sizeof(ex.casa_nome));
    const char* senhaCasa = doc["casa_senha"] | "";
    if (strlen(senhaCasa) >= sizeof(ex.casa_senha)) return erro(400, "senha da casa muito longa");
    if (senhaCasa[0] || !mesmoNome) strlcpy(ex.casa_senha, senhaCasa, sizeof(ex.casa_senha));
    if (!ex.casa_nome[0]) ex.casa_senha[0] = 0;
  }
  ex.ap_sempre = doc["ap_sempre"] | ex.ap_sempre;
  ex.ntp = doc["ntp"] | ex.ntp;
  ex.bancada = doc["bancada"] | ex.bancada;
  ex.nuvem = doc["nuvem"] | ex.nuvem;
  copiarTexto(ex.nuvem_url, sizeof(ex.nuvem_url), doc["nuvem_url"]);
  ex.nuvem_min = doc["nuvem_min"] | ex.nuvem_min;
  if (ex.nuvem && strncmp(ex.nuvem_url, "https://", 8) != 0)
    return erro(400, "informe o endereco do Apps Script (https://...)");
  if (ex.nuvem_min < 6 || ex.nuvem_min > 10080)
    return erro(400, "envio a cada 0,1 a 168 horas");
  const bool mudouRede = strcmp(ex.casa_nome, extras.casa_nome) != 0 ||
                         strcmp(ex.casa_senha, extras.casa_senha) != 0 ||
                         ex.ap_sempre != extras.ap_sempre;
  // O rádio LoRa grava à parte: só depois de tudo o resto ter passado.
  if (const char* e = comum::loraAplicarConfig(doc.as<JsonVariantConst>())) return erro(400, e);  // vale ao reiniciar
  if (nova.cal.seco_mV != config.cal.seco_mV || nova.cal.molhado_mV != config.cal.molhado_mV) esquecerSensor();

  config = nova;
  extras = ex;
  if (!salvarConfig() || !salvarExtras()) return erro(500, "nao gravou");
  if (mudouRede) reconfigurar = true;  // troca depois de responder
  JsonDocument resp;
  resp["ok"] = true;
  if (senhaNova) {
    novaSessao();  // os outros celulares precisam da senha nova
    resp["token"] = token;
  }
  responderJson(200, resp);
}

static void tratarNuvem() {
  renovar();
  if (!autorizado()) return;
  if (!extras.nuvem) return erro(400, "ligue o envio ao Drive e salve antes");
  if (!casaConectada) return erro(400, "sem Wi-Fi da casa");
  pedidoNuvem = true;  // envia no loop, depois de responder
  JsonDocument resp;
  resp["ok"] = true;
  responderJson(200, resp);
}

// POST /api/acordar {em: [segundos desde 1970, ...]}: o Ninho pede leituras antes das regas
static void tratarAcordar() {
  renovar();
  if (!autorizado()) return;
  JsonDocument doc;
  if (deserializeJson(doc, servidor.arg("plain"))) return erro(400, "JSON invalido");
  for (JsonVariantConst v : doc["em"].as<JsonArrayConst>()) pedirLeituraAs(v.as<uint32_t>());
  JsonDocument resp;
  resp["ok"] = true;
  resp["proxima_extra"] = proximaLeituraExtra();
  responderJson(200, resp);
}

static void tratarReiniciar() {
  renovar();
  if (!autorizado()) return;
  JsonDocument resp;
  resp["ok"] = true;
  responderJson(200, resp);
  reiniciar = true;
}

static void tratarCalibrar() {
  renovar();
  if (!autorizado()) return;
  JsonDocument doc;
  if (!lerCorpo(doc)) return;
  const char* ponto = doc["ponto"] | "";
  const uint16_t mV = lerSensorBruto();
  if (strcmp(ponto, "seco") == 0) {
    config.cal.seco_mV = mV;
  } else if (strcmp(ponto, "molhado") == 0) {
    config.cal.molhado_mV = mV;
  } else {
    return erro(400, "ponto deve ser seco ou molhado");
  }
  salvarConfig();
  esquecerSensor();  // a escala mudou: não compara a próxima leitura com a de antes
  JsonDocument resp;
  resp["mV"] = mV;
  resp["seco_mV"] = config.cal.seco_mV;
  resp["molhado_mV"] = config.cal.molhado_mV;
  resp["aviso"] = config.cal.seco_mV <= config.cal.molhado_mV
                      ? "seco deve ser maior que molhado: refaca a calibracao"
                      : "";
  responderJson(200, resp);
}

static void tratarLimpar() {
  renovar();
  if (!autorizado()) return;
  descarregarPendentes();
  Historico* h = abrirHistorico();
  if (!h || !h->limpar()) return erro(500, "nao apagou");
  JsonDocument resp;
  resp["ok"] = true;
  responderJson(200, resp);
}

// Gravar pelo Wi-Fi: a página manda o joao-de-barro-esp32c6-app.bin. Ele vai
// para a outra partição de app; só depois de conferido o ESP passa a usar a
// nova versão. Se der errado no meio, a versão atual continua.
static String erroAtualizacao;
static bool firmwareRecebido = false;
// A marca que este firmware leva dentro: recusa o arquivo de outro módulo do ecossistema.
static const char MARCA[] __attribute__((used)) = "fw-ecossistema:joaodebarro;";
static comum::LeitorDeMarca leitorDeMarca(MARCA);

static void receberFirmware() {
  HTTPUpload& up = servidor.upload();
  if (up.status == UPLOAD_FILE_START) {
    erroAtualizacao = "";
    firmwareRecebido = false;
    leitorDeMarca.reiniciar();
    if (!temSessao()) {
      erroAtualizacao = "entre com a senha";
      return;
    }
    Serial.printf("[atualizar] recebendo %s\n", up.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) erroAtualizacao = "sem espaco para o firmware";
    return;
  }
  if (erroAtualizacao.length()) return;
  if (up.status == UPLOAD_FILE_WRITE) {
    // O app tem a marca E9 no início e a descrição do app (32 54 CD AB) no
    // byte 32. O arquivo "completo" começa pelo bootloader e não tem.
    if (up.totalSize == 0 &&
        (up.currentSize < 36 || up.buf[0] != 0xE9 || up.buf[32] != 0x32 || up.buf[33] != 0x54 ||
         up.buf[34] != 0xCD || up.buf[35] != 0xAB)) {
      erroAtualizacao = "arquivo errado: use o joao-de-barro-esp32c6-app.bin";
      Update.abort();
      return;
    }
    leitorDeMarca.alimentar(up.buf, up.currentSize);
    if (leitorDeMarca.outro()[0]) {
      erroAtualizacao = String("esse arquivo e do ") + leitorDeMarca.outro() + ": use o joao-de-barro-esp32c6-app.bin";
      Update.abort();
      return;
    }
    if (Update.write(up.buf, up.currentSize) != up.currentSize) {
      erroAtualizacao = "falha ao gravar";
      Update.abort();
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (!Update.end(true)) {
      erroAtualizacao = "arquivo incompleto ou corrompido";
    } else {
      firmwareRecebido = true;
      Serial.printf("[atualizar] %u bytes gravados\n", up.totalSize);
    }
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    erroAtualizacao = "envio interrompido";
  }
}

static void tratarAtualizar() {
  if (!autorizado()) return;  // sem isto, um POST vazio reiniciava a placa
  const bool gravou = firmwareRecebido && !erroAtualizacao.length();
  firmwareRecebido = false;
  if (!gravou) return erro(400, erroAtualizacao.length() ? erroAtualizacao.c_str() : "nenhum arquivo recebido");
  JsonDocument resp;
  resp["ok"] = true;
  responderJson(200, resp);
  descarregarPendentes();
  delay(500);
  ESP.restart();
}

// Sem acentos e no máximo 32 letras, senão a rede própria não sobe.
static void montarNomeAp() { comum::nomeDaRede(ssidAp, sizeof(ssidAp), "JoaoDeBarro", config.nome); }

void iniciarRede(uint32_t duracao_s, const char* motivo) {
  descarregarPendentes();
  setCpuFrequencyMhz(160);
  montarNomeAp();
  montarNomeNaRede();
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);  // as tentativas são feitas em atenderRede
  WiFi.setHostname(nomeNaRede);
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  apLigado = false;
  horaFeita = false;
  ligarAp();
  conectarCasa();

  static bool rotas = false;
  if (!rotas) {
    rotas = true;
    const char* cabecalhos[] = {"X-Token", "X-Ninho"};
    servidor.collectHeaders(cabecalhos, 2);
    carregarSessao();
    servidor.on("/", HTTP_GET, tratarPagina);
    servidor.on("/api/estado", HTTP_GET, tratarEstado);
    servidor.on("/api/historico", HTTP_GET, tratarHistorico);
    servidor.on("/historico.csv", HTTP_GET, tratarCsv);
    servidor.on("/api/hora", HTTP_POST, tratarHora);
    servidor.on("/api/ler", HTTP_POST, tratarLer);
    servidor.on("/api/entrar", HTTP_POST, tratarEntrar);
    servidor.on("/api/config", HTTP_GET, tratarConfigGet);
    servidor.on("/api/config", HTTP_POST, tratarConfigPost);
    servidor.on("/api/calibrar", HTTP_POST, tratarCalibrar);
    servidor.on("/api/nuvem", HTTP_POST, tratarNuvem);
    servidor.on("/api/reiniciar", HTTP_POST, tratarReiniciar);
    servidor.on("/api/acordar", HTTP_POST, tratarAcordar);
    servidor.on("/api/limpar", HTTP_POST, tratarLimpar);
    servidor.on("/api/atualizar", HTTP_POST, tratarAtualizar, receberFirmware);
    servidor.onNotFound(redirecionar);  // portal cativo
  }
  servidor.begin();

  ativa = true;
  ultimoPedidoMs = millis();
  fimMs = millis() + duracao_s * 1000u;
  if (PINO_LED >= 0) digitalWrite(PINO_LED, LED_LIGA_EM_BAIXO ? LOW : HIGH);
  if (extras.bancada)
    Serial.printf("[rede] %s ligada sempre (%s) - senha %s - http://%s/\n", ssidAp, motivo,
                  config.senha_wifi, WiFi.softAPIP().toString().c_str());
  else
    Serial.printf("[rede] %s ligada por %u s (%s)\n", ssidAp, duracao_s, motivo);
}

static void cuidarDaCasa() {
  if (reconfigurar) {
    reconfigurar = false;
    delay(300);  // deixa a resposta sair
    MDNS.end();
    WiFi.disconnect(false);
    casaConectada = false;
    apLigado = false;  // religa com o modo certo (só AP ou AP + casa)
    ligarAp();
    conectarCasa();
    return;
  }
  if (!extras.casa_nome[0]) return;
  const bool agora = WiFi.status() == WL_CONNECTED;
  if (agora && !casaConectada) {
    conectadaDesdeMs = millis();
    MDNS.end();
    if (MDNS.begin(nomeNaRede)) MDNS.addService("http", "tcp", 80);
    Serial.printf("[rede] Wi-Fi da casa conectado: http://%s ou http://%s.local\n",
                  WiFi.localIP().toString().c_str(), nomeNaRede);
  }
  if (!agora && casaConectada) {
    MDNS.end();
    ultimaTentativaMs = semCasaDesdeMs = millis();
  }
  casaConectada = agora;

  if (agora) {
    if (!horaFeita && extras.ntp) {
      horaFeita = true;
      Serial.printf("[rede] hora pela internet: %s\n", acertarPelaInternet() ? "ok" : "falhou");
    }
    if (pedidoNuvem || nuvemNaHora()) {
      pedidoNuvem = false;
      nuvemEnviar();
    }
    // Sem "sempre ligada", a rede própria sai 1 min depois de conectar na casa.
    if (apLigado && !extras.ap_sempre && millis() - conectadaDesdeMs > 60000u) desligarAp();
    return;
  }
  // A casa caiu: a rede própria volta depois de 20 s, para não ficar sem acesso.
  if (!apLigado && millis() - semCasaDesdeMs > 20000u) ligarAp();
  // Procurar a rede atrapalha quem está na rede própria: tenta só a cada minuto.
  if (millis() - ultimaTentativaMs > (apLigado ? 60000u : 10000u)) {
    ultimaTentativaMs = millis();
    WiFi.reconnect();
  }
}

// Hora pela internet (NTP), sem depender do relógio do sistema: um pacote
// UDP para pool.ntp.org. A hora vai para o relógio do ESP e para o DS3231.
bool acertarPelaInternet() {
  IPAddress ip;
  if (!WiFi.hostByName("pool.ntp.org", ip)) return false;
  WiFiUDP udp;
  if (!udp.begin(2390)) return false;
  uint8_t pacote[48] = {0};
  pacote[0] = 0x1B;  // cliente, versão 3
  udp.beginPacket(ip, 123);
  udp.write(pacote, sizeof(pacote));
  udp.endPacket();
  const uint32_t inicio = millis();
  bool ok = false;
  while (millis() - inicio < 3000) {
    if (udp.parsePacket() >= 48) {
      udp.read(pacote, sizeof(pacote));
      const uint32_t ntp = (uint32_t(pacote[40]) << 24) | (uint32_t(pacote[41]) << 16) |
                           (uint32_t(pacote[42]) << 8) | pacote[43];
      if (ntp > 2208988800UL) ok = acertarRelogio(static_cast<int64_t>(ntp - 2208988800UL));
      break;
    }
    delay(10);
  }
  udp.stop();
  return ok;
}

// Envio no campo: entra só no Wi-Fi da casa, sem rede própria nem página.
bool conectarSoCasa(uint32_t espera_ms) {
  if (!extras.casa_nome[0]) return false;
  setCpuFrequencyMhz(160);
  montarNomeNaRede();
  WiFi.persistent(false);
  WiFi.setHostname(nomeNaRede);
  WiFi.mode(WIFI_STA);
  WiFi.begin(extras.casa_nome, extras.casa_senha);
  const uint32_t inicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < espera_ms) delay(100);
  return WiFi.status() == WL_CONNECTED;
}

void desligarSoCasa() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

void atenderRede() {
  if (!ativa) return;
  dns.processNextRequest();
  servidor.handleClient();
  cuidarDaCasa();
  if (reiniciar) {
    delay(300);
    descarregarPendentes();
    ESP.restart();
  }
  if (extras.bancada) return;  // na bancada a rede fica sempre ligada
  const uint32_t agora = millis();
  const bool tempoAcabou = static_cast<int32_t>(agora - fimMs) >= 0;
  const bool semCelular = WiFi.softAPgetStationNum() == 0;
  const bool esquecido = agora - ultimoPedidoMs > SEM_PEDIDOS_MAX_MS;
  // "esquecido" só conta depois do tempo pedido: dentro de uma faixa de
  // horário a rede fica ligada até o fim, mesmo sem ninguém usar.
  if (tempoAcabou && (semCelular || esquecido)) desligarRede();
}

bool redeAtiva() { return ativa; }

void desligarRede() {
  if (!ativa) return;
  ativa = false;
  servidor.stop();
  dns.stop();
  MDNS.end();
  casaConectada = false;
  apLigado = false;
  WiFi.disconnect(true);
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  if (PINO_LED >= 0) digitalWrite(PINO_LED, LED_LIGA_EM_BAIXO ? HIGH : LOW);
  Serial.println("[rede] desligada");
}

}  // namespace jdb
