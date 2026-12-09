# Documentação técnica — PalavraSecreta

## 1. Identificação do projeto

- Nome: PalavraSecreta.
- Autora: Ana Rita Saraiva.
- Linguagem: C, norma C11.
- Plataforma validada: Windows x64.
- Ambiente de desenvolvimento: GCC e MinGW-w64.
- Interface: aplicação de consola.
- Codificação: UTF-8.
- Data de referência técnica: 8 de dezembro de 2026.

## 2. Objetivos

O PalavraSecreta é um jogo de descoberta de palavras portuguesas, inspirado no tradicional jogo da forca. O projeto procura combinar programação modular, acessibilidade digital, utilização por teclado, persistência de dados e mecanismos de recuperação de resultados.

A aplicação disponibiliza uma apresentação visual, uma apresentação acessível e uma apresentação combinada, permitindo diferentes formas de interação com o mesmo motor de jogo.

## 3. Arquitetura

A arquitetura está organizada em módulos C com interfaces públicas definidas em ficheiros de cabeçalho. A aplicação possui 48 módulos de implementação e 47 cabeçalhos.

O ficheiro main.c coordena a inicialização, o carregamento do dicionário, a proteção dos dados, a navegação entre funcionalidades e o encerramento.

As responsabilidades encontram-se distribuídas pelas seguintes áreas:

- Motor de jogo e regras.
- Dicionário e processamento Unicode.
- Entrada de dados e interface de consola.
- Apresentação visual e acessibilidade.
- Modalidades e sessões de jogo.
- Histórico e classificações.
- Persistência e recuperação.
- Proteção de caminhos e exclusividade de execução.

## 4. Organização de diretórios

- src/: implementação dos módulos C.
- include/: interfaces públicas.
- tests/unit/: testes unitários.
- tests/integration/: testes de integração.
- data/: dicionários de palavras.
- docs/: documentação técnica e dependências.
- scripts/: ferramentas de compilação e preparação de dados.
- build/: executáveis, biblioteca NVDA e artefactos locais de compilação.
- runtime/: dados gerados durante a execução.
- assets/: diretório reservado para recursos.

## 5. Motor de jogo

A estrutura PsGame representa a palavra secreta, as letras reveladas, as tentativas, os erros, as pistas e o estado da partida.

Os estados possíveis são partida em curso, vitória, derrota e abandono.

O motor permite tentar letras, tentar palavras completas, pedir pistas e abandonar uma partida. Uma letra correta revela todas as ocorrências correspondentes. Uma letra repetida não acrescenta erros nem tentativas.

As letras portuguesas com acentos são suportadas e distinguem-se das letras sem acentos.

Os limites estruturais incluem 64 letras por palavra, 257 bytes para o armazenamento textual e 64 letras tentadas.

## 6. Dicionário

O dicionário principal encontra-se em data/dicionario_pt.txt. A versão validada contém 1790 palavras únicas, sem entradas inválidas nem duplicadas.

O ficheiro data/palavras.txt preserva o dicionário original.

As categorias disponíveis são animais, alimentação, geografia, tecnologia, música, desporto, profissões, natureza, objetos, transportes, cultura e geral.

A seleção de palavras considera a categoria e os limites de comprimento definidos pela dificuldade. O carregamento produz um relatório de entradas adicionadas, inválidas, duplicadas e ignoradas.

## 7. Modalidades

### 7.1. Individual

O computador seleciona a palavra de acordo com a categoria e a dificuldade escolhidas. O jogador procura descobri-la antes de esgotar os erros permitidos.

### 7.2. Dois jogadores

Um jogador escolhe a palavra secreta e o outro tenta descobri-la. Os nomes devem ser diferentes. Os papéis alternam entre partidas e a sessão acompanha as vitórias dos participantes.

A proteção da introdução da palavra secreta reduz a sua exposição na consola. Os participantes devem igualmente impedir que o adversário ouça a palavra através do leitor de ecrã.

### 7.3. Treino

O treino permite praticar sem limite de erros. O número inicial de pistas corresponde ao comprimento da palavra. Os resultados podem integrar o histórico, mas não atribuem pontos competitivos.

