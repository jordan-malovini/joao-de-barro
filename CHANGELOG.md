# Changelog

## [0.1] - em desenvolvimento

### Adicionado
- Estrutura inicial e documentação do projeto.
- Firmware do protótipo v0.1 para ESP32-C6 (e C3): deep sleep, leitura do sensor capacitivo, histórico de 60 dias, Wi-Fi por ímã, botão e janelas, e página local com estado do solo, gráfico, CSV e ajustes.
- Testes da lógica (calibração, estados, janelas e histórico).

### Alterado
- Sensor padrão passa a ser o resistivo com sonda anticorrosiva: sonda energizada só ~80 ms por leitura e calibração padrão própria. O capacitivo continua com `-DJDB_SENSOR_CAPACITIVO`.
