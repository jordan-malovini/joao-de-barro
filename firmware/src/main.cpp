// JOÃO DE BARRO - medidor de umidade do solo com ESP32-C6 (ou C3).
//
// Ciclo de vida:
//  1. acorda (timer, ímã/botão ou ligou a bateria);
//  2. se é hora, mede a umidade, guarda a leitura e manda ao Ninho pelo rádio;
//  3. decide se liga o Wi-Fi:
//       - ímã ou botão: liga por config.tempo_ap_min;
//       - dentro de uma janela fixa: liga até o fim da janela;
//       - acabou de ligar a bateria: liga por config.tempo_ap_min (instalação);
//       - modo bancada (Ajustes): fica sempre ligado e nunca dorme;
//  4. no intervalo do envio à nuvem, entra só no Wi-Fi da casa e envia;
//  5. sem Wi-Fi, volta a dormir até a próxima leitura ou a próxima janela.
//     Com Wi-Fi, o loop atende a página, continua medindo no intervalo e
//     dorme quando a rede desliga.
//
// Bateria fraca: abaixo de 3,50 V as janelas fixas são puladas; abaixo de 3,40 V
// nem o ímã liga o Wi-Fi (só mede e dorme). O HT7833 perde até 0,5 V a 500 mA
// (datasheet): com menos que isso, os picos do Wi-Fi levam os 3,3 V perto do
// mínimo do ESP. Sem o divisor ligado (leitura abaixo de 2,5 V) nada é cortado.
// Se a placa reiniciou porque a tensão caiu, ela só mede e volta a dormir, para
// não ficar ligando o rádio e caindo de novo.

#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <esp_system.h>
#include <time.h>
#if SOC_RTCIO_INPUT_OUTPUT_SUPPORTED
#include <driver/rtc_io.h>
#endif

#include "pinos.h"
#include "Acordar.h"
#include "sistema.h"

using namespace jdb;

// Próxima leitura, no relógio do sistema (continua contando no deep sleep).
RTC_DATA_ATTR static uint32_t proximaLeitura = 0;
// Leituras extras pedidas pelo Ninho, antes das regas (lib/Medicao/src/Acordar.h)
RTC_DATA_ATTR static LeiturasExtras extras_;
// A placa reiniciou porque a tensão caiu: nesta acordada não liga o rádio nem o Wi-Fi.
static bool caiuATensao = false;

static Leitura medirSeForHora(bool forcar) {
  const uint32_t agora = static_cast<uint32_t>(time(nullptr));
  const bool extra = vencerExtras(extras_, agora);
  if (!forcar && !extra && agora < proximaLeitura) return Leitura{};
  const Leitura l = medir();
  registrar(l);
  // Antes do rádio: a resposta do Ninho pode acertar o relógio, e a próxima leitura anda junto.
  proximaLeitura = agora + config.intervalo_min * 60u;
  // O Ninho recebe (ESP-NOW ou LoRa) e responde com a hora e a leitura antes da rega
  if (!caiuATensao && bateriaPermite(l.bateria_mV, BATERIA_SEM_WIFI_mV)) radioMandarLeitura(l);
  Serial.printf("[leitura] %u mV -> %.1f %% (%s), bateria %u mV\n", l.bruto_mV, l.umidade,
                nomeEstado(l.estado), l.bateria_mV);
  return l;
}

static void configurarPinoAcordar() {
  // Ímã (reed switch) e botão ficam em paralelo, ligando o pino ao GND.
  // O pull-up interno do pino basta; um resistor externo de 100 kΩ é opcional.
#if defined(JDB_PLACA_C3)
  gpio_pullup_en(static_cast<gpio_num_t>(PINO_ACORDAR));
  esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(1ULL << PINO_ACORDAR, ESP_GPIO_WAKEUP_GPIO_LOW);
#else
  rtc_gpio_pullup_en(static_cast<gpio_num_t>(PINO_ACORDAR));
  rtc_gpio_pulldown_dis(static_cast<gpio_num_t>(PINO_ACORDAR));
  esp_sleep_enable_ext1_wakeup_io(1ULL << PINO_ACORDAR, ESP_EXT1_WAKEUP_ANY_LOW);
#endif
}

static bool acordouPeloBotao(esp_sleep_wakeup_cause_t causa) {
  return causa == ESP_SLEEP_WAKEUP_GPIO || causa == ESP_SLEEP_WAKEUP_EXT1;
}

