# Arquitetura

## Papéis

| Papel | Energia | Rádio | Função |
|---|---|---|---|
| Nó sensor | solar + bateria | dorme quase o tempo todo | mede e envia |
| Repetidor | solar + bateria maior | sempre ouvindo | recebe e repassa |
| Receptor | tomada (primeira versão) | sempre ouvindo | carimba a hora, guarda e mostra |

A ideia é o mesmo código servir para nó e repetidor, mudando a configuração.

## Troca de mensagens

**Plano, para quando o LoRa estiver em uso.** Hoje o firmware manda a leitura (ESP-NOW e LoRa) sem esperar confirmação.

1. O nó acorda e mede.
2. Escuta o canal; se estiver ocupado, espera um tempo aleatório.
3. Envia e aguarda a confirmação (ACK).
4. Sem ACK, tenta de novo, no máximo 3 vezes.
5. Volta a dormir.

Com o repetidor sempre ligado não há necessidade de sincronização.

## Pacote (rascunho, ainda a fechar)

| Campo | Para quê |
|---|---|
| ID do nó | identificar o local (cadastrado no receptor) |
| número da leitura | descartar repetidos |
| idade da leitura | descontar o atraso de um reenvio; o receptor calcula a hora |
| umidade por nível (1 ou 2) | a medição |
| tensão da bateria | saúde do nó |
| próximo despertar | reservado para um repetidor que durma |

## Receptor

- RTC próprio e cartão SD.
- Página própria; envio ao Sabiá como opção.
- Versão sem tomada (futura): Wi-Fi ligado só em janelas, placa e bateria maiores.

## Repetidor que dorme (futuro)

Janelas combinadas: junto do ACK vai o tempo até o próximo despertar, com folga para o erro do relógio. Um nó que se perder fica escutando até se achar.