## 8. Dificuldades e pontuação

| Dificuldade | Comprimento | Erros | Pistas |
| --- | --- | --- | --- |
| Fácil | 4 a 6 letras | 5 | 3 |
| Médio | 7 a 9 letras | 6 | 2 |
| Difícil | 10 a 64 letras | 7 | 1 |

Cada vitória competitiva atribui 10 pontos ao vencedor. As partidas abandonadas e de treino não atribuem pontos.

## 9. Interface e navegação

A interface utiliza menus numéricos e confirmação através de Enter. Não exige a utilização do rato.

Menu principal:

1. Jogar individualmente.
2. Jogar com dois jogadores.
3. Modo de treino.
4. Consultar classificações.
5. Consultar histórico.
6. Ajuda e instruções.
7. Configurar apresentação.
8. Recuperar resultado pendente.

A opção 0 encerra a aplicação. A tecla R permite repetir a informação nos contextos que disponibilizam essa funcionalidade.

## 10. Acessibilidade

A apresentação visual utiliza o desenho do boneco e a representação visual da palavra. A apresentação acessível utiliza descrições textuais. A apresentação combinada reúne ambas e constitui a configuração inicial.

O módulo accessibility.c disponibiliza inicialização, verificação de disponibilidade, síntese de voz, interface Braille, cancelamento e encerramento da comunicação com o NVDA.

A biblioteca nvdaControllerClient.dll é carregada dinamicamente a partir do diretório do executável. A aplicação mantém a apresentação textual quando a comunicação direta não está disponível.

O módulo ui.c coordena menus, mensagens e acumulação de informação para apresentação auditiva.

A interface Braille existe no código, mas não foi validada com uma linha Braille física nesta fase.

## 11. Estilo visual

O módulo style.c centraliza os estilos normal, título, sucesso, erro e aviso. A implementação Windows utiliza atributos da consola e procura restaurar os atributos anteriores após cada operação.

A variável de ambiente NO_COLOR, quando possui um valor não vazio, desativa a utilização de cores. As saídas redirecionadas utilizam texto simples, sem depender de sequências ANSI.

A cor é complementar à informação textual e não deve constituir o único meio de transmitir um resultado.

## 12. Persistência de dados

Os dados de execução são armazenados localmente no diretório runtime. Não é utilizada uma base de dados externa.

Ficheiros principais:

- runtime/historico.txt: registos de partidas.
- runtime/pontuacoes.txt: classificações e pontuações.
- runtime/partida_pendente.txt: resultado pendente.
- runtime/transacao.txt: informação de transação.
- runtime/palavra_secreta.lock: controlo de exclusividade.

O histórico suporta os formatos PALAVRA_SECRETA_HISTORY_V1 e PALAVRA_SECRETA_HISTORY_V2, incluindo mecanismos de migração.

O formato de pontuações utiliza a assinatura PALAVRA_SECRETA_SCORES_V1. O formato de transação utiliza PALAVRA_SECRETA_TRANSACTION_V1.

Os identificadores de partida permitem associar registos e operações de recuperação.

## 13. Proteção e recuperação

A aplicação dispõe de mecanismos de exclusividade de execução, validação de caminhos, proteção de gravações, identificação de partidas, recuperação de transações e tratamento de resultados pendentes.

Os módulos pathguard e sessionlock contribuem para a proteção dos dados locais. Os testes incluem caminhos normais, junctions, ligações simbólicas e execução concorrente.

O arranque utiliza applicationguard e startuprecovery para preparar os dados antes de disponibilizar as funcionalidades.

O resultbuffer permite conservar informação sobre resultados cuja gravação necessita de recuperação. A opção 8 permite tentar recuperar resultados pendentes.

O encerramento procura resolver resultados pendentes, libertar os recursos e restaurar a configuração da consola. Estes mecanismos reduzem riscos, mas não constituem uma garantia absoluta contra perda de dados.

## 14. Inventário dos módulos