[[noreturn]] static void dormir() {
  desligarRede();
  radioDormir();
  descarregarPendentes();  // não perde leituras se a bateria acabar no sono

  const uint32_t agora = static_cast<uint32_t>(time(nullptr));
  const uint32_t acordar = proximoAcordar(extras_, proximaLeitura);
  uint32_t espera = acordar > agora ? acordar - agora : 1;

  if (horaValida() && bateriaPermite(lerBateria(), BATERIA_SEM_JANELAS_mV)) {
    const uint32_t ateJanela =
        segundosAteProximaJanela(config.janelas, MAX_JANELAS, segundosDoDiaLocal());
    if (ateJanela < espera) espera = ateJanela;
  }
  if (espera < 1) espera = 1;

  // Espera o botão ser solto, senão acorda na mesma hora.
  pinMode(PINO_ACORDAR, INPUT_PULLUP);
  const uint32_t inicio = millis();
  while (digitalRead(PINO_ACORDAR) == LOW && millis() - inicio < 3000) delay(10);

  Serial.printf("[sono] dormindo %u s\n", espera);
  Serial.flush();
  configurarPinoAcordar();
  esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(espera) * 1000000ULL);
  esp_deep_sleep_start();
}

// Envio ao Google Drive sem ninguém por perto: no intervalo escolhido, entra
// só no Wi-Fi da casa (se alcançar), envia e desliga. Leva alguns segundos.
static void enviarNoCampo() {
  if (!nuvemNaHora() || !extras.casa_nome[0]) return;
  if (conectarSoCasa(15000)) {
    if (extras.ntp) acertarPelaInternet();
    nuvemEnviar();
  } else {
    nuvemEnviar();  // só anota a tentativa ("sem Wi-Fi da casa") para não insistir
  }
  desligarSoCasa();
}

void setup() {
  setCpuFrequencyMhz(80);  // basta para medir; o Wi-Fi funciona em 80 MHz
  Serial.begin(115200);
  if (PINO_LED >= 0) {
    pinMode(PINO_LED, OUTPUT);
    digitalWrite(PINO_LED, LED_LIGA_EM_BAIXO ? HIGH : LOW);
  }

  const esp_sleep_wakeup_cause_t causa = esp_sleep_get_wakeup_cause();
  caiuATensao = esp_reset_reason() == ESP_RST_BROWNOUT;
  const bool primeiraVez = causa == ESP_SLEEP_WAKEUP_UNDEFINED && !caiuATensao;
  carregarConfig();
  // O relógio interno do ESP adianta ou atrasa minutos por dia no deep sleep.
  // O DS3231 corrige a cada acordada (~10 ms com ele ligado).
  sincronizarComRtc();

  medirSeForHora(primeiraVez);
  if (caiuATensao) dormir();

  // Quem acabou de ligar a placa sempre consegue entrar, mesmo com a bateria lida
  // baixa (ou errada, sem o divisor). O botão e as janelas respeitam o corte.
  const uint16_t bateria = lerBateria();
  if (!primeiraVez && !bateriaPermite(bateria, BATERIA_SEM_WIFI_mV)) dormir();

  if (extras.bancada) {
    Serial.println("[bancada] Wi-Fi sempre ligado, sem dormir");
    iniciarRede(0, "bancada");
    return;
  }
  if (acordouPeloBotao(causa) || primeiraVez) {
    iniciarRede(config.tempo_ap_min * 60u, primeiraVez ? "ligou" : "botao");
    return;
  }
  if (horaValida() && bateriaPermite(bateria, BATERIA_SEM_JANELAS_mV)) {
    enviarNoCampo();
    const uint32_t resta =
        segundosRestantesNaJanela(config.janelas, MAX_JANELAS, segundosDoDiaLocal());
    if (resta > 0) {
      iniciarRede(resta, "janela");
      return;
    }
  }
  dormir();
}

void loop() {
  atenderRede();
  medirSeForHora(false);
  if (!redeAtiva()) {
    if (extras.bancada) iniciarRede(0, "bancada");  // nunca dorme na bancada
    else dormir();
  }
  delay(2);
}

// Chamado pela página quando o relógio é acertado: as leituras feitas antes,
// sem hora real, são corrigidas, e a próxima leitura anda junto.
namespace jdb {
Leitura medirAgora() { return medirSeForHora(true); }

void relogioAcertado(int64_t delta) {
  if (static_cast<int64_t>(proximaLeitura) + delta > 0) proximaLeitura += delta;
}

// O Ninho pede uma leitura num horário (pelo Wi-Fi em /api/acordar ou, com o LoRa, pelo rádio)
void pedirLeituraAs(uint32_t quando) {
  anotarExtra(extras_, quando, static_cast<uint32_t>(time(nullptr)));
}
uint32_t proximaLeituraExtra() { return extras_.em[0]; }
}  // namespace jdb
