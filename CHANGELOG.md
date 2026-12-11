# Changelog

## [0.1] - em desenvolvimento

### Adicionado
- Estrutura inicial e documentação do projeto.
- Firmware do protótipo v0.1 para ESP32-C6 (e C3): deep sleep, leitura do sensor capacitivo, histórico de 60 dias, Wi-Fi por ímã, botão e janelas, e página local com estado do solo, gráfico, CSV e ajustes.
- Testes da lógica (calibração, estados, janelas e histórico).

### Alterado
- Sensor padrão passa a ser o resistivo com sonda anticorrosiva: sonda energizada só ~80 ms por leitura e calibração padrão própria. O capacitivo continua com `-DJDB_SENSOR_CAPACITIVO`.
- RTC DS3231: a hora é conferida a cada acordada e gravada quando o celular acerta o relógio. O módulo só recebe energia durante a leitura.

### Alterado (página no celular)
- Página no padrão do Sabiá: mesma logo, guias embaixo (Painel, Histórico, Ajustes) e ajustes em grupos que abrem e fecham, com barra "Salvar".
- Estado do solo num cartão comum: só a palavra (ex.: "Encharcado") com cor no selo e na barra.
- Gráfico com Hoje, 7 dias e Mês; aba Histórico com mínimo, média e máximo por dia.
- Ajustes lembram o celular: o token fica gravado na placa e só muda com a senha.
- Wi-Fi por faixa de horário ("das 7h às 9h") no lugar de "início + duração"; a rede não desliga no meio da faixa.
- Campos não estouram mais a largura da tela.

### Adicionado (rede)
- Wi-Fi da casa (Ajustes > Rede): o ESP entra na rede da casa junto com a rede própria e responde em `joaodebarro.local`. Nome e senha ficam na NVS, fora da Config.

### Adicionado (testes)
- Conversão de data para segundos e de volta (`Data.h`), com testes.
