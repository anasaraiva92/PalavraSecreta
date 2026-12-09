# Componentes de terceiros

## 1. Licença própria do PalavraSecreta

O código próprio, os cabeçalhos, os testes, os scripts, a documentação própria e os dicionários desenvolvidos no projeto são disponibilizados sob a licença MIT.

Copyright (c) 2026 Ana Rita Saraiva.

Consultar o ficheiro [LICENSE](LICENSE).

A licença MIT não substitui nem altera as licenças dos componentes de terceiros.

## 2. NVDA Controller Client

- Entidade responsável: NV Access Limited.
- Componente: nvdaControllerClient.dll.
- Arquitetura: Windows x64.
- Licença identificada: GNU Lesser General Public License, versão 2.1.
- Integração: carregamento dinâmico.
- Biblioteca utilizada sem modificações.
- Tamanho: 266392 bytes.
- SHA256: 41160C1A1B2CF753D9FA51075EEF9DA0CA48415D59B1D0015AFFE5FCEA42285C.

A assinatura digital foi identificada como válida na análise local de 9 de dezembro de 2026. A versão exata do SDK não foi determinada.

Referências oficiais:

- https://www.nvaccess.org/
- https://github.com/nvaccess/nvda
- https://github.com/nvaccess/nvda/tree/master/extras/controllerClient

Documentação local:

- [Licença original da biblioteca](docs/NVDA-LICENSE.txt).
- [Informações da dependência](docs/NVDA-DEPENDENCY.md).

A biblioteca permanece disponível no ambiente local de desenvolvimento. A sua redistribuição pública fica pendente da identificação da versão e da verificação das obrigações de licenciamento aplicáveis, incluindo o acesso ao código-fonte correspondente.

A biblioteca não é abrangida pela licença MIT do PalavraSecreta.

## 3. Bibliotecas do Windows

A aplicação utiliza interfaces e bibliotecas do sistema operativo Windows, incluindo BCrypt, Kernel32, User32 e a biblioteca de execução C identificada como msvcrt.dll.

Estes componentes permanecem sujeitos às condições dos respetivos titulares. Não são relicenciados pelo PalavraSecreta nem serão copiados para o repositório como bibliotecas do sistema.

## 4. Ferramentas de desenvolvimento

O projeto utiliza GCC através do ambiente MinGW-w64, PowerShell e Python como ferramentas de desenvolvimento ou preparação de dados.

As ferramentas mantêm as respetivas licenças. A sua utilização não implica que sejam distribuídas juntamente com o projeto. Antes de publicar executáveis, devem ser verificadas as condições dos componentes de execução incorporados pelo compilador.

## 5. Dicionários

Os dois dicionários foram construídos durante o desenvolvimento do PalavraSecreta, conforme confirmação da autora.

Consultar [Origem dos dicionários](docs/OrigemDicionarios.md).

## 6. Política de publicação

A publicação do código próprio deve preservar os avisos de autoria e as licenças aplicáveis.

Os executáveis antigos, os executáveis de testes, os objetos de compilação, os dados pessoais de execução e a biblioteca NVDA não deverão integrar o repositório público inicial.

A preparação de uma distribuição executável será efetuada separadamente, após as verificações necessárias.
