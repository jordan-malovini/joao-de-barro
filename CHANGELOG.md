# Changelog

## [0.1] - em desenvolvimento

### Adicionado
- Estrutura inicial e documentação do projeto.
- Firmware do protótipo v0.1 para ESP32-C6 (e C3): deep sleep, leitura do sensor capacitivo, histórico de 60 dias, Wi-Fi por ímã, botão e janelas, e página local com estado do solo, gráfico, CSV e ajustes.
- Testes da lógica (calibração, estados, janelas e histórico).

### Alterado
- Sensor padrão passa a ser o resistivo com sonda anticorrosiva: sonda energizada só ~80 ms por leitura e calibração padrão própria. O capacitivo continua com `-DJDB_SENSOR_CAPACITIVO`.
- RTC DS3231: a hora é conferida a cada acordada e gravada quando o celular acerta o relógio. O módulo só recebe energia durante a leitura.

### Adicionado (testes)
- Conversão de data para segundos e de volta (`Data.h`), com testes.
