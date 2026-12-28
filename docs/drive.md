# Envio das leituras ao Google Drive

Igual ao Sabiá: o João de Barro pode mandar as leituras para uma planilha no Google Drive. Quem recebe é um pequeno programa (Google Apps Script) que roda na sua conta do Google, de graça. O código dele está em [`tools/drive/Codigo.gs`](../tools/drive/Codigo.gs).

## Um script para o sítio todo (recomendado)

Se você também tem o Ninho, o Bem-te-vi ou o Sabiá Lite, use **um script só para todos**: o [`comum/drive/Sitio.gs`](https://github.com/jordan-malovini/ninho/blob/main/comum/drive/Sitio.gs) do Ninho ([como instalar](https://github.com/jordan-malovini/ninho/blob/main/comum/drive/README.md)). O endereço dele é o mesmo em todos os módulos, e o que o João de Barro manda vai para a pasta `SITIO/JOAO DE BARRO` (ou para a `JOAO DE BARRO` que você já tinha). O painel desta página continua funcionando com ele. O passo a passo abaixo, com `tools/drive/Codigo.gs`, é a alternativa para quem tem só o João de Barro.

## Como funciona

- A placa manda as leituras que ainda não foram, no intervalo escolhido (por exemplo a cada 6 horas). Precisa alcançar o Wi-Fi da casa.
- No campo, a placa acorda no horário, entra só no Wi-Fi da casa por alguns segundos, envia e volta a dormir. Com a rede ligada (ímã, botão, faixa de horário ou bancada), envia enquanto estiver conectada na casa.
- O script grava numa planilha por mês (`JOAO DE BARRO 2026-12`), dentro da pasta `JOAO DE BARRO` do seu Drive. Cada ponto de medição aparece pelo nome.
- A placa só considera a leitura enviada quando o script responde que gravou. Reenviar não duplica linhas.
- A memória da placa é circular (~60 dias lendo a cada 30 min): quando enche, a leitura nova ocupa o lugar da mais antiga. Por isso ela não precisa ser apagada depois do envio, e a página continua mostrando o mês. Ficando mais de ~60 dias sem enviar, as leituras mais antigas que não foram se perdem.

## Instalar o script (uma vez)

1. Entre em [script.google.com](https://script.google.com) com a conta que vai guardar os dados. Pode ser a mesma do Sabiá.
2. Clique em **Novo projeto** e dê o nome `JOAO DE BARRO`.
3. Apague o que estiver no editor e cole o conteúdo de `tools/drive/Codigo.gs`.
4. Clique em **Implantar → Nova implantação**. Em "Tipo", escolha **App da Web**.
5. Em "Executar como", deixe **Eu**. Em "Quem pode acessar", escolha **Qualquer pessoa**.
6. Clique em **Implantar** e autorize o acesso ao Drive e às planilhas quando o Google pedir.
7. Copie o **URL do app da Web** (termina em `/exec`).

Para conferir, abra esse endereço no navegador: deve aparecer `{"ok":true,"servico":"JOAO DE BARRO",...}`. Nessa hora o script já cria sozinho a pasta `JOAO DE BARRO` no seu Drive, com a planilha do mês vazia. Não precisa criar nada à mão.

> São **dois endereços diferentes**: este (do script que recebe, acesso "Qualquer pessoa") vai na placa. O do painel (acesso "Somente eu") é só para abrir no navegador e ver os gráficos.

## Ligar na placa

Na página do João de Barro, em **Ajustes → Registro e nuvem**:

1. Cole o endereço em "Endereço do Apps Script".
2. Ligue "Enviar ao Google Drive".
3. Escolha de quantas em quantas horas enviar (aceita fração: 0,1 h = 6 min). No campo, cada envio gasta alguns segundos de Wi-Fi.
4. Salve.
5. Para testar na hora, com a placa no Wi-Fi da casa, toque em **Enviar agora**. O resultado aparece no Painel (cartão "Nuvem").

## Painel no computador

Para ver as planilhas em gráficos, use [`tools/painel-drive`](../tools/painel-drive/README.md).

## Se o painel diz "Nenhum dado encontrado"

1. Abra o endereço do script que recebe no navegador. Se não aparecer `{"ok":true,...}`, ele não está publicado como App da Web com acesso **Qualquer pessoa**.
2. Confira que a pasta `JOAO DE BARRO` apareceu no Drive da **mesma conta** onde está o painel.
3. Na página da placa, em **Ajustes → Registro e nuvem**, confira se o endereço colado é o do script que recebe, e não o do painel.
4. Confira em **Ajustes → Rede** se o Wi-Fi da casa está "conectado".
5. Toque em **Enviar agora** e veja o cartão "Nuvem" no Painel. Se falhar, a frase embaixo diz o motivo (por exemplo "script: endereco do painel..." quando o endereço é o do painel).

## Cuidados

- **O endereço é a chave.** Quem tiver o endereço consegue gravar linhas na sua planilha (não consegue ler nada). Não publique o endereço.
- A placa não confere o certificado do Google ao enviar. Os dados não são sigilosos, mas é bom saber.
- Se mudar o código do script, crie uma **nova versão** da implantação para valer.

## Formato da planilha

| Coluna | Conteúdo |
| --- | --- |
| ponto | nome do ponto de medição |
| dia | data da leitura (AAAA-MM-DD) |
| hora | hora local (HH:MM) |
| umidade_pct | umidade do solo, % |
| sensor_mV | tensão do sensor, para recalibrar depois |
| bateria_mV | tensão da bateria |

A placa também manda os limites de cor dos Ajustes (encharcado, atenção, crítico). Eles ficam na aba `limites` da planilha do mês, uma linha por ponto, e o painel usa esses valores para pintar as faixas do gráfico.
