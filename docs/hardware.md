# Hardware (candidatos; nada comprado)

## Rádio e placa

- LoRa com SX1262 na faixa de 915 MHz.
- Protótipo: duas placas prontas iguais (ESP32 + LoRa, tipo Heltec ou LilyGO).
- Versão final: a decidir após medir alcance e consumo; candidata, ESP32 + módulo LoRa separado.

Cuidados: conferir se é a versão de 915 MHz, nunca transmitir sem antena, verificar a homologação na Anatel.

## Sensor de solo

- Protótipo (decidido em 2026-12-08): sensor resistivo com sonda anticorrosiva, módulo LM393 com saídas AO e DO, 3,3–12 V. Só a sonda vai enterrada; o módulo fica na caixa.
- Cuidado com o resistivo: a sonda corrói enquanto passa corrente pela terra. O firmware só alimenta o sensor por ~80 ms a cada leitura (~4 s por dia). Acompanhar a sonda nas primeiras semanas e anotar no diário.
- Alternativa suportada pelo firmware: capacitivo v2.0.
- Campo: industrial RS485, com conversor RS485 e fonte elevadora ligada só na leitura.
- Futuro: sonda de perfil (vários níveis num tubo).
- Cada tipo de solo precisa de calibração própria.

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
| 3 | Meio do divisor da bateria (1 MΩ + 1 MΩ) | ADC1 |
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
