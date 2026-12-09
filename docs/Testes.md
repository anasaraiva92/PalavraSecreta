# Testes e validação — PalavraSecreta

Autora: Ana Rita Saraiva.

Data de referência documental: 9 de dezembro de 2026.

## 1. Objetivos

A estratégia de testes do PalavraSecreta procura verificar as regras do jogo, a integridade dos dados, a acessibilidade, a recuperação de resultados e a estabilidade da aplicação.

Os testes são organizados em campanhas unitárias, de integração, de comunicação com tecnologias de apoio e de validação prática.

## 2. Ambiente de validação

- Plataforma: Windows x64.
- Linguagem: C11.
- Compilador: GCC 15.2.0 através de MinGW-w64.
- Automatização: Windows PowerShell.
- Leitor de ecrã utilizado nas sessões práticas: NVDA.

Os testes foram executados em ambientes independentes, evitando alterações aos dados do projeto principal.

## 3. Metodologia

A metodologia adotada inclui:

1. Inventário dos ficheiros e cálculo de hashes SHA-256.
2. Preparação de ambientes independentes.
3. Compilação dos módulos com validação de avisos e erros.
4. Compilação dos programas de testes.
5. Preparação dos argumentos e dados necessários.
6. Execução e recolha dos códigos de saída.
7. Recolha das mensagens de aprovação, falha e testes ignorados.
8. Investigação das ocorrências inesperadas.
9. Repetição dirigida apenas dos testes afetados.
10. Verificação da integridade dos ambientes protegidos.

## 4. Organização dos testes

O projeto contém 64 fontes de testes C, distribuídas por 34 fontes unitárias e 30 fontes de integração.

Os primeiros 62 programas de testes foram compilados utilizando uma biblioteca estática constituída pelos 47 módulos da aplicação que não contêm o ponto de entrada principal.

As duas fontes adicionais destinam-se especificamente ao módulo de estilos e à validação dos atributos da consola.

## 5. Inventário dos testes unitários

| Ficheiro | Categoria |
| --- | --- |
| test_dictionary.c | Unitário |
| test_display.c | Unitário |
| test_duo.c | Unitário |
| test_duoplay.c | Unitário |
| test_game.c | Unitário |
| test_hangman.c | Unitário |
| test_history.c | Unitário |
| test_history_matchid.c | Unitário |
| test_historyfile.c | Unitário |
| test_historyfile_v2.c | Unitário |
| test_historyfilter.c | Unitário |
| test_historymenu.c | Unitário |
| test_historyview.c | Unitário |
| test_input.c | Unitário |
| test_matchid.c | Unitário |
| test_pathguard.c | Unitário |
| test_pathguard_reparse.c | Unitário |
| test_pathguard_reserved.c | Unitário |
| test_pending.c | Unitário |
| test_round.c | Unitário |
| test_scorefile.c | Unitário |
| test_scores.c | Unitário |
| test_scoretransaction.c | Unitário |
| test_scoretransition.c | Unitário |
| test_scoreview.c | Unitário |
| test_secret.c | Unitário |
| test_sessionlock.c | Unitário |
| test_solo.c | Unitário |
| test_style.c | Unitário |
| test_style_console.c | Unitário |
| test_training.c | Unitário |
| test_ui.c | Unitário |
| test_unicode.c | Unitário |
| test_wordview.c | Unitário |

## 6. Inventário dos testes de integração

| Ficheiro | Categoria |
| --- | --- |
| test_applicationguard.c | Integração |
| test_applicationguard_competitive.c | Integração |
| test_competition.c | Integração |
| test_dictionary_data.c | Integração |
| test_duocommit.c | Integração |
| test_duocommit_recovery.c | Integração |
| test_duocompetition.c | Integração |
| test_duorecord.c | Integração |
| test_duosession.c | Integração |
| test_history_consultation.c | Integração |
| test_historycommit.c | Integração |
| test_historymigration.c | Integração |
| test_historyrecord.c | Integração |
| test_historyrecovery.c | Integração |
| test_modalities.c | Integração |
| test_modalities_matchid.c | Integração |
| test_pathguard_junction.c | Integração |
| test_pathguard_records.c | Integração |
| test_resultbuffer.c | Integração |
| test_resultbuffer_messages.c | Integração |
| test_round_display.c | Integração |
| test_sessionlock_processes.c | Integração |
| test_solocommit.c | Integração |
| test_startuprecovery.c | Integração |
| test_startuprecovery_extended.c | Integração |
| test_startuprecovery_temporaries.c | Integração |
| test_trainingcommit.c | Integração |
| test_trainingcommit_guard.c | Integração |
| test_trainingrecord.c | Integração |
| test_transactioncommit.c | Integração |

## 7. Áreas funcionais verificadas

