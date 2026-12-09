# Acessibilidade — PalavraSecreta

Autora: Ana Rita Saraiva.

Data de referência: 8 de dezembro de 2026.

## 1. Compromisso com a acessibilidade

O PalavraSecreta foi desenvolvido com o objetivo de permitir a participação de jogadores com diferentes necessidades de acessibilidade, incluindo pessoas cegas, pessoas com baixa visão e pessoas que utilizam exclusivamente o teclado.

A acessibilidade faz parte da arquitetura da aplicação e não constitui apenas uma adaptação posterior da interface.

O projeto procura disponibilizar as mesmas regras, modalidades e possibilidades de interação através de diferentes formas de apresentação.

## 2. Princípios de desenvolvimento

- Navegação exclusivamente através do teclado.
- Informação textual independente das cores.
- Descrições alternativas aos elementos gráficos.
- Comunicação direta com o leitor de ecrã NVDA.
- Possibilidade de repetir informações.
- Mensagens de erro e instruções textuais.
- Separação entre o motor de jogo e a apresentação.
- Preservação das funcionalidades nos diferentes modos de apresentação.

## 3. Modos de apresentação

### 3.1. Modo visual

Apresenta a representação gráfica do boneco e da palavra secreta, recorrendo aos recursos disponíveis na consola.

### 3.2. Modo acessível

Privilegia descrições textuais da palavra, do estado da partida e das informações relevantes para a interação com leitores de ecrã.

### 3.3. Modo combinado

Reúne os elementos visuais e as descrições acessíveis. Constitui o modo de apresentação inicial da aplicação.

O jogador pode alterar a apresentação através dos menus que disponibilizam essa funcionalidade.

## 4. Navegação pelo teclado

A interação utiliza menus numéricos, introdução de texto e confirmação através de Enter.

Não é necessário utilizar o rato para jogar ou navegar nas funcionalidades documentadas.

Os menus apresentam instruções textuais e identificam as opções disponíveis.

A opção 0 permite regressar, abandonar ou sair, consoante o contexto apresentado.

As entradas inválidas são tratadas através de mensagens textuais.

## 5. Integração com o NVDA

A comunicação direta com o NVDA é implementada no módulo accessibility.c.

A aplicação utiliza a biblioteca nvdaControllerClient.dll de 64 bits, carregada dinamicamente a partir do diretório do executável.

A integração contempla as seguintes funções da biblioteca:

- nvdaController_testIfRunning: verificação da disponibilidade do NVDA.
- nvdaController_speakText: apresentação de mensagens por voz.
- nvdaController_cancelSpeech: cancelamento da comunicação de voz.
- nvdaController_brailleMessage: interface para apresentação Braille.

A comunicação por voz foi validada com o NVDA em execução.

A existência da interface Braille foi confirmada tecnicamente, mas não foi realizada uma validação com uma linha Braille física.

## 6. Utilização com o NVDA

1. Iniciar o NVDA.
2. Abrir o PalavraSecreta.
3. Escutar a mensagem inicial e as opções apresentadas.
4. Selecionar as opções através do teclado.
5. Utilizar a opção R quando estiver disponível e for necessário repetir a informação.

Não é necessário alterar permanentemente as preferências do leitor de ecrã.

Se a comunicação direta estiver indisponível, a aplicação mantém a apresentação textual na consola.

A compatibilidade com outros leitores de ecrã não foi especificamente validada.

## 7. Coordenação das mensagens

O módulo ui.c coordena a apresentação de menus, mensagens e informações relevantes para o jogador.

A acumulação de mensagens procura organizar a informação antes da comunicação auditiva, reduzindo interrupções e fragmentação desnecessárias.

A opção R permite repetir a informação nos contextos que disponibilizam esta funcionalidade.

A leitura das mensagens deve permitir compreender o estado do jogo sem depender exclusivamente da representação visual.

## 8. Representação acessível das partidas

A apresentação acessível disponibiliza informação textual sobre a palavra parcialmente descoberta, as tentativas, os erros, as pistas e o resultado da partida.

As consultas durante uma partida permitem recuperar informações relevantes sem depender da observação do desenho do boneco.

As letras portuguesas com acentos são suportadas. A aplicação distingue letras acentuadas de letras não acentuadas.

## 9. Privacidade da palavra secreta

Nas partidas com dois jogadores, o módulo secret.c contribui para proteger a introdução da palavra secreta.

A proteção técnica da entrada não elimina todos os riscos de exposição através de leitores de ecrã, dispositivos de áudio ou outras tecnologias de apoio.

Os participantes devem assegurar que o adversário não consegue ver nem ouvir a palavra durante a sua introdução.

A utilização de auscultadores pode ajudar, desde que apenas o jogador responsável pela escolha tenha acesso à informação.

## 10. Cores e apresentação visual

O módulo style.c centraliza cinco estilos de apresentação: normal, título, sucesso, erro e aviso.

As cores complementam a informação textual. O significado das mensagens não depende exclusivamente da identificação de uma cor.

A implementação Windows procura preservar e restaurar os atributos anteriores da consola.

Existem mecanismos de proteção perante determinadas combinações de cores, fundos claros e atributos de vídeo invertido.

As saídas redirecionadas utilizam texto simples, sem sequências ANSI introduzidas pelo módulo de estilos.

## 11. Utilização sem cores

A variável de ambiente NO_COLOR desativa as cores quando contém um valor não vazio, incluindo o valor zero.

Exemplo de utilização no PowerShell, a partir da pasta principal do projeto:

```powershell
$env:NO_COLOR = '1'
.\build\PalavraSecreta.exe
```

Depois de encerrar o jogo, a variável pode ser removida da sessão atual:

