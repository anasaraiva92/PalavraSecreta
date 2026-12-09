# Compilação — PalavraSecreta

Autora: Ana Rita Saraiva.

Data de referência: 9 de dezembro de 2026.

## 1. Objetivo

Este documento descreve os requisitos e procedimentos necessários para compilar o PalavraSecreta a partir do código-fonte.

A aplicação foi desenvolvida em C11 e validada em Windows de 64 bits.

## 2. Requisitos de desenvolvimento

- Windows de 64 bits.
- Windows PowerShell.
- MSYS2 com MinGW-w64.
- Compilador GCC para x86_64-w64-mingw32.
- Ferramentas de ligação e inspeção de executáveis fornecidas pelo ambiente de compilação.

A versão do GCC utilizada na validação foi a 15.2.0.

O compilador utilizado encontra-se em C:\msys64\mingw64\bin\gcc.exe. Esta localização pode variar noutras instalações.

## 3. Estrutura necessária

| Diretório | Finalidade |
| --- | --- |
| src | Implementação dos módulos C |
| include | Cabeçalhos da aplicação |
| scripts | Automatização da compilação |
| build | Executável e biblioteca NVDA |
| data | Dicionários |
| tests | Fontes dos testes |
| docs | Documentação |

## 4. Verificar o compilador

No PowerShell, executar:

```powershell
& C:\msys64\mingw64\bin\gcc.exe --version
& C:\msys64\mingw64\bin\gcc.exe -dumpmachine
```

A arquitetura esperada é x86_64-w64-mingw32.

## 5. Preparar a compilação

Encerra todas as instâncias do jogo antes de compilar.

Abre o PowerShell e acede à pasta principal do projeto.

```powershell
# Abre o PowerShell na pasta raiz do projeto antes de continuar.
```

O script oficial protege o executável existente e não deve ser utilizado para o substituir sem uma salvaguarda prévia.

Se já existir build\PalavraSecreta.exe, guarda uma cópia de segurança verificada fora da pasta do projeto antes de remover o executável antigo.

Confirma também a presença da biblioteca NVDA esperada pelo script.

## 6. Executar a compilação oficial

O script oficial encontra-se em scripts\Compilar.ps1.

Exemplo de execução:

```powershell
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File .\scripts\Compilar.ps1 -Compiler C:\msys64\mingw64\bin\gcc.exe
```

A opção ExecutionPolicy Bypass aplica-se ao processo PowerShell iniciado pelo comando. Não altera permanentemente as políticas de execução do utilizador ou do computador.

As políticas organizacionais aplicáveis devem ser respeitadas. Antes de executar scripts obtidos de terceiros, verifica sempre a respetiva origem e conteúdo.

## 7. Processo de compilação

O script oficial localiza dinamicamente os ficheiros C presentes em src.

Na versão validada existem 48 módulos.

Os módulos são compilados individualmente, utilizando o padrão C11 e as opções -Wall, -Wextra e -Werror.

A ligação utiliza as bibliotecas BCrypt e User32 do Windows.

O script verifica a arquitetura do executável e calcula o respetivo hash SHA-256.

## 8. Resultado da compilação definitiva

| Indicador | Resultado |
| --- | --- |
| Data da compilação | 8 de dezembro de 2026 |
| Módulos compilados | 48 |
| Avisos | 0 |
| Erros | 0 |
| Arquitetura | x64 |
| Tamanho | 476158 bytes |
| Código de saída | 0 |

Executável: build/PalavraSecreta.exe.

SHA-256 da compilação de referência:

3FB0B3C2CCEC9D1643A7E1FFAC4124E70846A87740668B13FFEF6853D81D6377

Uma nova compilação pode produzir um hash diferente devido às características do ambiente e do processo de compilação. O hash acima identifica especificamente o executável validado.

## 9. Dependências do executável

A inspeção do executável definitivo identificou as seguintes bibliotecas importadas:

