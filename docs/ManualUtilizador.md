# Manual do utilizador — PalavraSecreta

Autora: Ana Rita Saraiva.

## 1. Bem-vindo ao PalavraSecreta

O PalavraSecreta é um jogo de descoberta de palavras portuguesas inspirado no tradicional jogo da forca. Foi desenvolvido para permitir a participação de jogadores com diferentes necessidades de acessibilidade.

O objetivo consiste em descobrir uma palavra secreta, tentando letras ou escrevendo a palavra completa.

Podes jogar sozinho, com outra pessoa ou utilizar o modo de treino.

## 2. Requisitos

- Computador com Windows de 64 bits.
- Teclado.
- Executável PalavraSecreta.exe.
- Dicionários fornecidos com o jogo.
- NVDA em execução, caso pretendas utilizar a comunicação direta com este leitor de ecrã.

A biblioteca nvdaControllerClient.dll deve estar junto do executável para permitir a comunicação direta com o NVDA.

O jogo também apresenta informação textual e pode funcionar sem esta comunicação direta.

## 3. Como iniciar o jogo

Estas instruções destinam-se à estrutura local de desenvolvimento atualmente validada.

1. Abre o PowerShell.
2. Acede à pasta principal do PalavraSecreta.
3. Executa o programa mantendo a pasta principal como diretório de trabalho.

Exemplo:

```powershell
# Abre o PowerShell na pasta raiz do projeto antes de continuar.
.\build\PalavraSecreta.exe
```

Aguarda pela mensagem inicial e pelo menu principal.

Se utilizares o NVDA, inicia-o antes de abrir o jogo.

## 4. Navegação pelo teclado

Para selecionar uma opção, escreve o número correspondente e carrega em Enter.

Não é necessário utilizar o rato.

Quando a opção R estiver disponível, escreve R e carrega em Enter para repetir a informação apresentada.

Lê ou escuta sempre as opções antes de responder, porque o significado dos números depende do menu atual.

## 5. Menu principal

| Opção | Função |
| --- | --- |
| 1 | Jogar individualmente |
| 2 | Jogar com dois jogadores |
| 3 | Modo de treino |
| 4 | Consultar classificações |
| 5 | Consultar histórico |
| 6 | Ajuda e instruções |
| 7 | Configurar apresentação |
| 8 | Recuperar resultado pendente |
| 0 | Sair da aplicação |

A opção R permite repetir o menu quando disponibilizada.

## 6. Categorias de palavras

O dicionário principal contém 1790 palavras portuguesas distribuídas por 12 categorias.

- Animais.
- Alimentação.
- Geografia.
- Tecnologia.
- Música.
- Desporto.
- Profissões.
- Natureza.
- Objetos.
- Transportes.
- Cultura.
- Geral.

Quando o menu de categorias for apresentado, escolhe o número correspondente à categoria pretendida. A opção 0 permite selecionar todas as categorias.

## 7. Dificuldades

| Dificuldade | Comprimento da palavra | Erros permitidos | Pistas |
| --- | --- | --- | --- |
| 1. Fácil | 4 a 6 letras | 5 | 3 |
| 2. Médio | 7 a 9 letras | 6 | 2 |
| 3. Difícil | 10 a 64 letras | 7 | 1 |

Os limites de erros e pistas indicados aplicam-se às modalidades competitivas.

No treino não existe limite de erros e o número inicial de pistas corresponde ao comprimento da palavra.

## 8. Jogar individualmente

1. Seleciona a opção 1 do menu principal.
2. Introduz o nome do jogador quando solicitado.
3. Escolhe uma categoria.
4. Escolhe a dificuldade.
5. Aguarda pela apresentação da palavra oculta.
6. Utiliza as opções da partida para descobrir a palavra.
7. Consulta o resultado apresentado no final.

O computador seleciona a palavra de acordo com a categoria e a dificuldade escolhidas.

## 9. Opções durante uma partida

| Opção | Função |
| --- | --- |
| 1 | Tentar uma letra |
| 2 | Tentar a palavra completa |
| 3 | Pedir uma pista |
| 4 | Consultar o estado da partida |
| 5 | Consultar as letras tentadas |
| 6 | Consultar as instruções |
| 7 | Alterar o modo de apresentação |
| 0 | Abandonar a partida |

A opção R pode ser utilizada quando estiver disponível.

## 10. Tentar letras e palavras

Para tentar uma letra, seleciona a opção 1, escreve a letra solicitada e carrega em Enter.

Uma letra correta revela todas as suas ocorrências. Uma letra incorreta acrescenta um erro. Repetir uma letra anteriormente tentada não acrescenta erros nem tentativas.

Para tentar a palavra completa, seleciona a opção 2 e escreve a tua resposta. Uma resposta válida, mas incorreta, acrescenta um erro.

