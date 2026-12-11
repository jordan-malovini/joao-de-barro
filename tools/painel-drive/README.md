# Painel na web, direto do Drive

Mesmo jeito do painel do Sabiá: abre por um link no celular ou no computador e lê as planilhas da pasta `JOAO DE BARRO` cada vez que a página é aberta. Usa o mesmo desenho do painel do Sabiá: Dia, Semana, Mês e Tudo com ‹ › para andar entre os períodos, previsão do tempo de 7 dias (Open-Meteo, a cidade fica guardada), cartões com a última leitura, média, menor e maior umidade e bateria, gráficos de umidade do solo e bateria (passe o dedo ou o mouse para ver o valor) e a tabela por dia. Com mais de um ponto de medição, aparece a escolha do ponto e uma linha de cor diferente para cada um.

## Instalar (uma vez)

Use a **mesma conta do Google** que recebe os dados.

1. Em [script.google.com](https://script.google.com), clique em **Novo projeto** e dê o nome `JOAO DE BARRO Painel`. É um projeto separado do que recebe os dados.
2. No `Código.gs`, apague tudo e cole o conteúdo de `Codigo.gs`.
3. Clique no **+** ao lado de "Arquivos", escolha **HTML** e dê o nome `Painel` (sem `.html`). Apague tudo e cole o conteúdo de `Painel.html`.
4. Salve e clique em **Implantar → Nova implantação → App da Web**.
5. "Executar como": **Eu**. "Quem pode acessar": **Somente eu**.
6. Autorize o acesso e abra o URL do app da Web. Salve nos favoritos.

## Cuidados

- Mantenha o acesso em **Somente eu**: com "Qualquer pessoa", quem tivesse o link veria os dados.
- Depois de mudar o código, publique em **Implantar → Gerenciar implantações → Editar → Nova versão**.