| Módulo | Responsabilidade |
| --- | --- |
| accessibility.c | Comunicação com NVDA. |
| applicationguard.c | Coordenação da proteção da aplicação. |
| competition.c | Operações competitivas individuais. |
| dictionary.c | Gestão e seleção de palavras. |
| display.c | Modos de apresentação. |
| duo.c | Configuração de dois jogadores. |
| duocommit.c | Gravação de resultados de dois jogadores. |
| duocompetition.c | Operações competitivas de dois jogadores. |
| duoplay.c | Gestão das partidas e resultados da sessão. |
| duorecord.c | Registo de partidas de dois jogadores. |
| duosession.c | Coordenação de sessões de dois jogadores. |
| game.c | Motor e regras do jogo. |
| hangman.c | Desenho e descrição do boneco. |
| history.c | Gestão dos registos em memória. |
| historycommit.c | Confirmação de gravações do histórico. |
| historyfile.c | Leitura e escrita do histórico. |
| historyfilter.c | Filtragem dos registos. |
| historymenu.c | Navegação no histórico. |
| historymigration.c | Migração dos formatos do histórico. |
| historyrecord.c | Construção de registos de partidas. |
| historyrecovery.c | Recuperação de registos. |
| historyview.c | Apresentação do histórico. |
| input.c | Leitura e validação de entradas. |
| main.c | Coordenação geral da aplicação. |
| matchid.c | Identificação de partidas. |
| pathguard.c | Validação e proteção de caminhos. |
| pending.c | Gestão de resultados pendentes. |
| resultbuffer.c | Conservação de resultados por recuperar. |
| round.c | Interação durante uma partida. |
| saveguard.c | Proteção das operações de gravação. |
| scorefile.c | Persistência das pontuações. |
| scores.c | Gestão das pontuações em memória. |
| scoretransaction.c | Transações de pontuação. |
| scoretransition.c | Transições de pontuação. |
| scoreview.c | Consulta das classificações. |
| secret.c | Introdução protegida da palavra secreta. |
| sessionlock.c | Exclusividade de execução. |
| solo.c | Preparação do modo individual. |
| solocommit.c | Gravação de resultados individuais. |
| startuprecovery.c | Recuperação durante o arranque. |
| style.c | Estilos e cores da consola. |
| training.c | Preparação e execução do treino. |
| trainingcommit.c | Gravação dos resultados de treino. |
| trainingrecord.c | Construção de registos de treino. |
| transactioncommit.c | Confirmação de transações. |
| ui.c | Menus e coordenação de mensagens. |
| unicode.c | Processamento de caracteres Unicode. |
| wordview.c | Representação da palavra. |

## 15. Compilação

O script scripts/Compilar.ps1 compila automaticamente os módulos C encontrados em src, utilizando C11 e as opções -Wall, -Wextra e -Werror.

A ligação utiliza as bibliotecas BCrypt e User32. O script valida a arquitetura x64, a integridade da biblioteca NVDA e a estrutura PE do executável.

O script oficial exige que o executável anterior seja salvaguardado antes de uma nova compilação.

O executável definitivo encontra-se em build/PalavraSecreta.exe. A execução deve utilizar o diretório do projeto como diretório de trabalho, de forma a localizar data e runtime.

## 16. Validação técnica

Resultados consolidados até 8 de dezembro de 2026:

- 48 módulos C compilados sem erros ou avisos.
- 34 fontes de testes unitários.
- 30 fontes de testes de integração.
- 64 fontes de testes aprovadas nas campanhas anteriores.
- 5647 verificações funcionais aprovadas.
- 12 verificações de comunicação com NVDA aprovadas.
- 113 validações técnicas das cinco sessões práticas.
- 20 capturas visuais preservadas.
- 36 validações técnicas na execução rápida do executável definitivo.

Os testes de ligações simbólicas necessitaram de uma execução isolada com privilégios elevados. A validação foi concluída sem alterações permanentes das permissões do sistema.

A bateria funcional foi realizada antes da compilação definitiva. O executável definitivo foi posteriormente submetido a uma verificação rápida de arranque e encerramento.

