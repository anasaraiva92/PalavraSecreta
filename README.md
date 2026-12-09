# PalavraSecreta

Um jogo de descoberta de palavras portuguesas, desenvolvido em C, com especial atenção à acessibilidade digital.

**Autora:** Ana Rita Saraiva.

**Tecnologias:** C11, Windows, GCC, MinGW-w64, PowerShell e integração NVDA.

## 1. Sobre o projeto

O PalavraSecreta é uma aplicação de consola inspirada no tradicional jogo da forca. O objetivo consiste em descobrir uma palavra secreta através de tentativas de letras, palavras completas e pistas.

O projeto integra o meu portefólio profissional de programação e demonstra a aplicação de conhecimentos de desenvolvimento de software, arquitetura modular, testes automatizados, persistência de dados e acessibilidade digital.

A aplicação foi concebida para permitir que pessoas com diferentes necessidades de acessibilidade possam participar nas mesmas modalidades de jogo.

## 2. Funcionalidades principais

- Jogo individual.
- Jogo com dois participantes.
- Modalidades competitivas.
- Modo de treino sem limite de erros.
- Dicionário português com 1790 palavras válidas e únicas.
- Doze categorias de palavras.
- Três níveis de dificuldade.
- Tentativas de letras e palavras completas.
- Sistema de pistas.
- Histórico de partidas com opções de consulta e filtragem.
- Pontuações e classificações.
- Recuperação de resultados pendentes.
- Proteção de caminhos e exclusividade de execução.
- Apresentação visual, acessível e combinada.

## 3. Acessibilidade digital

A acessibilidade constitui uma parte integrante do desenvolvimento do PalavraSecreta.

O projeto disponibiliza três modos de apresentação:

| Modo | Descrição |
| --- | --- |
| Visual | Representação gráfica na consola |
| Acessível | Descrições textuais das informações do jogo |
| Combinado | Integração das apresentações visual e acessível |

A aplicação pode ser utilizada exclusivamente através do teclado.

A integração direta com o leitor de ecrã NVDA permite apresentar mensagens por voz. A opção R permite repetir informações nos contextos em que está disponível.

A informação não depende exclusivamente das cores. A variável de ambiente NO_COLOR permite desativar a utilização de cores.

A comunicação por voz com NVDA foi validada. Algumas confirmações auditivas específicas continuam pendentes, e a utilização com uma linha Braille física não foi validada.

Consulta a [documentação de acessibilidade](docs/Acessibilidade.md).

## 4. Modalidades de jogo

### Individual

O computador seleciona uma palavra de acordo com a categoria e a dificuldade escolhidas. O jogador procura descobri-la antes de esgotar os erros permitidos.

### Dois jogadores

Um participante escolhe a palavra secreta e o outro tenta descobri-la. Os papéis alternam entre partidas. A sessão acompanha os resultados dos participantes.

### Treino

Permite praticar a descoberta de palavras sem limite de erros, sem atribuição de pontos competitivos.

## 5. Níveis de dificuldade

| Dificuldade | Comprimento | Erros permitidos | Pistas |
| --- | --- | --- | --- |
| Fácil | 4 a 6 letras | 5 | 3 |
| Médio | 7 a 9 letras | 6 | 2 |
| Difícil | 10 a 64 letras | 7 | 1 |

No modo de treino não existe limite de erros e o número inicial de pistas corresponde ao comprimento da palavra.

## 6. Tecnologias utilizadas

| Tecnologia | Finalidade |
| --- | --- |
| C11 | Desenvolvimento da aplicação |
| GCC e MinGW-w64 | Compilação para Windows x64 |
| PowerShell | Automatização de procedimentos |
| UTF-8 | Suporte de caracteres portugueses |
| Windows API | Integração com recursos do sistema |
| BCrypt | Recursos criptográficos do Windows |
| NVDA Controller Client | Comunicação com o leitor de ecrã |
| Markdown | Documentação técnica e funcional |

