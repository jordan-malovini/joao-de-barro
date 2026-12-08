# Comunicação com o Sabiá (proposta)

**Estado:** proposta de 08/12/2026, nada implementado. Nada muda no Sabiá até ele estar regando no campo.
Pontos marcados com **(suposição)** precisam ser testados ou confirmados.

## Resumo

1. **O Sabiá decide, o João-de-Barro só mede.** O sensor nunca liga nem desliga água.
2. **Primeiro passo: ESP-NOW direto até o Sabiá.** É o rádio Wi-Fi que as duas placas já têm, sem roteador e sem peça nova.
3. **Quando a lavoura ficar longe demais:** LoRa até um receptor perto do Sabiá, e o receptor repassa ao Sabiá pelo mesmo ESP-NOW. O Sabiá não percebe a diferença.
4. **Uma mensagem só, de 16 bytes**, igual no ESP-NOW e no LoRa.
5. **O solo só economiza água**, como o balanço hídrico do Sabiá: solo úmido pula a rega, solo seco rega o tempo do programa e nunca mais que isso.

## Comparação das opções

| Opção | Peças a mais | Alcance (campo aberto) | Energia no nó por dia | Problema |
| --- | --- | --- | --- | --- |
| **ESP-NOW direto** | nenhuma | ~100 a 250 m **(suposição)** | ~0,3 mAh | alcance de Wi-Fi |
| HTTP pelo Wi-Fi da casa | nenhuma | o do roteador | ~5 mAh | conectar no roteador leva 1 a 3 s; senha da casa no nó |
| LoRa até um receptor | módulo LoRa em cada nó e um receptor | 1 km ou mais | ~0,5 a 1 mAh | mais peças, Anatel |
| MQTT | um computador ligado o tempo todo | o do roteador | ~5 mAh | servidor; o Sabiá não depende de nada assim |

Cálculo do ESP-NOW: cerca de 0,2 s a mais acordado por leitura, a 120 mA, 48 leituras por dia = 0,32 mAh/dia. O nó gasta hoje 10 a 15 mAh/dia ([consumo](consumo.md)), então o envio quase não pesa. Valores a medir com multímetro.

**Por que ESP-NOW primeiro:** o João-de-Barro (ESP32-C6) e o Sabiá (ESP32-S3) já falam ESP-NOW. O nó manda a mensagem sem entrar em rede nenhuma, a placa confirma o recebimento sozinha (ACK do próprio rádio) e o nó volta a dormir. Não precisa de senha do Wi-Fi da casa nem de roteador ligado.

**Por que não HTTP direto:** gasta mais de 10 vezes mais energia por leitura e alcança menos que o ESP-NOW, porque precisa de sinal bom para conectar.

**Se o alcance não der:** antes de partir para o LoRa, testar (1) o modo Long Range do Wi-Fi da Espressif, que o C6 e o S3 têm e promete mais alcance **(suposição: confirmar que o Sabiá continua no Wi-Fi da casa com ele ligado)**, e (2) uma placa com antena externa (C6 com conector U.FL). Se ainda não der, LoRa.

## Caminho em fases

```
Fase 1 (perto):  [nó] --ESP-NOW--> [Sabiá]
Fase 2 (longe):  [nó] --LoRa--> [receptor] --ESP-NOW--> [Sabiá]
```

- O receptor da fase 2 é o mesmo já planejado na [arquitetura](arquitetura.md). Ele continua tendo página própria, para quem não tem o Sabiá.
- Opção para depois, **não recomendada agora:** pôr o módulo LoRa dentro da caixa do Sabiá e dispensar o receptor. Economiza uma caixa, mas mexe no hardware do Sabiá, que está quase pronto.

## A mensagem (16 bytes)

Números inteiros, byte menos significativo primeiro.

| Byte | Campo | Tipo | Observação |
| --- | --- | --- | --- |
| 0 | versão | u8 | 1 |
| 1 | tipo | u8 | 1 = leitura, 2 = pedido de pareamento |
| 2-3 | ID do nó | u16 | escolhido no nó, mostrado na página dele |
| 4-5 | número da leitura | u16 | descarta repetidas |
| 6-7 | idade da leitura | u16 | segundos desde a medição (reenvio atrasado) |
| 8-9 | umidade nível 1 | u16 | % x 10 (0 a 1000) |
| 10-11 | umidade nível 2 | u16 | % x 10; 0xFFFF = sem segundo sensor |
| 12-13 | bateria | u16 | mV |
| 14 | estado | u8 | 0 encharcado, 1 ideal, 2 atenção, 3 crítico (nível 1) |
| 15 | avisos | u8 | bit 0 sem calibrar, bit 1 bateria fraca, bit 2 sensor com defeito |

