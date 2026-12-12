/**
 * JOÃO DE BARRO - recebe as leituras da placa e grava no Google Drive.
 *
 * Mesmo jeito do Sabiá (tools/drive/Codigo.gs de lá). A placa manda as
 * leituras que ainda não foram (POST com o texto no corpo e ?ponto=Nome no
 * endereço), uma por linha: "2026-12-11;14:30;63.5;1520;3980"
 * (dia; hora local; umidade %; sensor mV; bateria mV).
 *
 * O script grava numa planilha por mês ("JOAO DE BARRO 2026-12") dentro da
 * pasta "JOAO DE BARRO" do Drive de quem publicou, e responde {"ok":true}.
 * A placa só marca as leituras como enviadas depois dessa resposta.
 *
 * Reenviar a mesma leitura não duplica: vale a chave ponto + dia + hora.
 *
 * Como instalar: docs/drive.md.
 */

const PASTA = "JOAO DE BARRO";
const CABECALHO = ["ponto", "dia", "hora", "umidade_pct", "sensor_mV", "bateria_mV"];

function doPost(e) {
  const trava = LockService.getScriptLock();
  try {
    trava.waitLock(20000);
    const ponto = String((e.parameter && e.parameter.ponto) || "Ponto");
    const texto = (e.postData && e.postData.contents) || "";
    const porMes = {};
    texto.split(/\r?\n/).forEach(function (l) {
      const c = l.split(";");
      if (c.length < 5 || !/^\d{4}-\d{2}-\d{2}$/.test(c[0]) || !/^\d{2}:\d{2}$/.test(c[1])) return;
      const mes = c[0].slice(0, 7);
      (porMes[mes] = porMes[mes] || []).push(["'" + ponto, c[0], c[1], Number(c[2]), Number(c[3]), Number(c[4])]);
    });
    let gravadas = 0;
    guardarLimites(ponto, e.parameter || {});
    Object.keys(porMes).forEach(function (mes) {
      const aba = abaDoMes(mes);
      const ja = {};
      const ultima = aba.getLastRow();
      if (ultima > 1) {
        aba.getRange(2, 1, ultima - 1, 3).getDisplayValues().forEach(function (r) { ja[r[0] + "|" + r[1] + "|" + r[2]] = true; });
      }
      const novas = porMes[mes].filter(function (r) {
        const chave = ponto + "|" + r[1] + "|" + r[2];
        if (ja[chave]) return false;
        ja[chave] = true;
        return true;
      });
      if (novas.length) aba.getRange(aba.getLastRow() + 1, 1, novas.length, CABECALHO.length).setValues(novas);
      gravadas += novas.length;
    });
    return responder({ ok: true, linhas: gravadas });
  } catch (erro) {
    return responder({ ok: false, erro: String(erro) });
  } finally {
    trava.releaseLock();
  }
}

// Abrir o endereço no navegador mostra se o script está no ar e já cria a
// pasta "JOAO DE BARRO" e a planilha do mês no Drive (vazias, só com o
// cabeçalho), como o Sabiá faz no primeiro envio.
function doGet() {
  const mes = Utilities.formatDate(new Date(), Session.getScriptTimeZone(), "yyyy-MM");
  const aba = abaDoMes(mes);
  return responder({ ok: true, servico: "JOAO DE BARRO", pasta: PASTA, planilha: aba.getParent().getName(), leituras: Math.max(0, aba.getLastRow() - 1) });
}

// Os limites de cor da página da placa (encharcado, atenção, crítico) ficam
// numa aba "limites" da planilha do mês, uma linha por ponto, para o painel
// pintar as mesmas faixas de cor no gráfico.
function guardarLimites(ponto, p) {
  const v = [Number(p.enc), Number(p.ate), Number(p.cri)];
  if (v.some(function (x) { return !isFinite(x) || x < 0 || x > 100; })) return;
  const mes = Utilities.formatDate(new Date(), Session.getScriptTimeZone(), "yyyy-MM");
  const planilha = abaDoMes(mes).getParent();
  const aba = planilha.getSheetByName("limites") || planilha.insertSheet("limites");
  if (aba.getLastRow() === 0) aba.appendRow(["ponto", "encharcado", "atencao", "critico"]);
  const nomes = aba.getRange(1, 1, aba.getLastRow(), 1).getDisplayValues().map(function (r) { return r[0]; });
  const i = nomes.indexOf(ponto);
  const linha = i >= 0 ? i + 1 : aba.getLastRow() + 1;
  aba.getRange(linha, 1, 1, 4).setValues([["'" + ponto].concat(v)]);
}

function responder(objeto) {
  return ContentService.createTextOutput(JSON.stringify(objeto)).setMimeType(ContentService.MimeType.JSON);
}

function abaDoMes(mes) {
  const nome = "JOAO DE BARRO " + mes;
  const pastas = DriveApp.getFoldersByName(PASTA);
  const pasta = pastas.hasNext() ? pastas.next() : DriveApp.createFolder(PASTA);
  const arquivos = pasta.getFilesByName(nome);
  let planilha;
  if (arquivos.hasNext()) {
    planilha = SpreadsheetApp.open(arquivos.next());
  } else {
    planilha = SpreadsheetApp.create(nome);
    DriveApp.getFileById(planilha.getId()).moveTo(pasta);
  }
  const aba = planilha.getSheets()[0];
  if (aba.getLastRow() === 0) {
    aba.appendRow(CABECALHO);
    aba.setFrozenRows(1);
    aba.getRange("A:C").setNumberFormat("@");  // ponto, dia e hora como texto, para comparar
  }
  return aba;
}