## 7. Arquitetura e organização

A aplicação utiliza uma arquitetura modular, com 48 módulos C e 47 cabeçalhos.

```text
PalavraSecreta/
  src/          Código-fonte
  include/      Interfaces públicas
  tests/
    unit/       Testes unitários
    integration/ Testes de integração
  data/         Dicionários
  scripts/      Automatização
  docs/         Documentação
  README.md
  CHANGELOG.md
```

Os diretórios build e runtime são utilizados localmente para compilação e dados de execução. Os seus conteúdos não devem ser publicados indiscriminadamente.

A separação entre o motor de jogo, a interface, a acessibilidade e a persistência facilita a manutenção e a evolução do projeto.

## 8. Persistência e proteção dos dados

O PalavraSecreta utiliza ficheiros locais para conservar o histórico, as pontuações e os resultados pendentes.

A aplicação incorpora mecanismos de proteção de caminhos, exclusividade de execução, identificação de partidas, confirmação de transações e recuperação de resultados.

Não necessita de uma base de dados externa nem de uma conta online para jogar.

## 9. Compilação e execução

A plataforma validada é Windows de 64 bits, utilizando GCC 15.2.0 através de MinGW-w64.

O script scripts/Compilar.ps1 automatiza a compilação dos módulos da aplicação.

Antes de compilar, consulta as [instruções de compilação](docs/Compilacao.md), incluindo a proteção de executáveis anteriores. A biblioteca NVDA é opcional para a compilação, mas necessária para reproduzir a experiência auditiva validada.

Após uma compilação bem-sucedida, a aplicação pode ser iniciada através do PowerShell, a partir da pasta principal do projeto:

```powershell
.\build\PalavraSecreta.exe
```

Para utilizar a comunicação direta com NVDA, inicia previamente o leitor de ecrã.

Consulta o [manual do utilizador](docs/ManualUtilizador.md) para conhecer as regras e as opções disponíveis.

## 10. Testes e qualidade

O projeto inclui testes unitários, testes de integração, testes de estilos da consola e validações específicas da comunicação com NVDA.

| Indicador | Resultado |
| --- | ---: |
| Módulos C compilados | 48 |
| Avisos na compilação definitiva | 0 |
| Erros na compilação definitiva | 0 |
| Fontes de testes unitários | 34 |
| Fontes de testes de integração | 30 |
| Total de fontes de testes | 64 |
| Verificações funcionais aprovadas | 5647 |
| Verificações de comunicação NVDA | 12 |
| Total funcional e comunicação | 5659 |

As verificações correspondem a operações individuais das campanhas de testes, não a programas de testes distintos.

A bateria funcional foi realizada antes da compilação definitiva. O executável definitivo foi posteriormente submetido a uma verificação rápida de arranque e encerramento.

Consulta a [documentação dos testes](docs/Testes.md) para conhecer a metodologia, as correções efetuadas e as limitações.

## 11. Competências demonstradas

- Programação estruturada e modular em C.
- Gestão de memória e estruturas de dados.
- Processamento de texto e caracteres Unicode.
- Desenvolvimento de interfaces de consola.
- Integração com tecnologias de apoio.
- Desenvolvimento de testes unitários e de integração.
- Automatização com PowerShell.
- Persistência, integridade e recuperação de dados.
- Diagnóstico e resolução de problemas técnicos.
- Documentação e preparação de software para distribuição.

## 12. Documentação

