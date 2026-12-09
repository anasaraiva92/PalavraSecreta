# Histórico de alterações — PalavraSecreta

Este documento regista as principais funcionalidades, melhorias e correções desenvolvidas no projeto PalavraSecreta.

A organização por áreas representa uma síntese do desenvolvimento. Não são atribuídas datas individuais ou números de versões sem confirmação documental.

## Em preparação para publicação

Estado de referência: 9 de dezembro de 2026.

### Funcionalidades adicionadas

- Motor de descoberta de palavras em português.
- Tentativas de letras e palavras completas.
- Sistema de pistas e controlo de erros.
- Dicionário expandido com 1790 palavras válidas e únicas.
- Doze categorias e três níveis de dificuldade.
- Modalidade individual.
- Modalidade de dois jogadores.
- Alternância de papéis e resultados de sessões.
- Modalidades competitivas.
- Modo de treino sem limite de erros.
- Histórico de partidas.
- Consultas, filtros e detalhes do histórico.
- Pontuações e classificações.
- Recuperação de resultados pendentes.

### Arquitetura e organização

- Separação da aplicação em módulos C e interfaces públicas.
- Organização das fontes, cabeçalhos, testes, dados e documentação.
- Desenvolvimento de mecanismos de processamento Unicode.
- Separação do motor de jogo e dos modos de apresentação.
- Automatização da compilação através de PowerShell.

### Acessibilidade

- Implementação dos modos visual, acessível e combinado.
- Definição do modo combinado como apresentação inicial.
- Navegação através do teclado.
- Descrições textuais da palavra e do estado da partida.
- Integração dinâmica com NVDA Controller Client.
- Coordenação e acumulação de mensagens.
- Repetição de informação através da opção R.
- Proteção da introdução da palavra secreta.
- Separação entre informação textual e representação gráfica.

### Melhorias visuais

- Centralização dos estilos da consola no módulo style.c.
- Estilos normal, título, sucesso, erro e aviso.
- Suporte da variável NO_COLOR.
- Preservação e reposição dos atributos da consola.
- Tratamento de determinadas combinações de cores e fundos.
- Saídas redirecionadas em texto simples.
- Melhoria da apresentação de menus, mensagens e resultados.

### Persistência e proteção

- Identificadores de partidas.
- Histórico com suporte de formatos versionados.
- Migração de registos de histórico.
- Persistência de pontuações.
- Confirmação de operações de gravação.
- Recuperação de transações e resultados pendentes.
- Proteção contra determinados caminhos inválidos e ligações simbólicas.
- Exclusividade de execução através de mecanismos de bloqueio.
- Recuperação durante o arranque.
- Encerramento controlado e libertação de recursos.

### Correções e melhorias de validação

- Correção do procedimento de ligação com a biblioteca BCrypt.
- Correção da recolha dos códigos de saída dos processos de testes.
- Preparação adequada dos ambientes de testes de junctions.
- Validação completa das ligações simbólicas num ambiente isolado com privilégios elevados.
- Correção das evidências visuais incompletas e duplicadas.
- Integração controlada das alterações experimentais no projeto principal.
- Preservação das versões anteriores através de cópias de segurança e hashes SHA-256.

### Testes adicionados e executados

- 34 fontes de testes unitários.
- 30 fontes de testes de integração.
- Testes de estilos nas implementações Windows e genérica.
- Testes de atributos da consola.
- Testes de comunicação com NVDA.
- Sessões práticas em ambientes independentes.

### Resultados de validação

| Indicador | Resultado |
| --- | ---: |
| Fontes de testes | 64 |
| Verificações funcionais aprovadas | 5647 |
| Verificações de comunicação NVDA | 12 |
| Total funcional e comunicação | 5659 |
| Capturas visuais consolidadas | 20 |
| Módulos compilados | 48 |
| Avisos na compilação definitiva | 0 |
| Erros na compilação definitiva | 0 |

A compilação definitiva foi concluída em 8 de dezembro de 2026. A verificação rápida do executável definitivo terminou com código de saída zero.

### Documentação

- Documentação técnica da arquitetura.
- Manual do utilizador.
- Documentação específica de acessibilidade.
- Inventário e documentação das campanhas de testes.
- Instruções de compilação.
- Planeamento da distribuição.
- README de apresentação profissional.
- Histórico de alterações.

### Licenciamento concluído

- Licença MIT formalizada.
- Avisos de componentes de terceiros criados.
- Origem dos dois dicionários documentada.
- Licença LGPL 2.1 da biblioteca NVDA preservada.

### Pendente antes da publicação


- Confirmar a origem e as condições de redistribuição das dependências.

- Rever os ficheiros destinados ao repositório público.
- Preparar as exclusões do Git.
- Preparar e validar o pacote de distribuição autorizado.
- Criar o repositório e realizar a publicação.

### Limitações conhecidas

- Algumas confirmações auditivas específicas permanecem pendentes.
- A identificação inequívoca das modalidades de dois jogadores nos registos permanece por verificar.
- A interface Braille não foi validada com equipamento físico.
- Não foi realizada uma certificação formal de acessibilidade.
- Não foi medida quantitativamente a cobertura de código.

## Política de versões futuras

As futuras versões deverão identificar as funcionalidades adicionadas, alterações, correções, aspetos de segurança e eventuais incompatibilidades.

A atribuição de uma versão pública deverá ocorrer após a preparação e aprovação da primeira distribuição.

O presente documento não representa uma versão pública já lançada.

## Compilação independente e acessibilidade NVDA - 9 de dezembro de 2026

A compilação do PalavraSecreta não exige a presença da biblioteca nvdaControllerClient.dll. O script Compilar.ps1 cria automaticamente a pasta build quando esta não existe.

Quando a biblioteca está presente, o script verifica o SHA-256 da versão anteriormente validada. Uma biblioteca com hash diferente é rejeitada. O script também impede a substituição acidental de um executável existente.

A compilação foi validada com e sem a biblioteca NVDA: 48 módulos, arquitetura x64, zero avisos e zero erros.

O jogo iniciou e terminou normalmente sem a biblioteca. Contudo, a leitura das opções da consola pelo NVDA não foi aprovada no ambiente de teste utilizado.

Com a biblioteca validada e o NVDA em execução, foram aprovadas cinco verificações manuais: arranque, mensagem inicial, leitura do menu principal, repetição através de R e encerramento.

A biblioteca é necessária para a comunicação direta com o NVDA e para reproduzir a experiência auditiva validada neste ambiente. Estes resultados não constituem uma certificação integral de acessibilidade.

A redistribuição pública da biblioteca NVDA continua pendente. A biblioteca não integra o conjunto de ficheiros destinado à publicação do código-fonte.

Esta atualização prevalece sobre eventuais instruções anteriores que apresentem a biblioteca NVDA ou a existência prévia da pasta build como requisitos obrigatórios de compilação.

Alteração validada: compilação independente, criação automática da pasta build e manutenção das proteções de integridade.
