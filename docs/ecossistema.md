# Ecossistema (ideia futura)

**Estado:** ideia registrada em 11/12/2026. Nada comprado: as peças dos módulos novos só serão compradas depois que o João-de-Barro estiver pronto.

## A ideia

Módulos separados que se comunicam entre si. Cada um faz uma coisa só, e o agricultor monta o conjunto que precisa: começa com um e faz upgrade depois.

```
                       Wi-Fi da casa ── Google Drive
                             │
                         [ NINHO ]   página única, scripts, histórico
                             │  LoRa 915 MHz
         ┌───────────────────┼───────────────────┐
   [ Sabiá Lite ]      [ Bem-te-vi ]     [ João-de-Barro ] x N
   relés e tela        estação           sensores de solo
   sempre ligado       meteorológica     dormem e acordam
```

## Os módulos

| Módulo | O que faz | Repositório | Estado |
| --- | --- | --- | --- |
| **Ninho** | Central na casa: Wi-Fi + LoRa, recebe e guarda os dados de todos, página única, único com Google Drive e Apps Script, manda as ordens | [ninho](https://github.com/jordan-malovini/ninho) | ideia |
| **Sabiá** (Completo) | Controlador de irrigação com a estação meteorológica dentro, tudo numa caixa | [sabia](https://github.com/jordan-malovini/sabia) | quase pronto, funcionando |
| **Sabiá Lite** | Só relés + tela; recebe clima e solo do Ninho; continua regando sozinho se o Ninho cair | [sabia-lite](https://github.com/jordan-malovini/sabia-lite) | ideia |
| **Bem-te-vi** | Estação meteorológica separada: temperatura, umidade, pressão, luz, vento, chuva e raio | [bem-te-vi](https://github.com/jordan-malovini/bem-te-vi) | ideia |
| **João-de-Barro** | Sensores de umidade do solo, a bateria e placa solar | este repositório | protótipo v0.1 |

## Combinações

- **Só o Sabiá (Completo):** lugar com Wi-Fi perto, tudo numa caixa. É o que existe hoje.
- **Sabiá + João-de-Barro:** como na [proposta de comunicação](comunicacao-sabia.md), por ESP-NOW.
- **Ecossistema completo:** Ninho + Sabiá Lite + Bem-te-vi + vários João-de-Barro. Serve quando o Wi-Fi não chega até a lavoura nem até o controlador.

## Regras do ecossistema

1. **Nenhum módulo para se a central cair.** O Sabiá Lite rega pela agenda guardada nele; os sensores guardam as leituras e mandam depois.
2. **Só o Ninho fala com a internet.** Drive, scripts e hora certa ficam num lugar só; os módulos ficam mais simples.
3. **O solo e o clima só economizam água**, como no balanço hídrico do Sabiá: podem encurtar ou pular a rega, nunca regar mais que o programa.
4. **Uma mensagem para todos:** o formato de 16 bytes da [proposta de comunicação](comunicacao-sabia.md), com o campo de tipo dizendo de qual módulo veio.
5. **Quem está na tomada fica ligado o tempo todo** (Ninho, Sabiá Lite); quem está na bateria fala de tempo em tempo (João-de-Barro, e o Bem-te-vi se for solar).

## Pinos e rádio

- **LoRa 915 MHz** (SX1262 ou SX1276) liga pelo SPI: SCK, MISO, MOSI, CS e mais 2 ou 3 pinos (RESET, DIO1, BUSY). No Brasil a faixa é 915 a 928 MHz.
- **Muitos setores:** relés por um expansor I2C MCP23017 (16 saídas por chip, até 8 chips nos mesmos 2 pinos). Uma placa de 16 relés inteira cabe em dois pinos.
- Tirar a estação de dentro do Sabiá (Sabiá Lite) libera os pinos do pluviômetro, do anemômetro e dos sensores de clima.

## A decidir

- Placa do Ninho (ESP32 + módulo LoRa, ou placa pronta com LoRa e antena).
- Protocolo completo: pareamento, endereços, confirmação e criptografia simples.
- Alcance real do LoRa na roça (teste antes de comprar tudo).
- Numeração de versões entre os projetos.
