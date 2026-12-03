# Hardware (candidatos; nada comprado)

## Rádio e placa

- LoRa com SX1262 na faixa de 915 MHz.
- Protótipo: duas placas prontas iguais (ESP32 + LoRa, tipo Heltec ou LilyGO).
- Versão final: a decidir após medir alcance e consumo; candidata, ESP32 + módulo LoRa separado.

Cuidados: conferir se é a versão de 915 MHz, nunca transmitir sem antena, verificar a homologação na Anatel.

## Sensor de solo

- Bancada: capacitivo barato.
- Campo: industrial RS485, com conversor RS485 e fonte elevadora ligada só na leitura.
- Futuro: sonda de perfil (vários níveis num tubo).
- Cada tipo de solo precisa de calibração própria.

## Profundidade (ponto de partida, a conferir em campo)

- Cerca de 20 cm: quando regar.
- Cerca de 40 a 50 cm: se a água está passando direto.

Cavar perto de um cacaueiro para ver onde estão as raízes finas. Colocar o sensor na área molhada, sem bolsa de ar.

## Alcance desejado

200 a 500 m entre nós no início; 1 km no futuro. Depende de antena, altura e vegetação: testar no cacau.