- **A umidade é a da calibração do próprio nó** (0 % = solo seco, 100 % = saturado), não umidade volumétrica. Por isso o nó também manda o estado já classificado: a calibração e os limites ficam num lugar só, a página do nó.
- O Sabiá anota a hora de chegada e desconta a idade. O nó não precisa de relógio para isso.
- **Resposta do Sabiá (opcional):** depois de receber, o Sabiá pode mandar a hora certa de volta (ele tem RTC e internet). Com isso o RTC do nó vira opcional.
- O LoRa da fase 2 leva os mesmos 16 bytes, com um cabeçalho curto do receptor **(a definir quando o rádio for escolhido)**.

## Pareamento (sem digitar endereço)

1. Na página do Sabiá, Ajustes → Solo → "Procurar sensor".
2. No nó, aperte o botão (ou passe o ímã). Ele manda um pedido de pareamento.
3. O Sabiá mostra "Sensor 1 encontrado" e a pessoa escolhe o nome e o setor dele.
4. O Sabiá responde, e o nó guarda o endereço do Sabiá e o canal do Wi-Fi.

Depois disso, o Sabiá só aceita mensagens dos nós pareados. A criptografia do próprio ESP-NOW pode ser ligada com a chave combinada no pareamento **(suposição: decidir se vale a pena; o pior que um vizinho faria é o Sabiá pular uma rega)**.

**Canal:** o ESP-NOW tem que usar o mesmo canal do Wi-Fi em que o Sabiá está. O roteador escolhe esse canal e pode mudar. O nó guarda o canal; se o envio falhar, ele tenta os canais 1 a 13 uma vez e guarda o que funcionou.

## Quem decide irrigar

O Sabiá decide, sempre. Ele segue os princípios dele: o controle nunca depende da rede, e na dúvida vale o programa.

| Situação | O Sabiá faz |
| --- | --- |
| Leitura com mais de 90 min, sem sensor ou sensor com defeito | ignora o solo e rega pelo programa (e pelo balanço, se ligado) |
| Encharcado ou Ideal | pula o setor e registra "Setor 3 com solo úmido (João-de-Barro): não regou" |
| Atenção | rega o tempo do programa (ou o do balanço, o menor) |
| Crítico | rega o tempo do programa e avisa na página |

- O solo **nunca aumenta** o tempo de rega, como decidido para o balanço hídrico no Sabiá (13/11/2026).
- "Usar o solo na decisão" vem **desligado de fábrica**. Desligado, o Sabiá só mostra e registra as leituras. Liga depois de algumas semanas comparando o sensor com o solo de verdade.
- Um nó ligado a um setor. Setor sem nó segue como hoje.
- Programa ligado na mão rega o tempo programado, sem olhar o solo.
- O tempo de 90 min (três leituras perdidas) é **(suposição)** e fica nos ajustes.

## O que muda em cada lado

### João-de-Barro

- Depois de medir: ligar o rádio sem conectar, mandar os 16 bytes por ESP-NOW, esperar o ACK (milissegundos) e dormir.
- Sem ACK: guardar a leitura na memória do RTC e mandar junto na próxima vez, com a idade.
- Pareamento pelo botão ou ímã; endereço do Sabiá e canal gravados na memória.
- Página do nó: mostrar "Sabiá: último envio há X min" e um botão para desparear.
- Nenhuma peça nova na fase 1.

### Sabiá (quando ele estiver pronto; nada agora)

- `lib/Solo`: recebe, confere e guarda a última leitura de cada nó, com testes no computador, como o resto do firmware.
- Liga o ESP-NOW junto com o Wi-Fi que já existe. Sem peça nova, sem pino novo.
- `GET /api/estado` ganha `"solo": [{ "no": 1, "nome": "Café 1", "setor": 3, "umidadePct": 54.2, "estado": "ideal", "bateriaMv": 3980, "idadeMin": 12 }]`.
- `GET/PUT /api/config` ganha `"solo": { "usarNaRega": false, "validadeMin": 90, "nos": [{ "id": 1, "nome": "Café 1", "setor": 3 }] }`.
- Página: um quadro "Solo" com a mesma cor e frase da página do João-de-Barro.
- Registro: uma linha de solo por leitura no CSV do dia, que já vai para o Drive.
- Na partida automática de cada setor: a regra da tabela acima, antes do balanço.

## Testes antes de decidir

1. Alcance do ESP-NOW no café: Sabiá na caixa dele, nó no meio da lavoura, contar quantas leituras chegam em um dia.
2. O mesmo com o modo Long Range ligado nos dois.
3. Consumo do nó com e sem o envio (multímetro).
4. O Sabiá continua normal (página, Drive, agenda) recebendo leituras.

## Fora desta proposta

- Vários níveis do mesmo ponto decidindo juntos (por enquanto só o nível 1 entra na decisão).
- Regar mais quando o solo estiver crítico.
- Repetidor e rede com muitos nós.