```powershell
Remove-Item Env:NO_COLOR -ErrorAction SilentlyContinue
```

Estas instruções não alteram permanentemente a configuração do Windows. Se a variável já possuía um valor, deve ser restaurado esse valor em vez de a eliminar.

## 12. Validação automatizada dos estilos

Foram desenvolvidas duas fontes de testes específicas para o módulo de estilos:

- tests/unit/test_style.c.
- tests/unit/test_style_console.c.

Os testes incluem saídas redirecionadas, argumentos inválidos, caracteres portugueses, desativação de cores, atributos da consola e recuperação dos atributos anteriores.

| Campanha | Verificações aprovadas |
| --- | ---: |
| Testes unitários de estilos | 816 |
| Testes de atributos da consola | 206 |
| Total | 1022 |

As 1022 verificações integram o total global de 5647 verificações funcionais do projeto. Não devem ser contabilizadas novamente.

## 13. Validação da comunicação com NVDA

A campanha específica de comunicação com o NVDA registou 12 verificações aprovadas e nenhuma falha.

Foram verificadas a disponibilidade da biblioteca, as funções exportadas, a comunicação por voz, o cancelamento e a libertação da biblioteca.

A utilizadora confirmou a qualidade das mensagens de voz utilizadas no teste específico de comunicação.

Estas verificações não equivalem a uma validação auditiva exaustiva de todas as funcionalidades do jogo.

## 14. Sessões práticas

Foram realizadas cinco sessões práticas em ambientes independentes, sem utilização dos dados pessoais do projeto principal.

As sessões abrangeram menus, configuração da apresentação, modo individual, treino, competição individual, dois jogadores e funcionalidades complementares.

As cinco sessões registaram um total de 113 validações técnicas aprovadas e encerramento normal dos processos.

A execução rápida do executável definitivo registou posteriormente 36 validações técnicas aprovadas.

Os resultados técnicos confirmam a execução e a integridade dos ambientes, mas não substituem a avaliação humana da qualidade auditiva.

## 15. Evidências visuais

A campanha de validação visual consolidou 20 capturas de ecrã, incluindo apresentações com cores e sem cores.

As evidências incluem mensagens, menus, resultados e transições entre partidas.

Algumas capturas corrigidas contêm mensagens de diagnóstico utilizadas durante os testes. São adequadas como evidências internas, mas devem ser substituídas por capturas limpas para fins promocionais.

As imagens não constituem o único meio de documentação das funcionalidades.

## 16. Limitações e validações pendentes

- A qualidade auditiva de algumas consultas do histórico, filtros, pontuações e classificações ainda necessita de confirmação específica.
- A identificação inequívoca das modalidades de dois jogadores nos registos permanece por verificar.
- A utilização com uma linha Braille física não foi validada.
- A compatibilidade com outros leitores de ecrã não foi especificamente testada.
- Não foi realizada uma certificação formal de acessibilidade.

Estas limitações são registadas de forma transparente e não devem ser apresentadas como funcionalidades integralmente certificadas.

## 17. Manutenção da acessibilidade

Qualquer alteração futura aos menus, mensagens, modalidades ou apresentação deve considerar os seguintes aspetos:

- Preservar a navegação por teclado.
- Evitar informação transmitida exclusivamente por cores.
- Preservar as descrições textuais.
- Verificar a ordem e a clareza das mensagens.
- Evitar a exposição involuntária da palavra secreta.
- Validar as funcionalidades alteradas com tecnologias de apoio.
- Preservar a compatibilidade com a apresentação sem cores.

## 18. Referências e dependências

- [Manual do utilizador](ManualUtilizador.md).
- [Documentação técnica](DocumentacaoTecnica.md).
- [Dependência NVDA](NVDA-DEPENDENCY.md).
- [Licença da dependência NVDA](NVDA-LICENSE.txt).

A redistribuição pública da biblioteca NVDA depende da confirmação da sua origem, versão e condições de licenciamento.

O objetivo do PalavraSecreta é contribuir para uma experiência de jogo inclusiva, mantendo uma abordagem de melhoria contínua da acessibilidade.

## Compilação independente e acessibilidade NVDA - 9 de dezembro de 2026

A compilação do PalavraSecreta não exige a presença da biblioteca nvdaControllerClient.dll. O script Compilar.ps1 cria automaticamente a pasta build quando esta não existe.

Quando a biblioteca está presente, o script verifica o SHA-256 da versão anteriormente validada. Uma biblioteca com hash diferente é rejeitada. O script também impede a substituição acidental de um executável existente.

A compilação foi validada com e sem a biblioteca NVDA: 48 módulos, arquitetura x64, zero avisos e zero erros.

O jogo iniciou e terminou normalmente sem a biblioteca. Contudo, a leitura das opções da consola pelo NVDA não foi aprovada no ambiente de teste utilizado.

Com a biblioteca validada e o NVDA em execução, foram aprovadas cinco verificações manuais: arranque, mensagem inicial, leitura do menu principal, repetição através de R e encerramento.

A biblioteca é necessária para a comunicação direta com o NVDA e para reproduzir a experiência auditiva validada neste ambiente. Estes resultados não constituem uma certificação integral de acessibilidade.

A redistribuição pública da biblioteca NVDA continua pendente. A biblioteca não integra o conjunto de ficheiros destinado à publicação do código-fonte.

Esta atualização prevalece sobre eventuais instruções anteriores que apresentem a biblioteca NVDA ou a existência prévia da pasta build como requisitos obrigatórios de compilação.

A limitação observada sem a biblioteca deve permanecer explícita. A saída textual da consola não garante, por si só, a leitura adequada pelo leitor de ecrã.