| Documento | Conteúdo |
| --- | --- |
| [Manual do utilizador](docs/ManualUtilizador.md) | Regras e utilização do jogo |
| [Documentação técnica](docs/DocumentacaoTecnica.md) | Arquitetura e implementação |
| [Acessibilidade](docs/Acessibilidade.md) | Modos de apresentação e integração NVDA |
| [Testes](docs/Testes.md) | Metodologia e resultados |
| [Compilação](docs/Compilacao.md) | Requisitos e procedimentos |
| [Distribuição](docs/Distribuicao.md) | Preparação do pacote público |
| [CHANGELOG](CHANGELOG.md) | Histórico de desenvolvimento |
| [Dependência NVDA](docs/NVDA-DEPENDENCY.md) | Informação sobre a biblioteca externa |
| [Licença NVDA](docs/NVDA-LICENSE.txt) | Licença da dependência |
| [Licença MIT](LICENSE) | Licença do projeto |
| [Componentes de terceiros](THIRD-PARTY-NOTICES.md) | Licenças externas |
| [Origem dos dicionários](docs/OrigemDicionarios.md) | Proveniência e licenciamento dos dados |

## 13. Estado do projeto

A implementação local foi compilada e submetida às campanhas de validação documentadas. A documentação principal encontra-se preparada.

A licença MIT do projeto e a origem dos dicionários estão formalizadas. O código-fonte está publicado no GitHub em [anasaraiva92/PalavraSecreta](https://github.com/anasaraiva92/PalavraSecreta). A distribuição binária ainda não foi publicada. A distribuição da biblioteca NVDA permanece condicionada à verificação das obrigações aplicáveis.

Limitações conhecidas:

- Algumas confirmações auditivas específicas do histórico, filtros e classificações permanecem pendentes.
- A identificação inequívoca das modalidades de dois jogadores nos registos permanece por verificar.
- Não foi validada uma linha Braille física.
- Não foi realizada uma certificação formal de acessibilidade.
- Não foi medida quantitativamente a cobertura de código.

## 14. Licenciamento

O código próprio do PalavraSecreta é disponibilizado sob a [licença MIT](LICENSE). Copyright (c) 2026 Ana Rita Saraiva.

A biblioteca NVDA Controller Client possui condições de licenciamento próprias. A sua redistribuição depende da confirmação da origem, versão e requisitos aplicáveis.

Os dois dicionários foram construídos durante o desenvolvimento do projeto e a autora autorizou a sua disponibilização sob a licença MIT.

## 15. Autora

Ana Rita Saraiva.

Projeto desenvolvido no âmbito do meu percurso de aprendizagem e desenvolvimento profissional em programação e acessibilidade digital.

GitHub: [anasaraiva92](https://github.com/anasaraiva92).

**A tecnologia ao serviço de todos.**

## Compilação independente e acessibilidade NVDA - 9 de dezembro de 2026

A compilação do PalavraSecreta não exige a presença da biblioteca nvdaControllerClient.dll. O script Compilar.ps1 cria automaticamente a pasta build quando esta não existe.

Quando a biblioteca está presente, o script verifica o SHA-256 da versão anteriormente validada. Uma biblioteca com hash diferente é rejeitada. O script também impede a substituição acidental de um executável existente.

A compilação foi validada com e sem a biblioteca NVDA: 48 módulos, arquitetura x64, zero avisos e zero erros.

O jogo iniciou e terminou normalmente sem a biblioteca. Contudo, a leitura das opções da consola pelo NVDA não foi aprovada no ambiente de teste utilizado.

Com a biblioteca validada e o NVDA em execução, foram aprovadas cinco verificações manuais: arranque, mensagem inicial, leitura do menu principal, repetição através de R e encerramento.

A biblioteca é necessária para a comunicação direta com o NVDA e para reproduzir a experiência auditiva validada neste ambiente. Estes resultados não constituem uma certificação integral de acessibilidade.

A redistribuição pública da biblioteca NVDA continua pendente. A biblioteca não integra o conjunto de ficheiros destinado à publicação do código-fonte.

Esta atualização prevalece sobre eventuais instruções anteriores que apresentem a biblioteca NVDA ou a existência prévia da pasta build como requisitos obrigatórios de compilação.

A compilação independente permite obter o executável a partir do código-fonte, sem incluir a biblioteca NVDA no repositório.
