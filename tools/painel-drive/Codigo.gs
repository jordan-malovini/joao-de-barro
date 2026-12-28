/**
 * JOÃO DE BARRO - painel na web, lendo as planilhas da pasta "JOAO DE BARRO".
 *
 * É um projeto do Apps Script SEPARADO do que recebe os dados
 * (tools/drive/Codigo.gs). Implantar com acesso "Somente eu".
 * Só lê as planilhas, não muda nada nelas. Como instalar: README.md.
 */

const PASTA = "JOAO DE BARRO";

function doGet() {
  const dados = lerDados();
  if (dados.leituras.length === 0) return semDados(dados.temPasta);
  const texto = JSON.stringify(dados).replace(/</g, "\\u003c");
  const pagina = HtmlService.createHtmlOutputFromFile("Painel").getContent()
    .replace("__DADOS__", function () { return texto; });
  return HtmlService.createHtmlOutput(pagina)
    .setTitle("Painel João de Barro")
    .addMetaTag("viewport", "width=device-width, initial-scale=1");
}

// A placa manda as leituras para o OUTRO script (tools/drive/Codigo.gs).
// Se o endereço deste painel foi colado na placa por engano, ela mostra isto.
function doPost() {
  return ContentService.createTextOutput(JSON.stringify({ ok: false, erro: "endereco do painel: use o do script que recebe" }))
    .setMimeType(ContentService.MimeType.JSON);
}

function semDados(temPasta) {
  const passos = [
    temPasta ? "A pasta " + PASTA + " existe, mas ainda não chegou nenhuma leitura."
             : "Ainda não existe a pasta " + PASTA + " neste Drive. Ela é criada sozinha pelo script que recebe os dados.",
    "1. O script que recebe (tools/drive/Codigo.gs) precisa estar publicado como App da Web, com acesso \"Qualquer pessoa\", nesta mesma conta do Google.",
    "2. Abra o endereço dele no navegador: deve aparecer {\"ok\":true,...} e a pasta " + PASTA + " aparece no Drive.",
    "3. Na página do João de Barro, em Ajustes > Registro e nuvem, cole o endereço DESSE script (não o deste painel), ligue \"Enviar ao Google Drive\" e salve.",
    "4. Com a placa no Wi-Fi da casa, toque em \"Enviar agora\" e depois atualize esta página.",
  ];
  const html = "<div style='font:16px system-ui,sans-serif;max-width:640px;margin:32px auto;padding:0 16px;color:#1B2A22;line-height:1.5'>" +
    "<h2 style='color:#2F6B4F;margin:0 0 12px'>JOÃO DE BARRO</h2>" + passos.map(function (t) { return "<p>" + t + "</p>"; }).join("") + "</div>";
  return HtmlService.createHtmlOutput(html).setTitle("Painel João de Barro").addMetaTag("viewport", "width=device-width, initial-scale=1");
}

// leituras: [ponto, "AAAA-MM-DD", "HH:MM", umidade, bateria_mV]
function lerDados() {
  const r = { leituras: [], limites: {}, temPasta: false };
  const pastas = DriveApp.getFoldersByName(PASTA);
  if (!pastas.hasNext()) return r;
  r.temPasta = true;
  const arquivos = pastas.next().getFilesByType(MimeType.GOOGLE_SHEETS);
  while (arquivos.hasNext()) {
    const arquivo = arquivos.next();
    if (arquivo.getName().indexOf("JOAO DE BARRO ") !== 0) continue;
    const planilha = SpreadsheetApp.open(arquivo);
    lerLimites(planilha, arquivo.getName(), r);
    planilha.getSheets()[0].getDataRange().getDisplayValues().forEach(function (l) {
      if (!/^\d{4}-\d{2}-\d{2}$/.test(l[1])) return;  // cabeçalho
      r.leituras.push([String(l[0]).replace(/^'/, ""), l[1], l[2], Number(String(l[3]).replace(",", ".")), Number(l[5])]);
    });
  }
  Object.keys(r.limites).forEach(function (p) { r.limites[p] = r.limites[p].v; });
  r.leituras.sort(function (a, b) { return (a[1] + a[2]) < (b[1] + b[2]) ? -1 : 1; });
  return r;
}

// Limites de cor de cada ponto; vale o da planilha mais nova.
function lerLimites(planilha, nome, r) {
  // Script só do João-de-Barro: aba "limites" na planilha do mês. Script do sítio: planilha "JOAO DE BARRO limites".
  const aba = / limites$/.test(nome) ? planilha.getSheets()[0] : planilha.getSheetByName("limites");
  if (!aba || aba.getLastRow() < 2) return;
  aba.getRange(2, 1, aba.getLastRow() - 1, 4).getValues().forEach(function (l) {
    const ponto = String(l[0]).replace(/^'/, "");
    const v = [Number(l[1]), Number(l[2]), Number(l[3])];
    if (!ponto || v.some(function (x) { return !isFinite(x); })) return;
    if (!r.limites[ponto] || r.limites[ponto].nome < nome) r.limites[ponto] = { nome: nome, v: v };
  });
}