As letras portuguesas com acentos são suportadas. Uma letra acentuada é diferente da mesma letra sem acento. Por exemplo, a e á são letras distintas para efeitos de comparação.

Ganhas quando descobres todas as letras ou acertas na palavra completa.

## 11. Pedir pistas e consultar informações

A opção 3 permite pedir uma pista. A pista revela a primeira letra ainda oculta e todas as suas ocorrências.

Uma pista não acrescenta erros nem tentativas, mas reduz o número de pistas disponíveis. Uma pista pode completar a palavra e permitir ganhar a partida.

A opção 4 permite consultar o estado da partida, incluindo a palavra parcialmente descoberta, os erros, as tentativas e as pistas.

A opção 5 permite consultar as letras tentadas, incluindo as reveladas através de pistas.

A opção 6 apresenta as instruções. Consultar informações não gasta tentativas.

## 12. Jogar com dois jogadores

1. Seleciona a opção 2 do menu principal.
2. Introduz os nomes dos dois participantes quando solicitado.
3. Escolhe a dificuldade.
4. Identifica o jogador responsável pela escolha da palavra.
5. Esse jogador introduz a palavra secreta.
6. O outro jogador tenta descobrir a palavra.
7. Consulta o resultado da partida.
8. Decide se pretendes continuar ou terminar a sessão.

Os nomes dos participantes devem ser diferentes.

Se o jogador que tenta descobrir a palavra conseguir fazê-lo, ganha a partida. Se esgotar os erros permitidos, ganha o jogador que escolheu a palavra.

Os papéis alternam entre partidas. A sessão acompanha as vitórias dos participantes.

No menu de continuação, a opção 1 permite jogar outra partida e a opção 0 termina a sessão.

Durante a introdução da palavra secreta, garante que o adversário não consegue vê-la nem ouvi-la através de um leitor de ecrã. Utiliza auscultadores ou combina uma forma de manter a palavra em segredo.

## 13. Modo de treino

1. Seleciona a opção 3 do menu principal.
2. Responde aos pedidos de configuração apresentados.
3. Escolhe a categoria e a dificuldade.
4. Pratica utilizando letras, palavras completas e pistas.

Não existe limite de erros neste modo. O número inicial de pistas corresponde ao comprimento da palavra.

Os resultados do treino são registados no histórico, mas não atribuem pontos para a classificação geral.

## 14. Configurar a apresentação

Seleciona a opção 7 do menu principal ou a opção 7 durante uma partida.

| Opção | Apresentação |
| --- | --- |
| 1 | Modo visual |
| 2 | Modo acessível |
| 3 | Modo combinado |
| 0 | Voltar |

O modo visual apresenta o desenho do boneco e a representação visual da palavra.

O modo acessível apresenta descrições textuais adequadas aos leitores de ecrã.

O modo combinado reúne os elementos visuais e as descrições acessíveis. É o modo inicial predefinido.

Se utilizares um leitor de ecrã e preferires uma apresentação exclusivamente textual, experimenta o modo acessível.

## 15. Utilizar o NVDA

1. Inicia o NVDA antes de abrir o jogo.
2. Confirma que o volume da voz está adequado.
3. Abre o PalavraSecreta.
4. Escuta a mensagem inicial e as opções disponíveis.
5. Utiliza a opção R quando precisares de repetir a informação e essa opção estiver disponível.

Não é necessário alterar permanentemente as preferências do NVDA para utilizar o jogo.

Se a comunicação direta não estiver disponível, a informação continua a ser apresentada em texto na consola.

A comunicação por voz foi validada. A utilização com uma linha Braille física não foi validada nesta fase.

## 16. Pontuações e classificações

Cada vitória competitiva atribui 10 pontos ao vencedor. As partidas abandonadas e de treino não atribuem pontos.

Para consultar as classificações, seleciona a opção 4 do menu principal.

| Opção | Função |
| --- | --- |
| 1 | Consultar classificação geral |
| 2 | Consultar pontuação individual |
| 3 | Alterar modo de apresentação |
| 0 | Voltar ao menu principal |

Para consultar uma pontuação individual, segue as instruções apresentadas e introduz o nome do jogador solicitado.

## 17. Consultar o histórico

Seleciona a opção 5 do menu principal. O histórico permite consultar partidas anteriormente registadas.

| Opção | Função |
| --- | --- |
| 1 | Apresentar página atual |
| 2 | Pesquisar por jogador |
| 3 | Filtrar por modalidade |
| 4 | Filtrar por resultado |
| 5 | Filtrar por dificuldade |
| 6 | Filtrar por categoria |
| 7 | Limpar todos os filtros |
| 8 | Alterar ordem de apresentação |
| 9 | Alterar modo de apresentação |
| 10 | Página seguinte |
| 11 | Página anterior |
| 12 | Consultar detalhes de uma partida |
| 13 | Consultar filtros ativos |
| 0 | Regressar ao menu principal |

