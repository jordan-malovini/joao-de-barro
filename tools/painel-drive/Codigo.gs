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
  if (dados.leituras.length === 0) {
    return HtmlService.createHtmlOutput("Nenhum dado encontrado na pasta " + PASTA + " deste Drive.");
  }
  const texto = JSON.stringify(dados).replace(/</g, "\\u003c");
  const pagina = HtmlService.createHtmlOutputFromFile("Painel").getContent()
    .replace("__DADOS__", function () { return texto; });
  return HtmlService.createHtmlOutput(pagina)
    .setTitle("Painel João de Barro")
    .addMetaTag("viewport", "width=device-width, initial-scale=1");
}

// leituras: [ponto, "AAAA-MM-DD", "HH:MM", umidade, bateria_mV]
function lerDados() {
  const r = { leituras: [] };
  const pastas = DriveApp.getFoldersByName(PASTA);
  if (!pastas.hasNext()) return r;
  const arquivos = pastas.next().getFilesByType(MimeType.GOOGLE_SHEETS);
  while (arquivos.hasNext()) {
    const arquivo = arquivos.next();
    if (arquivo.getName().indexOf("JOAO DE BARRO ") !== 0) continue;
    SpreadsheetApp.open(arquivo).getSheets()[0].getDataRange().getDisplayValues().forEach(function (l) {
      if (!/^\d{4}-\d{2}-\d{2}$/.test(l[1])) return;  // cabeçalho
      r.leituras.push([String(l[0]).replace(/^'/, ""), l[1], l[2], Number(String(l[3]).replace(",", ".")), Number(l[5])]);
    });
  }
  r.leituras.sort(function (a, b) { return (a[1] + a[2]) < (b[1] + b[2]) ? -1 : 1; });
  return r;
}