A validação auditiva específica de algumas funcionalidades permanece por confirmar. Não se declara uma certificação integral de acessibilidade.

## 17. Dependências e distribuição

A biblioteca NVDA Controller Client pertence à NV Access. A licença identificada é GNU LGPL 2.1.

Consultar [NVDA-DEPENDENCY.md](NVDA-DEPENDENCY.md) e [NVDA-LICENSE.txt](NVDA-LICENSE.txt).

A versão exata do SDK, a origem do código-fonte correspondente e as condições de redistribuição devem ser confirmadas antes da publicação da DLL.

O código próprio do PalavraSecreta está abrangido pela licença MIT, formalizada em 9 de dezembro de 2026. A licença MIT não altera a licença LGPL 2.1 da dependência NVDA.

## 18. Manutenção

As alterações futuras devem preservar a separação modular, a compatibilidade dos formatos persistentes, a acessibilidade por teclado e a integridade dos dados.

Recomenda-se a realização de cópias de segurança, testes isolados, compilação com avisos tratados como erros e validação prática das funcionalidades alteradas.

A publicação deve excluir dados pessoais, históricos locais, resultados de testes privados e artefactos de compilação desnecessários.

## 19. Estado da documentação

Documento elaborado a partir das interfaces públicas, módulos de referência, script oficial de compilação e resultados técnicos consolidados do projeto.

A documentação descreve o estado local validado. Não constitui uma autorização de redistribuição das dependências nem uma certificação externa.

## Atualização de licenciamento — 9 de dezembro de 2026

O código próprio, os testes, os scripts, a documentação própria e os dicionários desenvolvidos no projeto estão abrangidos pela licença MIT, na medida dos direitos detidos pela autora.

Consultar [LICENSE](../LICENSE), [Componentes de terceiros](../THIRD-PARTY-NOTICES.md) e [Origem dos dicionários](OrigemDicionarios.md).

A biblioteca NVDA Controller Client mantém a licença GNU LGPL 2.1. A sua redistribuição pública permanece pendente.

A compilação definitiva foi concluída em 8 de dezembro de 2026, com 48 módulos, zero avisos e zero erros. As campanhas funcionais anteriores à compilação definitiva registaram 5647 verificações aprovadas. A comunicação NVDA registou 12 verificações aprovadas. O executável definitivo foi submetido a uma verificação rápida de arranque e encerramento.

Esta atualização prevalece sobre referências anteriores ao estado do licenciamento, da compilação e das campanhas de testes.

## Compilação independente e acessibilidade NVDA - 9 de dezembro de 2026

A compilação do PalavraSecreta não exige a presença da biblioteca nvdaControllerClient.dll. O script Compilar.ps1 cria automaticamente a pasta build quando esta não existe.

Quando a biblioteca está presente, o script verifica o SHA-256 da versão anteriormente validada. Uma biblioteca com hash diferente é rejeitada. O script também impede a substituição acidental de um executável existente.

A compilação foi validada com e sem a biblioteca NVDA: 48 módulos, arquitetura x64, zero avisos e zero erros.

O jogo iniciou e terminou normalmente sem a biblioteca. Contudo, a leitura das opções da consola pelo NVDA não foi aprovada no ambiente de teste utilizado.

Com a biblioteca validada e o NVDA em execução, foram aprovadas cinco verificações manuais: arranque, mensagem inicial, leitura do menu principal, repetição através de R e encerramento.

A biblioteca é necessária para a comunicação direta com o NVDA e para reproduzir a experiência auditiva validada neste ambiente. Estes resultados não constituem uma certificação integral de acessibilidade.

A redistribuição pública da biblioteca NVDA continua pendente. A biblioteca não integra o conjunto de ficheiros destinado à publicação do código-fonte.

Esta atualização prevalece sobre eventuais instruções anteriores que apresentem a biblioteca NVDA ou a existência prévia da pasta build como requisitos obrigatórios de compilação.

A biblioteca NVDA é carregada dinamicamente. As dependências estáticas identificadas no executável são bcrypt.dll, KERNEL32.dll, msvcrt.dll e USER32.dll.
