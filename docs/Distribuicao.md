# Distribuição — PalavraSecreta

Autora: Ana Rita Saraiva.

Data de referência: 9 de dezembro de 2026.

## 1. Objetivo

Este documento descreve a preparação prevista de uma distribuição pública do PalavraSecreta para Windows de 64 bits.

A publicação do código-fonte e a disponibilização de um pacote executável são operações distintas.

O presente documento não significa que o pacote público já tenha sido criado ou publicado.

## 2. Requisitos do utilizador

- Windows de 64 bits.
- Teclado.
- Ficheiros da distribuição.
- NVDA, opcionalmente, para comunicação direta com o leitor de ecrã.

O utilizador de um pacote executável devidamente preparado não necessita de instalar o compilador GCC para jogar.

## 3. Estrutura prevista do pacote

A estrutura proposta para a distribuição portátil é:

```text
PalavraSecreta/
  PalavraSecreta.exe
  nvdaControllerClient.dll
  data/
    dicionario_pt.txt
    palavras.txt
  docs/
    ManualUtilizador.md
    Acessibilidade.md
    NVDA-DEPENDENCY.md
    NVDA-LICENSE.txt
  README.md
  CHANGELOG.md
  LICENSE
```

Os dicionários desenvolvidos no projeto estão abrangidos pela licença MIT, nos termos descritos em [OrigemDicionarios.md](OrigemDicionarios.md). A redistribuição pública da biblioteca NVDA e de outras dependências externas continua sujeita à verificação das respetivas condições de licenciamento.

Os ficheiros README, CHANGELOG e LICENSE já foram criados. A licença própria escolhida é MIT.

## 4. Executável de referência

A compilação definitiva validada em 8 de dezembro de 2026 possui 476158 bytes e arquitetura x64.

SHA-256:

3FB0B3C2CCEC9D1643A7E1FFAC4124E70846A87740668B13FFEF6853D81D6377

O executável foi submetido a uma verificação rápida de arranque e encerramento, com código de saída zero.

## 5. Dicionários

A aplicação utiliza os ficheiros data/dicionario_pt.txt e data/palavras.txt.

O dicionário expandido contém 1790 entradas válidas e únicas, distribuídas por 12 categorias.

A origem própria dos dicionários foi confirmada pela autora, que autorizou a sua disponibilização sob a licença MIT.

## 6. Biblioteca NVDA

A integração direta utiliza a biblioteca nvdaControllerClient.dll de 64 bits, colocada junto do executável.

A biblioteca utilizada na validação possui o seguinte SHA-256:

41160C1A1B2CF753D9FA51075EEF9DA0CA48415D59B1D0015AFFE5FCEA42285C

A origem, a versão e as condições de redistribuição devem ser verificadas antes de incluir a biblioteca no pacote público.

Consulta os documentos NVDA-DEPENDENCY.md e NVDA-LICENSE.txt.

## 7. Licenciamento

A autora escolheu a licença MIT para o código próprio do PalavraSecreta em 9 de dezembro de 2026.

As licenças de componentes externos devem ser preservadas e respeitadas.

A escolha de uma licença para o código original não substitui nem modifica as licenças dos componentes de terceiros.

Não se deve publicar uma distribuição que inclua materiais cuja autorização de redistribuição ainda não tenha sido confirmada.

## 8. Privacidade e exclusões

O pacote público não deve incluir:

- Históricos pessoais de partidas.
- Pontuações e classificações pessoais.
- Ficheiros de bloqueio de sessões.
- Resultados pendentes e ficheiros temporários.
- Backups de desenvolvimento.
- Objetos intermédios de compilação.
- Relatórios internos com caminhos pessoais.
- Capturas com dados privados ou mensagens de diagnóstico desnecessárias.
- Credenciais, tokens ou outras informações sensíveis.

A pasta runtime deve ser criada e utilizada pela aplicação quando necessário. Não deve ser preenchida com dados pessoais provenientes do desenvolvimento.

## 9. Preparação do pacote

1. Confirmar a licença do código original.
2. Verificar as dependências e os direitos de redistribuição.
3. Criar uma pasta independente para a distribuição.
4. Copiar apenas os ficheiros autorizados.
5. Confirmar os hashes dos ficheiros copiados.
6. Incluir a documentação destinada ao utilizador.
7. Verificar a ausência de dados pessoais.
8. Validar o arranque e encerramento do pacote.
9. Criar o arquivo ZIP.
10. Calcular o SHA-256 do arquivo.

## 10. Instalação portátil prevista

Após a preparação e publicação do pacote, o utilizador deverá poder extrair o arquivo ZIP para uma pasta com permissões de escrita.

A aplicação deve ser executada a partir da pasta extraída, preservando a estrutura dos dicionários e da biblioteca NVDA, quando incluída.

Exemplo previsto no PowerShell, dentro da pasta extraída:

```powershell
.\PalavraSecreta.exe
```

Estas instruções deverão ser confirmadas no pacote final antes da publicação.

## 11. Atualizações e dados guardados

Antes de atualizar o jogo, encerra todas as instâncias em execução.

Preserva os dados pessoais da pasta runtime através de uma cópia de segurança.

Não substituas ou elimines resultados pendentes sem seguir os procedimentos de recuperação da aplicação.

As futuras versões devem documentar alterações de formatos e eventuais incompatibilidades.

## 12. Publicação no GitHub

O repositório público deverá incluir o código-fonte autorizado, a documentação, as fontes dos testes e os scripts relevantes.

Os executáveis destinados aos utilizadores podem ser disponibilizados separadamente através de GitHub Releases.

Antes da publicação, devem ser analisados os ficheiros existentes e preparada uma configuração .gitignore adequada.

A criação do repositório, dos commits e da versão pública será realizada numa fase posterior.

## 13. Verificações antes da publicação

- Licença própria MIT escolhida e formalizada.
- Dependências externas verificadas.
- Origem própria dos dicionários confirmada e licença MIT autorizada.
- Documentação atualizada.
- README e CHANGELOG preparados.
- Dados pessoais excluídos.
- Pacote independente validado.
- Arquivo ZIP e hash SHA-256 preparados.

## 14. Limitações conhecidas

Algumas confirmações auditivas relativas ao histórico, filtros e classificações permanecem pendentes.

A utilização com uma linha Braille física não foi validada.

A identificação inequívoca das modalidades de dois jogadores nos registos permanece por verificar.

A distribuição não deve ser apresentada como formalmente certificada em matéria de acessibilidade.

## 15. Documentação relacionada

- [Manual do utilizador](ManualUtilizador.md).
- [Compilação](Compilacao.md).
- [Acessibilidade](Acessibilidade.md).
- [Testes](Testes.md).
- [Documentação técnica](DocumentacaoTecnica.md).
- [Dependência NVDA](NVDA-DEPENDENCY.md).
- [Licença da dependência NVDA](NVDA-LICENSE.txt).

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

Um pacote sem a biblioteca NVDA não deve ser apresentado como uma distribuição com a experiência auditiva integralmente validada.
