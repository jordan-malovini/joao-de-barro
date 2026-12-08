# Montagem do protótipo

Guia passo a passo do protótipo v0.1: um ponto de medição com ESP32-C6 (DevKitC, tamanho normal), sem rádio. A ideia é montar e testar por partes, na bancada, antes de fechar a caixa.

## Peças

| Peça | Qtd |
|---|---|
| ESP32-C6 DevKitC | 1 |
| Sensor de umidade com sonda anticorrosiva (módulo com saídas AO e DO) | 1 |
| RTC DS3231 com pilha (LIR2032, ou CR2032 com o resistor de carga retirado) | 1 |
| Bateria 18650 1S2P (3,7 V) com BMS e conector | 1 |
| Carregador solar CN3791 (MPPT 6 V) | 1 |
| Painel solar 7 V 5 W | 1 |
| Reed switch + ímã | 1 |
| Botão (opcional, em paralelo com o reed) | 1 |
| Resistor 1 MΩ | 2 |
| Caixa hermética, prensa-cabos, sílica-gel, fios | — |

Reserva, só se o consumo dormindo ficar alto: regulador HT7833 com 2 capacitores de 10 µF.

## Esquema de ligações

```
 PAINEL 7 V 5 W                CN3791                    BATERIA 1S2P (com BMS)
  (+) ──────────────────── IN+        BAT+ ───────────────── (+)
  (−) ──────────────────── IN−        BAT− ───────────────── (−)
                                                              │  │
                                (+) da bateria ───────────────┘  │
                                (−) da bateria ──────────────────┘
                                       │                 │
                                       ▼                 ▼
 ESP32-C6 DevKitC                     5V                GND

 Divisor da bateria (para a página mostrar a carga):
   (+) bateria ── 1 MΩ ──┬── 1 MΩ ── GND
                         └────────── GPIO 3

 Sensor de solo (módulo)            RTC DS3231
   VCC ──── GPIO 19                   VCC ──── GPIO 20
   GND ──── GND                       GND ──── GND
   AO  ──── GPIO 2                    SDA ──── GPIO 6
   DO  ──── (não ligar)               SCL ──── GPIO 7
   sonda ── 2 fios até a terra

 Reed switch e botão (em paralelo)
   GPIO 1 ──┬── reed switch ──┬── GND
            └──── botão ──────┘
```

Observações:

- **O sensor e o RTC são alimentados por pinos do ESP** (GPIO 19 e 20). O firmware só liga os dois na hora de ler, então eles não gastam nada enquanto a placa dorme. Por isso não há transistor.
- **O BMS não regula a tensão.** A bateria entra no pino 5V, e o regulador da própria placa baixa para 3,3 V.
- **O reed switch e o botão não precisam de resistor.** O firmware liga o pull-up interno do pino.
- **Nunca ligue o USB com a bateria conectada.** Para gravar o firmware, solte o conector da bateria antes. Os dois juntos no pino 5V podem forçar a bateria.

## Passo a passo

### 1. Compilar e gravar (só USB, nada ligado)

1. Abra a pasta `firmware/` no VS Code com o PlatformIO.
2. Rode `pio run -e esp32c6 -t upload`. A primeira vez demora, porque baixa a plataforma.
3. Abra o monitor (`pio device monitor`). Deve aparecer `[rede] JoaoDeBarro-Ponto-1 ligada`.
4. No celular, conecte na rede `JoaoDeBarro-Ponto-1` (senha `joaodebarro`). A página deve abrir sozinha. Se não abrir, acesse `192.168.4.1`.

Se der erro na compilação, copie a mensagem inteira e mande para o Claude.

### 2. Sensor de solo

1. Solte o USB. Ligue o módulo: VCC no GPIO 19, GND no GND, AO no GPIO 2. Ligue a sonda no módulo.
2. Volte o USB e toque em **Ler agora** na página. Com a sonda no ar, a umidade deve ficar perto de 0 %; com ela num copo d'água, bem mais alta.
3. Calibre: em **Ajustes** (senha `joao1234`), com a sonda num copo de terra seca da lavoura, toque em **Solo seco**. Encharque a terra e toque em **Solo molhado**.

### 3. RTC

1. Solte o USB. Coloque a pilha no DS3231 e ligue: VCC no GPIO 20, GND, SDA no GPIO 6, SCL no GPIO 7.
2. Volte o USB e abra a página: ela manda a hora do celular e grava no RTC.
3. Teste: solte e volte o USB. Na página, "Última leitura" deve mostrar a hora certa sem precisar do celular.

### 4. Divisor da bateria

1. Solde os dois resistores de 1 MΩ em série. Uma ponta vai no (+) da bateria, a outra no GND, e o meio no GPIO 3.
2. Ainda não ligue a bateria na placa.

### 5. Energia

1. Ligue o painel no IN do CN3791 e a bateria no BAT, respeitando + e −.
2. Com o painel no sol, meça a bateria com o multímetro: a tensão deve subir devagar até 4,2 V.
3. **Com o USB solto**, ligue o (+) da bateria no pino 5V e o (−) no GND da placa. O Wi-Fi deve ligar por 5 min (é a "instalação").
4. Na página, confira a bateria ("boa", "média" ou "fraca").

### 6. Ímã e botão

1. Ligue o reed switch (e o botão, se for usar) entre o GPIO 1 e o GND.
2. Espere o Wi-Fi desligar (5 min sem uso). Encoste o ímã: o Wi-Fi deve voltar.

### 7. Medir o consumo dormindo

1. Com o Wi-Fi desligado, coloque o multímetro em série no (+) da bateria, na escala de mA.
2. O valor esperado é abaixo de 1 mA. Se passar disso, o vilão costuma ser o LED de energia da placa: dá para tirá-lo com o ferro de solda. Se ainda ficar alto, troque o regulador da placa pelo HT7833 de reserva.
3. Anote o valor no diário.

### 8. Caixa

1. Fure a caixa para os prensa-cabos: um para o cabo da sonda e um para o painel.
2. Prenda a placa, o módulo do sensor, o RTC e o carregador dentro da caixa. Prenda a bateria com fita dupla-face ou abraçadeira, longe do carregador.
3. Cole o reed switch na parede interna da caixa e marque por fora onde encostar o ímã.
4. Coloque 2 ou 3 sachês de sílica-gel e feche.

### 9. No campo (café gotejado)

1. A sonda vai a **20 cm** de profundidade, sob a linha de gotejo, a 10–20 cm do gotejador e na projeção da copa.
2. Abra o furo com trado, encoste a sonda na parede do furo (terra não mexida) e reaterre compactando.
3. Prenda a caixa e o painel numa estaca, com o painel virado para o norte, inclinado uns 20–25°, fazendo sombra na caixa.
4. Espere 1 a 2 semanas para a terra assentar antes de confiar nos números e ajustar os limites.