Podes combinar filtros para localizar partidas específicas. Para voltar a consultar todos os registos, utiliza a opção 7.

A consulta do histórico não corresponde ao início de uma nova partida.

## 18. Recuperar resultados pendentes

Se o jogo apresentar um aviso relativo a um resultado pendente, segue as instruções apresentadas.

A opção 8 do menu principal permite tentar recuperar esse resultado.

Não elimines manualmente os ficheiros de recuperação enquanto existir um resultado pendente. Evita abrir várias instâncias do jogo em simultâneo.

## 19. Abandonar uma partida e sair do jogo

Durante uma partida, seleciona a opção 0 e confirma a decisão quando solicitado.

Para sair da aplicação, regressa ao menu principal e seleciona a opção 0.

Respeita eventuais avisos de recuperação ou gravação antes de fechar a consola.

Evita terminar o processo à força durante uma gravação.

## 20. Dados guardados

O jogo guarda localmente o histórico e as pontuações na pasta runtime.

Não necessita de uma conta online para jogar.

Para preservar os teus resultados, efetua cópias de segurança com o jogo encerrado. Não partilhes ficheiros de histórico que contenham nomes ou outros dados que pretendas manter privados.

## 21. Resolução de problemas

### Não consigo iniciar o jogo

Confirma a localização do executável, a arquitetura do Windows e a presença dos dicionários. Utiliza o diretório de trabalho indicado na secção 3.

### Não consigo ouvir a informação através do NVDA

Confirma que o NVDA está em execução, verifica o volume e confirma a presença da biblioteca junto do executável. Experimenta o modo acessível.

### Não consigo descobrir uma palavra com acentos

Escreve a letra com o acento correspondente. O jogo distingue letras acentuadas de letras não acentuadas.

### O jogo apresenta um aviso de outra instância

Encerra normalmente a outra instância antes de tentar novamente. Não elimines o ficheiro de bloqueio enquanto o jogo estiver em execução.

### Existe um resultado pendente

Utiliza a opção 8 do menu principal e segue as mensagens apresentadas.

### Prefiro jogar sem cores

A informação do jogo é apresentada em texto. A variável de ambiente NO_COLOR, quando possui um valor não vazio, permite desativar as cores.

Para iniciar uma sessão sem cores no PowerShell:

```powershell
$env:NO_COLOR = '1'
.\build\PalavraSecreta.exe
```

Depois de sair do jogo, podes remover essa variável da sessão atual:

```powershell
Remove-Item Env:NO_COLOR -ErrorAction SilentlyContinue
```

## 22. Informações adicionais

Consulta a opção 6 do menu principal sempre que precisares de recordar as regras.

Para informações sobre a implementação, consulta [DocumentacaoTecnica.md](DocumentacaoTecnica.md).

Este manual descreve a versão local validada em 8 de dezembro de 2026. A distribuição pública ainda depende da preparação do pacote e da verificação das licenças aplicáveis.

Algumas confirmações auditivas específicas relativas ao histórico e às classificações permanecem pendentes.

Bom jogo!

## Compilação independente e acessibilidade NVDA - 9 de dezembro de 2026

A compilação do PalavraSecreta não exige a presença da biblioteca nvdaControllerClient.dll. O script Compilar.ps1 cria automaticamente a pasta build quando esta não existe.

Quando a biblioteca está presente, o script verifica o SHA-256 da versão anteriormente validada. Uma biblioteca com hash diferente é rejeitada. O script também impede a substituição acidental de um executável existente.

A compilação foi validada com e sem a biblioteca NVDA: 48 módulos, arquitetura x64, zero avisos e zero erros.

O jogo iniciou e terminou normalmente sem a biblioteca. Contudo, a leitura das opções da consola pelo NVDA não foi aprovada no ambiente de teste utilizado.

Com a biblioteca validada e o NVDA em execução, foram aprovadas cinco verificações manuais: arranque, mensagem inicial, leitura do menu principal, repetição através de R e encerramento.

A biblioteca é necessária para a comunicação direta com o NVDA e para reproduzir a experiência auditiva validada neste ambiente. Estes resultados não constituem uma certificação integral de acessibilidade.

A redistribuição pública da biblioteca NVDA continua pendente. A biblioteca não integra o conjunto de ficheiros destinado à publicação do código-fonte.

Esta atualização prevalece sobre eventuais instruções anteriores que apresentem a biblioteca NVDA ou a existência prévia da pasta build como requisitos obrigatórios de compilação.

Para reproduzir a experiência auditiva validada, é necessário ter o NVDA em execução e a biblioteca compatível junto do executável. Sem a biblioteca, a leitura das opções não foi aprovada no ambiente testado.
