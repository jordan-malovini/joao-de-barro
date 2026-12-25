# firmware

**Protótipo v0.1: um ponto, sem LoRa.** A placa mede, mostra os dados numa página local pelo Wi-Fi da própria placa e manda cada leitura ao [Ninho](https://github.com/jordan-malovini/ninho) por ESP-NOW (e por LoRa, quando houver o rádio).

Placa: ESP32-C6. Sensor: resistivo com sonda anticorrosiva (módulo LM393, 3,3–12 V); o capacitivo v2.0 continua suportado. Energia: 18650, painel de 6 V e 2 W e carregador CN3791.

## Como funciona

O ESP passa quase o tempo todo dormindo. A cada 30 min ele acorda, liga o sensor, mede a umidade, guarda a leitura e volta a dormir. O Wi-Fi só liga em três casos:

- **Ímã ou botão:** encostar o ímã na caixa (reed switch) ou apertar o botão liga o Wi-Fi por 5 min.
- **Faixas de horário:** o Wi-Fi fica ligado "das HH:MM às HH:MM" (até duas faixas, em Ajustes > Leituras e Wi-Fi). Padrão: 7h00–7h30 e 17h00–17h30. Faixa longa gasta bateria.
- **Bateria ligada:** ao ligar a bateria, o Wi-Fi fica 5 min no ar, para a instalação.

Os pedidos que o Ninho faz sozinho não esticam o prazo do Wi-Fi.

**Rádio.** A cada leitura a placa manda os dados ao Ninho por ESP-NOW e escuta a resposta, que pode trazer a hora certa e o pedido de uma leitura antes da próxima rega. Como o sensor não sabe em que canal o Ninho está, ele tenta canal por canal e guarda o que respondeu.

**Sensor com defeito.** Saída em zero (sensor sem alimentação ou em curto) ou queda brusca de úmido para 0 % (sonda solta) viram aviso na página, e essa leitura não é usada para decidir a rega.

**Bateria fraca.** Abaixo de 3,50 V as faixas de horário são puladas; abaixo de 3,40 V nem o ímã liga o Wi-Fi (só mede e dorme).

Com o Wi-Fi ligado, o celular conecta na rede `JoaoDeBarro-Ponto-1` (senha padrão `joaodebarro`), e a página abre sozinha. A página segue o padrão do Sabiá (mesma logo, guias Painel, Histórico e Ajustes embaixo). O Painel mostra o estado do solo (Encharcado, Ideal, Atenção ou Crítico), a umidade, o gráfico de Hoje, 7 dias ou Mês, a bateria e o Wi-Fi. O Histórico tem o resumo por dia e o CSV. Os ajustes ficam atrás de senha (padrão `joao1234`); o celular fica lembrado até a senha mudar ou tocar em "Sair neste celular".

A hora vem do RTC DS3231, que tem pilha própria. O relógio interno do ESP erra alguns minutos por dia no deep sleep, então o firmware confere o DS3231 a cada vez que acorda. A página também manda a hora do celular e grava no DS3231. Sem o DS3231 tudo funciona, só que a hora fica dependendo das visitas. As leituras feitas antes de existir hora certa são corrigidas automaticamente.

No módulo ZS-042, o mais comum, use uma pilha LIR2032 ou tire o resistor de 200 Ω perto do diodo, porque ele tenta carregar a pilha e uma CR2032 comum não aceita carga.

## Ligações (ESP32-C6)

| Função | GPIO | Ligação |
| --- | --- | --- |
| Módulo do sensor, saída AO | 2 | direto no pino (a saída DO não é usada) |
| Módulo do sensor, VCC | 19 | o pino alimenta o sensor só durante a leitura |
| Módulo do sensor, GND | GND | |
| Bateria | 3 | divisor: bateria → 100 kΩ → GPIO 3 → 100 kΩ → GND, com 1 µF do GPIO 3 ao GND |
| RTC DS3231, SDA / SCL | 6 / 7 | direto nos pinos |
| RTC DS3231, VCC | 20 | o pino alimenta o RTC só para ler ou gravar a hora; no resto do tempo ele usa a pilha CR2032 |
| Ímã (reed switch) e botão | 1 | os dois em paralelo, entre o GPIO 1 e o GND (o firmware liga o pull-up interno) |

Só a sonda vai enterrada. O módulo com o LM393 fica dentro da caixa, e o cabo da sonda passa por um prensa-cabo. Para usar o sensor capacitivo, acrescente `-DJDB_SENSOR_CAPACITIVO` em `build_flags` no `platformio.ini`.

Alimentação: painel → CN3791 → pacote 18650 1S com BMS → regulador HT7833 → pino **3V3** da placa. O pino 5V fica livre. Nunca ligue o USB com o regulador no 3V3. Detalhes em [`docs/montagem.md`](../docs/montagem.md). Na ESP32-C3 SuperMini, os pinos estão em `include/pinos.h`.

## Como compilar e gravar

O firmware usa o **PlatformIO** (extensão do VS Code), igual ao Sabiá. Abra esta pasta (`firmware/`) no VS Code.

```
pio run -e esp32c6 -t upload     grava na ESP32-C6
pio test -e native               roda os testes da lógica no computador
pio device monitor               mostra as leituras no monitor serial
```

A primeira compilação baixa a plataforma pioarduino (Arduino 3.x), necessária para o ESP32-C6, e demora alguns minutos.

Sem instalar nada: a cada mudança na `main`, o GitHub compila e publica o arquivo em [Releases → Firmware mais recente](https://github.com/jordan-malovini/joao-de-barro/releases/tag/firmware-mais-recente). Grave o `joao-de-barro-esp32c6-completo.bin` no endereço `0x0` (por exemplo em https://esp.huhn.me/).

## Gravar pelo Wi-Fi

**Wi-Fi da casa (opcional):** em Ajustes > Rede, coloque o nome e a senha do Wi-Fi da casa. Enquanto a rede do João de Barro está ligada, ele também entra no Wi-Fi da casa, e a página abre no computador por `http://joaodebarro-<número>.local` (o endereço e o IP aparecem em Ajustes > Sistema), sem trocar de rede. O número é o mesmo do rádio, para dois sensores não se confundirem. A rede própria continua ligada junto. No modo bancada fica conectado o tempo todo; no campo, só quando o Wi-Fi liga (ímã, botão ou faixa de horário).

**Google Drive (opcional):** em Ajustes > Registro e nuvem, a placa envia as leituras para uma planilha no Drive, igual ao Sabiá. Como instalar o script: [docs/drive.md](../docs/drive.md). **Hora pela internet:** em Ajustes > Data e hora (NTP), quando estiver no Wi-Fi da casa.

Depois da primeira gravação pelo cabo, as próximas podem ser pelo Wi-Fi: conecte o celular ou o computador na rede do João de Barro, entre em **Ajustes** com a senha, escolha o `joao-de-barro-esp32c6-app.bin` em **Atualizar o firmware** e confirme. A placa confere o arquivo e reinicia na versão nova; se algo der errado no meio, a versão anterior continua.

## Modo bancada

Para testar na mesa, ligue **Ajustes > Leituras e Wi-Fi > Modo bancada**: o Wi-Fi e a página ficam sempre ligados e a placa nunca dorme. Vem **desligado**; o jeito de ligar é entrar na página nos 5 min depois de alimentar a placa. Desligue antes de ir ao campo, porque gasta a bateria.

## Primeiro uso

1. Grave o firmware e ligue a bateria. O Wi-Fi fica no ar por 5 min.
2. Conecte o celular na rede `JoaoDeBarro-Ponto-1`.
3. Em **Ajustes**, com a sonda num copo de terra seca da lavoura, toque em **Solo seco**. Depois molhe essa terra até encharcar e toque em **Solo molhado**. Com o sensor resistivo, a calibração na própria terra da lavoura é ainda mais importante, porque o adubo e os sais mudam a leitura.
4. Instale o sensor a 20 cm, sob a linha de gotejo, a 10–20 cm do gotejador. Espere 1 a 2 semanas para o solo assentar antes de confiar nos números.
5. Ajuste os limites dos estados conforme o que você observar no campo. Os limites padrão (crítico 30 %, atenção 45 %, encharcado 85 %) são só um ponto de partida.

## Estrutura

| Pasta | Conteúdo |
| --- | --- |
| `src/` | Programa da placa: sono, leitura, registro e rede |
| `lib/Medicao/` | Lógica sem hardware: calibração, estados, janelas e histórico |
| `test/` | Testes da lógica (`pio test -e native`) |
| `data/index.html` | Página local, embutida no firmware na compilação |
| `include/pinos.h` | Mapa de pinos da C6 e da C3 |
