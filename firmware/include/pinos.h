// Mapa de pinos do JOÃO DE BARRO.
//
// Placa do protótipo: ESP32-C6. A ESP32-C3 SuperMini fica como alternativa.
//
// Regras para escolher pinos:
//  - sensor e bateria precisam de pino com ADC1 (o ADC2 não funciona com Wi-Fi);
//  - o pino de acordar precisa ser um pino que acorda do deep sleep
//    (C6: LP GPIO 0 a 7; C3: GPIO 0 a 5);
//  - evitar pinos de boot (C6: 8, 9, 15; C3: 2, 8, 9).
#pragma once

#include <stdint.h>

#if defined(JDB_PLACA_C3)
constexpr uint8_t PINO_SENSOR = 3;        // saída AOUT do sensor capacitivo (ADC1_CH3)
constexpr uint8_t PINO_BATERIA = 1;       // meio do divisor 100 kΩ + 100 kΩ (ADC1_CH1)
constexpr uint8_t PINO_LIGA_SENSOR = 10;  // alimenta o sensor só durante a leitura
constexpr uint8_t PINO_ACORDAR = 5;       // reed switch + botão, em paralelo, para o GND
constexpr uint8_t PINO_SDA = 6;           // RTC DS3231
constexpr uint8_t PINO_SCL = 7;
constexpr uint8_t PINO_LIGA_RTC = 4;      // VCC do DS3231, ligado só para ler/gravar a hora
constexpr int8_t PINO_LED = 8;            // LED azul da SuperMini (liga em LOW)
constexpr bool LED_LIGA_EM_BAIXO = true;
#else  // ESP32-C6 (padrão)
constexpr uint8_t PINO_SENSOR = 2;        // ADC1_CH2
constexpr uint8_t PINO_BATERIA = 3;       // ADC1_CH3
constexpr uint8_t PINO_LIGA_SENSOR = 19;
constexpr uint8_t PINO_ACORDAR = 1;       // LP GPIO1
constexpr uint8_t PINO_SDA = 6;           // RTC DS3231
constexpr uint8_t PINO_SCL = 7;
constexpr uint8_t PINO_LIGA_RTC = 20;     // VCC do DS3231, ligado só para ler/gravar a hora
constexpr int8_t PINO_LED = -1;           // -1 = sem LED (no DevKitC o LED é RGB, no GPIO 8)
constexpr bool LED_LIGA_EM_BAIXO = false;
#endif

// Rádio LoRa SX1262 (OPCIONAL, docs/hardware.md). Padrão do firmware; dá para trocar em Ajustes > Rádio LoRa.
// Só na C6: a C3 SuperMini não tem 7 pinos livres (fica sem rádio, -1).
// C6: evitados 8, 9, 15 (boot), 12, 13 (USB), 16, 17 (serial UART0) e 24 a 30 (flash).
#if defined(JDB_PLACA_C3)
constexpr int8_t PINO_LORA_SCK = -1, PINO_LORA_MOSI = -1, PINO_LORA_MISO = -1, PINO_LORA_CS = -1;
constexpr int8_t PINO_LORA_DIO1 = -1, PINO_LORA_BUSY = -1, PINO_LORA_RESET = -1;
#else
constexpr int8_t PINO_LORA_SCK = 21;
constexpr int8_t PINO_LORA_MOSI = 18;
constexpr int8_t PINO_LORA_MISO = 22;
constexpr int8_t PINO_LORA_CS = 23;
constexpr int8_t PINO_LORA_DIO1 = 5;   // LP GPIO: no futuro, o rádio pode acordar a placa
constexpr int8_t PINO_LORA_BUSY = 4;
constexpr int8_t PINO_LORA_RESET = 14;
#endif

// Divisor da bateria: 100 kΩ em cima e 100 kΩ embaixo (gasta ~21 µA), com 1 µF no pino.
// Qualquer par de resistores iguais serve: o firmware só usa a proporção de 1 para 2.
constexpr float DIVISOR_BATERIA = 2.0f;

// Tipo de sensor de solo.
//  - Padrão: resistivo com sonda anticorrosiva (módulo com LM393, saída AO).
//    Ligue a saída AO no PINO_SENSOR; a saída DO não é usada.
//  - Capacitivo v1.2/v2.0: compile com -DJDB_SENSOR_CAPACITIVO.
// Nos dois, a tensão sobe quando o solo seca.
#if defined(JDB_SENSOR_CAPACITIVO)
constexpr uint32_t ESPERA_SENSOR_MS = 200;  // o oscilador do capacitivo demora a firmar
constexpr uint16_t SECO_PADRAO_mV = 2600;
constexpr uint16_t MOLHADO_PADRAO_mV = 1100;
#else
// Resistivo: a leitura firma rápido. Quanto menos tempo a sonda fica
// energizada, menos ela corrói (48 leituras x ~80 ms = ~4 s por dia).
constexpr uint32_t ESPERA_SENSOR_MS = 40;
constexpr uint16_t SECO_PADRAO_mV = 3100;
constexpr uint16_t MOLHADO_PADRAO_mV = 1300;
#endif