- bcrypt.dll.
- KERNEL32.dll.
- msvcrt.dll.
- USER32.dll.

A biblioteca nvdaControllerClient.dll é carregada dinamicamente pela aplicação.

Não devem ser distribuídas cópias arbitrárias das bibliotecas de sistema do Windows.

## 10. Verificar o executável

```powershell
Get-Item .\build\PalavraSecreta.exe
Get-FileHash .\build\PalavraSecreta.exe -Algorithm SHA256
```

Confirma que o script terminou com sucesso e que o executável foi criado.

## 11. Executar a aplicação

A partir da pasta principal do projeto:

```powershell
.\build\PalavraSecreta.exe
```

Para utilizar a comunicação direta com NVDA, inicia previamente o leitor de ecrã.

## 12. Resolução de problemas

### Compilador não localizado

Confirma a instalação do MinGW-w64 e indica ao script o caminho correto do GCC.

### Executável já existente

Encerra o jogo, cria uma salvaguarda verificada e prepara o destino antes de executar novamente o script.

### Erros ou avisos de compilação

Analisa as mensagens apresentadas. Não desatives indiscriminadamente as verificações do compilador para ocultar problemas.

### Biblioteca NVDA não localizada

Consulta a documentação da dependência e confirma a arquitetura, a origem e a integridade da biblioteca.

### Problemas com os dicionários

Confirma a existência dos ficheiros na pasta data e utiliza o diretório de trabalho adequado.

## 13. Testes e manutenção

A compilação da aplicação não executa automaticamente toda a bateria de testes.

Consulta [Testes.md](Testes.md) para conhecer a metodologia, os resultados e os requisitos específicos das campanhas.

Antes de alterar o código, preserva uma versão funcional. Após uma alteração, recompila e executa os testes relevantes.

## 14. Documentação relacionada

- [Documentação técnica](DocumentacaoTecnica.md).
- [Manual do utilizador](ManualUtilizador.md).
- [Acessibilidade](Acessibilidade.md).
- [Testes](Testes.md).
- [Distribuição](Distribuicao.md).
- [Dependência NVDA](NVDA-DEPENDENCY.md).

## Compilação independente e acessibilidade NVDA - 9 de dezembro de 2026

A compilação do PalavraSecreta não exige a presença da biblioteca nvdaControllerClient.dll. O script Compilar.ps1 cria automaticamente a pasta build quando esta não existe.

Quando a biblioteca está presente, o script verifica o SHA-256 da versão anteriormente validada. Uma biblioteca com hash diferente é rejeitada. O script também impede a substituição acidental de um executável existente.

A compilação foi validada com e sem a biblioteca NVDA: 48 módulos, arquitetura x64, zero avisos e zero erros.

O jogo iniciou e terminou normalmente sem a biblioteca. Contudo, a leitura das opções da consola pelo NVDA não foi aprovada no ambiente de teste utilizado.

Com a biblioteca validada e o NVDA em execução, foram aprovadas cinco verificações manuais: arranque, mensagem inicial, leitura do menu principal, repetição através de R e encerramento.

A biblioteca é necessária para a comunicação direta com o NVDA e para reproduzir a experiência auditiva validada neste ambiente. Estes resultados não constituem uma certificação integral de acessibilidade.

A redistribuição pública da biblioteca NVDA continua pendente. A biblioteca não integra o conjunto de ficheiros destinado à publicação do código-fonte.

Esta atualização prevalece sobre eventuais instruções anteriores que apresentem a biblioteca NVDA ou a existência prévia da pasta build como requisitos obrigatórios de compilação.

A partir da pasta raiz do projeto, pode ser utilizado o comando seguinte, adaptando o caminho do compilador à instalação existente.

```powershell
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File .\scripts\Compilar.ps1 -Compiler C:\msys64\mingw64\bin\gcc.exe
```

A opção Bypass aplica-se apenas ao processo de compilação iniciado por este comando. Não altera permanentemente a política de execução.
