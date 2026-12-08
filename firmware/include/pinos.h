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
constexpr uint8_t PINO_BATERIA = 1;       // meio do divisor 1 MΩ + 1 MΩ (ADC1_CH1)
constexpr uint8_t PINO_LIGA_SENSOR = 10;  // alimenta o sensor só durante a leitura
constexpr uint8_t PINO_ACORDAR = 5;       // reed switch + botão, em paralelo, para o GND
constexpr int8_t PINO_LED = 8;            // LED azul da SuperMini (liga em LOW)
constexpr bool LED_LIGA_EM_BAIXO = true;
#else  // ESP32-C6 (padrão)
constexpr uint8_t PINO_SENSOR = 2;        // ADC1_CH2
constexpr uint8_t PINO_BATERIA = 3;       // ADC1_CH3
constexpr uint8_t PINO_LIGA_SENSOR = 19;
constexpr uint8_t PINO_ACORDAR = 1;       // LP GPIO1
constexpr int8_t PINO_LED = -1;           // -1 = sem LED (no DevKitC o LED é RGB, no GPIO 8)
constexpr bool LED_LIGA_EM_BAIXO = false;
#endif

// Divisor da bateria: 1 MΩ em cima e 1 MΩ embaixo, com 100 nF no pino.
constexpr float DIVISOR_BATERIA = 2.0f;
