# Dependencia de acessibilidade NVDA
## Componente
- Nome: NVDA Controller Client.
- Entidade responsavel: NV Access.
- Arquitetura: Windows x64.
- Biblioteca: nvdaControllerClient.dll.
- Licenca identificada: GNU LGPL, versao 2.1.
- Licenca original: NVDA-LICENSE.txt.
## Finalidade
A biblioteca permite ao PalavraSecreta comunicar
diretamente com o leitor de ecra NVDA.
A integracao utiliza carregamento dinamico da DLL.
A aplicacao procura a biblioteca na pasta do
executavel e verifica a disponibilidade do NVDA.
A aplicacao pode funcionar sem esta dependencia.
## Localizacao
A biblioteca utilizada localmente encontra-se em:
    build/nvdaControllerClient.dll
A DLL deve permanecer junto do executavel
compilado para Windows x64.
Nao e necessario instalar a DLL nas pastas do
Windows nem modificar a instalacao do NVDA.
## Integridade
SHA256 da biblioteca validada:
41160C1A1B2CF753D9FA51075EEF9DA0CA48415D59B1D0015AFFE5FCEA42285C
A biblioteca foi utilizada sem modificacoes.
## Origem e referencias
NV Access:
https://www.nvaccess.org/
Repositorio oficial do NVDA:
https://github.com/nvaccess/nvda
## Distribuicao
A presente integracao destina-se ao desenvolvimento
e aos testes locais.
Antes de qualquer redistribuicao publica da DLL,
deve ser confirmada a versao exata do SDK, a origem
do codigo-fonte correspondente e o cumprimento das
obrigacoes aplicaveis da licenca LGPL.
A inclusao deste documento e da licenca original
nao constitui, por si so, uma validacao completa
dos requisitos de redistribuicao.
Nao publicar a DLL antes dessa verificacao.
## Estado da validacao
- Biblioteca oficial validada por SHA256.
- Arquitetura x64 confirmada.
- Testes experimentais com NVDA realizados.
- Integracao local efetuada.
- Compilação definitiva concluída em 8 de dezembro de 2026, com 48 módulos, zero avisos e zero erros.
- Campanhas de regressão realizadas antes da compilação definitiva: 5647 verificações funcionais aprovadas e 12 verificações de comunicação NVDA aprovadas. O executável definitivo foi posteriormente submetido a uma verificação rápida de arranque e encerramento.
- Distribuicao publica pendente de verificacao.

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

O SHA-256 da biblioteca utilizada na validação é 41160C1A1B2CF753D9FA51075EEF9DA0CA48415D59B1D0015AFFE5FCEA42285C. A versão exata da biblioteca ainda não foi identificada. Não é garantida a aceitação de outras versões pelo script atual.
