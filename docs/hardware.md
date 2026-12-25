# Hardware (compras de 2026-12-19; nada chegou ainda do AliExpress)

## Rádio e placa

- Sem peça extra, cada leitura já vai ao Ninho por **ESP-NOW** (o rádio Wi-Fi da própria placa), com alcance de dezenas de metros.
- LoRa com SX1262 na faixa de 915 MHz, para longe.
- Protótipo: duas placas prontas iguais (ESP32 + LoRa, tipo Heltec ou LilyGO).
- Versão final: a decidir após medir alcance e consumo; candidata, ESP32 + módulo LoRa separado.

Cuidados: conferir se é a versão de 915 MHz, nunca transmitir sem antena, verificar a homologação na Anatel.

## Sensor de solo

- Protótipo (decidido em 2026-12-08): sensor resistivo com sonda anticorrosiva, módulo LM393 com saídas AO e DO, 3,3–12 V. Só a sonda vai enterrada; o módulo fica na caixa. **Comprado no Mercado Livre** (ainda não chegou).
- O resistivo é afetado por adubo e sal no solo (água mais condutora lê como mais úmida): calibrar na terra do local e olhar a tendência, não só o número. O capacitivo sofre bem menos com isso.
- Para confirmar o tipo quando chegar: o resistivo tem duas lâminas de metal à mostra e uma plaquinha com o chip LM393 e um potenciômetro azul.
- Cuidado com o resistivo: a sonda corrói enquanto passa corrente pela terra. O firmware só alimenta o sensor por ~80 ms a cada leitura (~4 s por dia). Acompanhar a sonda nas primeiras semanas e anotar no diário.
- Alternativa suportada pelo firmware: capacitivo v2.0.
- Campo: industrial RS485, com conversor RS485 e fonte elevadora ligada só na leitura.
- Futuro: sonda de perfil (vários níveis num tubo).
- Cada tipo de solo precisa de calibração própria.

## Energia: painel, carregador, bateria e regulador

```
Painel ──► CN3791 (porta SOLAR)
Bateria ─► CN3791 (porta BAT #1)
Regulador de 3,3 V e divisor ◄── CN3791 (porta BAT #2, em paralelo com a bateria)
Regulador ──► pino 3V3 do ESP
```

As 4 portas do CN3791 são 2 pares em paralelo: duas de SOLAR e duas de BAT. O ESP não liga na saída do carregador, e sim na bateria, por um regulador.

| Peça | Detalhe |
| --- | --- |
| Painel solar | 6 V nominal; 7,1 V sem carga com pouco sol (Mercado Livre; potência ainda não conferida) |
| Carregador | CN3791 versão 6V (AliExpress), carrega uma célula até 4,2 V, com MPPT; entrada de 4,5 a 28 V |
| Bateria | células de lítio com proteção (Mercado Livre): 2 kits de 2 células; medida inicial 4,12 V. Uma célula já deve bastar; a outra fica de reserva |
| Regulador de 3,3 V | HT7833 em TO-92 (AliExpress, 10 unidades) |
| Divisor da bateria | 100 kΩ + 100 kΩ, com 1 µF entre o ponto do meio e o GND; o ponto do meio vai no GPIO 3 |
| RTC | DS3231 (AliExpress, 3 módulos) |

Cuidados:

1. **Conferir a polaridade dos conectores do CN3791 com o multímetro** antes de ligar; as cores do cabo nem sempre seguem as marcações da placa.
2. Ligar a **bateria primeiro** e depois o painel.
3. **HT7833:** é um LDO de 3,3 V. A folha de dados lista só SOT-23 e SOT-89, não TO-92: **ler a marcação do chip quando chegar** e conferir a ordem dos pinos pela folha dele antes de ligar (ligar ao contrário queima o regulador e pode queimar o ESP). O consumo parado é de alguns µA na maioria das folhas, mas algumas cópias trazem "4 mA": medir na bancada.
4. A queda do regulador sobe com a corrente (até 0,5 V a 500 mA, pela folha). Por isso o firmware pula as janelas de Wi-Fi abaixo de 3,50 V e não liga o Wi-Fi nem o rádio abaixo de 3,40 V (só mede e dorme); quem acabou de ligar a placa ainda consegue entrar. Sem o divisor ligado (leitura abaixo de 2,5 V) nada é cortado. Se a placa reiniciar por queda de tensão, ela só mede e volta a dormir.
5. **Nunca deixar o regulador ligado no 3V3 com o cabo USB conectado** ao mesmo tempo: são duas fontes. Desconectar a saída do regulador antes de gravar.
6. Placas de desenvolvimento costumam ter um LED de energia que fica aceso sempre. Na placa de teste do Jordan (Nano ESP32C6-1) **nenhum LED fica aceso** quando ela é alimentada, então esse gasto não existe nela. O firmware do C6 nunca acende o LED colorido (`PINO_LED = -1`). Isso não mede o consumo do sono: o regulador e o resto da placa continuam a medir na bancada.
7. Conectores JST PH 2.0 de 2 pinos (10 pares, AliExpress): conferir na chegada se vieram com as caixinhas e os terminais.

Peças que ainda faltam: módulo LoRa SX1262 e antenas; porta-pilhas, se for usar.

## Profundidade (ponto de partida, a conferir em campo)

- Cerca de 20 cm: quando regar.
- Cerca de 40 a 50 cm: se a água está passando direto.

Cavar perto de um cacaueiro para ver onde estão as raízes finas. Colocar o sensor na área molhada, sem bolsa de ar.

## Alcance desejado

200 a 500 m entre nós no início; 1 km no futuro. Depende de antena, altura e vegetação: testar no cacau.

## Mapa de pinos (ESP32-C6 DevKitC)

| GPIO | Ligado em | Observação |
| --- | --- | --- |
| 2 | Saída AO do sensor de solo | ADC1 |
| 3 | Meio do divisor da bateria (100 kΩ + 100 kΩ, com 1 µF ao GND) | ADC1 |
| 19 | VCC do sensor | Liga só na leitura |
| 1 | Reed switch e botão, ao GND | LP GPIO: acorda a placa |
| 6, 7 | SDA e SCL do RTC DS3231 | |
| 20 | VCC do RTC | Liga só para ler e gravar a hora |
| 21, 18, 22, 23 | LoRa: SCK, MOSI, MISO, CS | Opcional |
| 5, 4, 14 | LoRa: DIO1, BUSY, RESET | O 5 é LP GPIO: no futuro, o rádio pode acordar a placa |
| 0, 10, 11 | Livres | |

Evitados na C6: 8, 9 e 15 (boot), 12 e 13 (USB), 16 e 17 (serial), 24 a 30 (flash).

Os pinos do rádio são o padrão do firmware e dá para trocar em **Ajustes › Rádio LoRa**. Confira no conector da sua DevKitC se o 14, o 22 e o 23 aparecem (muda de uma versão da placa para outra); se faltar algum, use um dos livres e ajuste a página. Na **C3 SuperMini** não sobram 7 pinos: ela fica sem rádio.

### Rádio LoRa (quando entrar)

| Módulo LoRa | ESP32-C6 |
| --- | --- |
| VCC | 3V3 |
| GND | GND |
| SCK | GPIO 21 |
| MOSI | GPIO 18 |
| MISO | GPIO 22 |
| NSS (CS) | GPIO 23 |
| DIO1 | GPIO 5 |
| BUSY | GPIO 4 |
| NRST | GPIO 14 |
| Antena | **sempre ligada** antes de transmitir |

Consumo: o rádio dorme junto com a placa (cerca de 1 µA). A cada leitura ele transmite por uns 0,2 s e escuta 1,5 s a resposta do Ninho: na bateria, isso pesa bem menos que o Wi-Fi.
