# Changelog

## [0.1] - em desenvolvimento

### Corrigido (24/12/2026)
- Guias de montagem: a bateria entra pelo regulador HT7833 no pino **3V3** (não no 5V), e o divisor é de 100 kΩ + 100 kΩ com 1 µF.
- O firmware publicado agora dorme: o modo bancada saiu do `platformio.ini` e virou um interruptor em Ajustes, desligado de fábrica.
- Os pedidos automáticos do Ninho não mantêm mais o Wi-Fi ligado.
- Fio solto não vira leitura boa: sensor sem sinal ou sonda solta aparece como aviso e não vale para a rega.
- A leitura chega ao Ninho mesmo sem LoRa (ESP-NOW, testando canal por canal).
- Bateria fraca: abaixo de 3,50 V pula as faixas de horário; abaixo de 3,40 V não liga Wi-Fi nem rádio.
- Dois sensores não se misturam mais: cada um tem o endereço `joaodebarro-<número>.local`.
- Sem senha não dá mais para reiniciar a placa pelo envio de firmware nem mudar a hora de quem já está certo; arquivo de outro módulo é recusado.
- Compilação automática: versão da ferramenta fixada, C3 conferida e mudanças em `comum/` também disparam.
- Rótulos ligados aos campos de horário e dos pinos do LoRa.
- Leitura com defeito aparece na tela, mas não entra no histórico, no CSV nem no Drive.
- O acerto de relógio que vem do Ninho não bagunça mais o horário da próxima leitura.
- Depois de desligar, a numeração das mensagens começa num número qualquer (o Ninho não a confunde com repetida).
- **Ao atualizar:** o endereço passa a ser `joaodebarro-<número>.local` e o sensor sem nome passa a se chamar
  "Sensor <número>". No Ninho, guarde a senha de novo e apague a entrada antiga; no Sabiá Lite, escolha o sensor
  de novo em cada setor.
- Painel do Drive: também lê os limites quando quem grava é o script único do sítio (documentado em `docs/drive.md`).

### Mudado (13/12/2026)
- Página pronta para aparecer dentro do Ninho: endereços relativos ("./api/...", funcionam direto e pelo Ninho em
  `/m/<n>/`) e `?embutido` no endereço mostra só os Ajustes, sem menu. O Ninho usa isso em Ajustes de cada módulo,
  com a mesma tela daqui, em vez de um formulário próprio.
- Modo demonstração: aberta direto do computador, a página mostra dados de exemplo (e a tela de Ajustes aparece
  na demonstração do Ninho).

### Adicionado
- Estrutura inicial e documentação do projeto.
- Firmware do protótipo v0.1 para ESP32-C6 (e C3): deep sleep, leitura do sensor capacitivo, histórico de 60 dias, Wi-Fi por ímã, botão e janelas, e página local com estado do solo, gráfico, CSV e ajustes.
- Testes da lógica (calibração, estados, janelas e histórico).

### Alterado
- Sensor padrão passa a ser o resistivo com sonda anticorrosiva: sonda energizada só ~80 ms por leitura e calibração padrão própria. O capacitivo continua com `-DJDB_SENSOR_CAPACITIVO`.
- RTC DS3231: a hora é conferida a cada acordada e gravada quando o celular acerta o relógio. O módulo só recebe energia durante a leitura.

### Alterado (painel na nuvem)
- Gráficos de umidade (página da placa e painel do Drive) com uma linha colorida em cada limite e o nome da faixa no canto, como na Raks.
- Painel do Drive com as faixas de cor da umidade (encharcado, ideal, atenção, crítico) no fundo do gráfico, usando os limites da placa, que ela manda junto com as leituras (aba "limites" da planilha).
- Ajustes → Registro e nuvem mostra a última tentativa de envio (enviadas, nada a enviar ou o motivo da falha) e quantas leituras estão sem data certa.
- Abrir o endereço do script que recebe já cria a pasta `JOAO DE BARRO` e a planilha do mês no Drive.
- O painel explica o que conferir quando ainda não há dados, e recusa envio da placa com um aviso claro se o endereço colado for o dele.
- A placa mostra no cartão "Nuvem" o motivo que o script deu quando o envio falha.
- Painel do Google Drive no mesmo desenho do painel do Sabiá: gráficos com curva suave e valor ao passar o dedo, Dia com as 24 horas, Mês com todos os dias, previsão do tempo, cartões e tabela por dia. Novo gráfico da bateria.

### Alterado (barra lateral no computador)
- Barra lateral fica parada ao rolar a página, como no Sabiá.
- Logo e nome no mesmo tamanho do Sabiá, com o nome em duas linhas ("JOÃO DE" / "BARRO").
- Letra de Painel, Histórico e Ajustes um pouco maior.

### Alterado (página no celular)
- Página no padrão do Sabiá: mesma logo, guias embaixo (Painel, Histórico, Ajustes) e ajustes em grupos que abrem e fecham, com barra "Salvar".
- Estado do solo num cartão comum: só a palavra (ex.: "Encharcado") com cor no selo e na barra.
- Gráfico com Hoje, 7 dias e Mês; aba Histórico com mínimo, média e máximo por dia.
- Ajustes lembram o celular: o token fica gravado na placa e só muda com a senha.
- Wi-Fi por faixa de horário ("das 7h às 9h") no lugar de "início + duração"; a rede não desliga no meio da faixa.
- Campos não estouram mais a largura da tela.

### Adicionado (rede)
- Wi-Fi da casa (Ajustes > Rede): o ESP entra na rede da casa junto com a rede própria e responde em `joaodebarro.local`. Nome e senha ficam na NVS, fora da Config.

### Alterado (igual ao Sabiá no computador)
- Computador: barra lateral com a logo e a navegação, página na largura toda. Logo do Sabiá com fundo transparente.
- Gráfico de umidade: Dia, Semana e Mês com ‹ › para andar entre os períodos; no computador ocupa a largura toda, com marca a cada hora no dia.
- Ajustes: Data e hora (NTP, fuso, hora do aparelho), Rede (Wi-Fi da casa, senha e rede própria sempre ligada), Registro e nuvem, Segurança e Sistema (exportar, importar, restaurar padrão, reiniciar, escolher o firmware) no padrão do Sabiá.

### Adicionado (nuvem)
- Envio das leituras ao Google Drive por Apps Script (`tools/drive`), com painel na web (`tools/painel-drive`). No campo, a placa entra só no Wi-Fi da casa no intervalo, envia e volta a dormir.
- Hora pela internet (NTP) quando conectada no Wi-Fi da casa; grava no DS3231.

### Adicionado (testes)
- Conversão de data para segundos e de volta (`Data.h`), com testes.