- Motor do jogo, tentativas, pistas, vitórias, derrotas e abandono.
- Dicionários, categorias, dificuldades e processamento Unicode.
- Modos de apresentação e representação da palavra.
- Modalidades individual, treino e dois jogadores.
- Histórico, filtros, registos e migração de formatos.
- Pontuações e transações.
- Proteção de caminhos e exclusividade de execução.
- Resultados pendentes e recuperação de gravações.
- Estilos da consola e funcionamento sem cores.

## 8. Primeira campanha de execução

Foram inicialmente preparados 55 programas que não necessitavam de argumentos externos.

A primeira execução apresentou uma dificuldade na recolha dos códigos de saída dos processos. A ausência desses códigos originou classificações incorretas no relatório de execução.

O mecanismo foi corrigido utilizando System.Diagnostics.Process, com recolha explícita do código de saída, leitura assíncrona das saídas e controlo do tempo de execução.

Foi também preparado o ambiente necessário ao teste de junctions, incluindo os diretórios e ficheiros esperados pelo programa de testes.

Após a correção, foram registadas 4143 verificações aprovadas, sem falhas funcionais internas. Um teste permaneceu incompleto devido às permissões do Windows.

## 9. Validação de ligações simbólicas

O teste test_pathguard_reparse.c necessita de criar ligações simbólicas para verificar a proteção dos caminhos.

A execução normal registou 11 verificações aprovadas e quatro operações ignoradas devido ao erro Windows 1314, relativo à ausência de privilégios necessários.

O código de saída 2 indicava uma execução incompleta, e não uma falha funcional demonstrada no código C.

O teste foi posteriormente executado num ambiente isolado com privilégios elevados, obtendo 24 verificações aprovadas, nenhuma falha e nenhuma operação ignorada.

Não foram efetuadas alterações permanentes ao modo de programador ou às permissões do Windows.

Para evitar duplicações, as 11 verificações iniciais foram substituídas pelas 24 verificações da execução completa.

O total definitivo desta campanha é de 4156 verificações aprovadas.

## 10. Testes com requisitos especiais

Sete programas necessitaram de preparação adicional de dados, argumentos ou processos auxiliares.

| Teste | Verificações aprovadas |
| --- | ---: |
| test_dictionary | 80 |
| test_dictionary_data | 71 |
| test_solo | 68 |
| test_training | 87 |
| test_pending | 54 |
| test_historycommit | 60 |
| test_sessionlock_processes | 49 |
| Total | 469 |

Os testes especiais terminaram com código de saída zero, sem falhas, operações ignoradas ou tempos de execução excedidos.

## 11. Validação dos dicionários

O dicionário original foi preservado e utilizado nos testes que necessitavam dos seus dados específicos.

O dicionário expandido contém 1790 entradas válidas e únicas, distribuídas por 12 categorias. A campanha confirmou a preservação das palavras válidas do dicionário original.

Foram verificadas a seleção por categoria, a seleção por dificuldade e a inicialização das modalidades que dependem do dicionário.

## 12. Testes de estilos

A fonte test_style.c foi compilada em duas variantes: implementação Windows e implementação genérica.

Foram executados seis cenários, considerando a ausência de NO_COLOR e os valores 1 e 0 desta variável.

Cada cenário registou 136 verificações aprovadas, totalizando 816 verificações.

Os testes abrangem argumentos inválidos, estilos disponíveis, saídas redirecionadas, texto formatado, caracteres portugueses e ausência de sequências ANSI introduzidas pelo módulo.

## 13. Testes da consola Windows

A fonte test_style_console.c utiliza um buffer de consola independente para verificar os atributos dos caracteres e a reposição dos atributos anteriores.

Foram validados 13 cenários, incluindo os cinco estilos, fundos específicos, cores desativadas, vídeo invertido e a variável NO_COLOR.

A campanha registou 206 verificações aprovadas e nenhuma falha.

O total combinado dos testes de estilos é de 1022 verificações. As repetições da mesma campanha não são contabilizadas como novas verificações.

## 14. Comunicação com NVDA

Foi realizada uma campanha independente para verificar o carregamento da biblioteca NVDA Controller Client, a disponibilidade das funções exportadas e a comunicação com o leitor de ecrã.

Foram registadas 12 verificações aprovadas e nenhuma falha. A utilizadora confirmou a qualidade das mensagens de voz do teste específico de comunicação.

A presença da interface Braille foi confirmada tecnicamente, mas não foi validada com equipamento Braille físico.

## 15. Sessões práticas e evidências visuais

As cinco sessões práticas abrangeram menus, configuração, modo individual, treino, competição e dois jogadores.

Estas sessões registaram 113 validações técnicas aprovadas e encerramento normal dos processos.

Foram consolidadas 20 capturas visuais para documentar a apresentação com cores e sem cores.

As validações técnicas e as capturas não constituem, por si só, uma confirmação da qualidade auditiva de todas as funcionalidades.

## 16. Compilação e execução definitivas

A compilação oficial definitiva foi concluída em 8 de dezembro de 2026.

