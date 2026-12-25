# João-de-Barro

Rede modular de sensores de umidade do solo por rádio, alimentada por placa solar, para a roça.

**Funciona sozinho.** Pode virar um módulo do [Sabiá](https://github.com/jordan-malovini/sabia) (controlador de irrigação), mas não depende dele.

## Estado

Protótipo v0.1: um ponto de medição com ESP32-C6, sem LoRa, com página local pelo Wi-Fi da placa. Com o [Ninho](https://github.com/jordan-malovini/ninho) por perto, cada leitura já vai para ele por ESP-NOW. Firmware em [`firmware/`](firmware/README.md), ainda não testado na placa. A rede LoRa abaixo é o próximo passo.

## Como funciona

```
[nó sensor] --LoRa--> [receptor]
[nó sensor] --LoRa--> [repetidor] --LoRa--> [receptor]
```

- Quantos nós forem necessários, cada um com seu ID.
- O nó dorme, acorda a cada 30 min (ajustável), mede, envia e volta a dormir.
- Cada nó tem relógio próprio (DS3231), e o Ninho manda a hora certa quando responde.

## Documentação

- [Arquitetura](docs/arquitetura.md)
- [Montagem do protótipo](docs/montagem.md)
- [Hardware](docs/hardware.md)
- [Consumo e energia](docs/consumo.md)
- [Comunicação com o Sabiá (proposta)](docs/comunicacao-sabia.md)
- [Ecossistema: Ninho, Sabiá, Bem-te-vi e João-de-Barro (ideia futura)](docs/ecossistema.md)
- [Decisões e pendências](docs/decisoes.md)
- [Diário de bordo](docs/diario/)

## Pastas

| Pasta | Conteúdo |
|---|---|
| `docs/` | documentação e diário |
| `firmware/` | código dos nós, repetidor e receptor |
| `hardware/` | esquemas e caixas |
| `tests/` | testes de bancada e de campo |
| `tools/` | ferramentas de apoio |
