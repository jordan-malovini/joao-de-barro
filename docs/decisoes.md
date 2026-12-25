# Decisões e pendências

## Decidido (2026-12-03)

- Projeto independente do Sabiá; pode se integrar a ele depois.
- Rede modular, sem limite fixo de nós.
- Off-grid: placa solar carregando bateria.
- Leitura a cada 30 min, ajustável.
- RTC só no receptor (na rede LoRa; o protótipo de um ponto tem RTC próprio).
- Dois sensores separados por ponto de referência (nó aceita 1 ou 2).
- Começar com repetidor sempre ligado.

## Decidido (2026-12-08)

- Protótipo v0.1 com um ponto, sem rádio: página local pelo Wi-Fi da placa.
- Placa do protótipo: ESP32-C6.
- Sensor do protótipo: resistivo com sonda anticorrosiva (já protegido para enterrar). O capacitivo v2.0 fica como alternativa.
- Energia do protótipo: 18650, painel de 6 V e 2 W, carregador CN3791.
- Wi-Fi do protótipo: ímã, botão e janelas fixas. Testar o Wi-Fi sempre ligado depois.
- Primeira cultura do protótipo: café gotejado, sensor a 20 cm.
- RTC DS3231 no próprio nó do protótipo, alimentado por um pino só na hora de ler (o relógio interno do ESP erra minutos por dia no deep sleep).
- Menos peças possível: sem transistor, sem capacitores, regulador da própria placa, bateria em pacote 1S com plug.
- Página simples, no estilo visual do Sabiá, pensada para o produtor.

## Revisão de 2026-12-24

- Energia: regulador HT7833 alimentando o pino 3V3 (decidido em 19/12; substitui o regulador da própria placa).
- Toda leitura vai ao Ninho por ESP-NOW; LoRa continua opcional.
- Modo bancada é um ajuste da página, desligado de fábrica.
- Cortes por bateria: 3,50 V (faixas de horário) e 3,40 V (Wi-Fi e rádio).

## Proposto, a confirmar

- Receptor da primeira versão na tomada, em lugar com Wi-Fi.
- Formato do pacote: 16 bytes, igual no ESP-NOW e no LoRa ([comunicação com o Sabiá](comunicacao-sabia.md)).
- Comunicação com o Sabiá: ESP-NOW direto primeiro, LoRa com receptor quando ficar longe. O Sabiá decide a rega e o solo só economiza água ([proposta](comunicacao-sabia.md)).

## Pendente

- Placa e rádio da rede LoRa (o protótipo usa a ESP32-C6).
- Segundo sensor a 40 cm no protótipo (o firmware v0.1 lê um sensor).
- Como o receptor guarda e mostra os dados.
- Testar o alcance do ESP-NOW no café antes de fechar a comunicação com o Sabiá.
- Licença do repositório.