- Módulos compilados: 48.
- Avisos de compilação: 0.
- Erros de compilação: 0.
- Arquitetura: x64.
- Validações técnicas da compilação: 40 aprovadas.
- Validações técnicas da execução rápida: 36 aprovadas.
- Código de saída da execução rápida: 0.

O executável definitivo possui 476158 bytes.

SHA-256: 3FB0B3C2CCEC9D1643A7E1FFAC4124E70846A87740668B13FFEF6853D81D6377.

A bateria funcional foi realizada antes da compilação definitiva. O executável definitivo foi posteriormente submetido a uma verificação rápida de arranque e encerramento, sem repetir todas as partidas.

## 17. Resultados consolidados

| Campanha | Verificações aprovadas |
| --- | ---: |
| Primeira campanha após correções | 4156 |
| Testes especiais | 469 |
| Testes unitários de estilos | 816 |
| Testes de atributos da consola | 206 |
| Total funcional | 5647 |
| Comunicação NVDA | 12 |
| Total funcional e comunicação | 5659 |

As campanhas funcionais finais não apresentaram falhas nem testes ignorados.

As validações técnicas de preparação, compilação, integridade e sessões práticas são contabilizadas separadamente.

Os números representam verificações individuais, e não 5659 programas de testes distintos.

## 18. Reprodução dos testes

Para reproduzir as campanhas, é necessário preparar o compilador GCC, os cabeçalhos, os módulos da aplicação e os programas de testes.

Os programas devem ser executados em diretórios independentes, com os dados e argumentos específicos de cada teste.

Os testes de processos auxiliares e de ligações simbólicas exigem preparação adicional. Não se recomenda executar indiscriminadamente toda a bateria com privilégios de administrador.

O script oficial Compilar.ps1 destina-se à compilação da aplicação. A reprodução integral das campanhas de testes exige também a preparação dos respetivos ambientes e argumentos.

Não é disponibilizado nesta fase um comando único de execução de toda a bateria.

## 19. Limitações e trabalho futuro

- Algumas confirmações auditivas relativas ao histórico, filtros e classificações permanecem pendentes.
- A identificação inequívoca das modalidades de dois jogadores nos registos permanece por verificar.
- Não foi validada uma linha Braille física.
- Não foi realizada uma certificação formal de acessibilidade.
- Não foi produzida uma medição quantitativa da cobertura de código.
- Não foi realizada uma validação multiplataforma completa.

Os resultados apresentados não devem ser interpretados como uma garantia de ausência absoluta de defeitos.

## 20. Preservação das evidências

Os relatórios técnicos, inventários CSV, hashes e capturas foram preservados localmente durante o desenvolvimento.

As evidências internas devem ser analisadas antes de qualquer publicação, evitando a divulgação de caminhos pessoais, nomes de utilizadores, históricos de partidas ou outros dados privados.

## 21. Documentação relacionada

- [Documentação técnica](DocumentacaoTecnica.md).
- [Manual do utilizador](ManualUtilizador.md).
- [Acessibilidade](Acessibilidade.md).

A estratégia de manutenção deve preservar a execução isolada, a rastreabilidade dos resultados e a distinção entre validações automatizadas e avaliações humanas.

## Compilação independente e acessibilidade NVDA - 9 de dezembro de 2026

A compilação do PalavraSecreta não exige a presença da biblioteca nvdaControllerClient.dll. O script Compilar.ps1 cria automaticamente a pasta build quando esta não existe.

Quando a biblioteca está presente, o script verifica o SHA-256 da versão anteriormente validada. Uma biblioteca com hash diferente é rejeitada. O script também impede a substituição acidental de um executável existente.

A compilação foi validada com e sem a biblioteca NVDA: 48 módulos, arquitetura x64, zero avisos e zero erros.

O jogo iniciou e terminou normalmente sem a biblioteca. Contudo, a leitura das opções da consola pelo NVDA não foi aprovada no ambiente de teste utilizado.

Com a biblioteca validada e o NVDA em execução, foram aprovadas cinco verificações manuais: arranque, mensagem inicial, leitura do menu principal, repetição através de R e encerramento.

A biblioteca é necessária para a comunicação direta com o NVDA e para reproduzir a experiência auditiva validada neste ambiente. Estes resultados não constituem uma certificação integral de acessibilidade.

A redistribuição pública da biblioteca NVDA continua pendente. A biblioteca não integra o conjunto de ficheiros destinado à publicação do código-fonte.

Esta atualização prevalece sobre eventuais instruções anteriores que apresentem a biblioteca NVDA ou a existência prévia da pasta build como requisitos obrigatórios de compilação.

A campanha complementar registou 47 validações técnicas aprovadas na compilação independente e 28 validações técnicas e cinco verificações manuais aprovadas no teste com a biblioteca. O teste anterior sem biblioteca registou uma falha manual de leitura. Estes resultados são adicionais e não alteram a contagem histórica das 5647 verificações funcionais e das 12 verificações de comunicação NVDA.
