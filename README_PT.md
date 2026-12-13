<img align="left" width="80" height="80" src="src/resources/icons/ngPost.png" alt="ngPost">

# ngPost Deluxe

[English](README.md) | [Français](README_FR.md) | [Deutsch](README_DE.md) | [Italiano](README_IT.md) | [Español](README_ES.md) | [Nederlands](README_NL.md) | **Português** | [中文](README_ZH.md)

**Um poster de Usenet rápido, gratuito e moderno para Windows, Linux e Docker.**<br/>
Comprima, adicione par2, ofusque e publique os seus ficheiros a partir de uma interface limpa (temas claro e escuro) ou da linha de comandos.

[![Latest release](https://img.shields.io/github/v/release/thenormal/ngPost-Deluxe)](https://github.com/thenormal/ngPost-Deluxe/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/thenormal/ngPost-Deluxe/total)](https://github.com/thenormal/ngPost-Deluxe/releases)
[![Build](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/build-windows.yml/badge.svg?branch=master)](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/build-windows.yml)
[![Tests](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/tests.yml/badge.svg?branch=master)](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/tests.yml)
[![Docker](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/docker.yml/badge.svg)](https://github.com/thenormal/ngPost-Deluxe/actions/workflows/docker.yml)
![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20Docker-lightgrey)
![Languages](https://img.shields.io/badge/interface-8%20languages-informational)
[![Licence: GPL v3](https://img.shields.io/badge/licence-GPL%20v3-blue)](LICENSE)

[![Download](https://img.shields.io/badge/Download-latest%20release-2ea44f?style=for-the-badge)](https://github.com/thenormal/ngPost-Deluxe/releases/latest)

**ngPost Deluxe** é uma versão revisitada e redesenhada do famoso uploader de Usenet **ngPost**.<br/>
É um fork de [mbruel/ngPost](https://github.com/mbruel/ngPost) (v4.16, licença GPL v3). Todo o mérito do programa original pertence ao autor, Matthieu Bruel.<br/>

### Primeiros passos
| Instalador do Windows | Windows portátil | Docker / Unraid |
|---|---|---|
| Transfira `ngPostDeluxe-v…-win64-setup.exe` (ou `win32`) da página [Releases](https://github.com/thenormal/ngPost-Deluxe/releases/latest). O 7-Zip está incluído. | Descompacte `ngPostDeluxe-v…-win64.zip` (ou `win32`) onde quiser e inicie `ngPostDeluxe.exe`. As definições estão no `ngPost.conf` junto ao programa. | Imagem `ghcr.io/thenormal/ngpost-deluxe` com um modelo para Unraid. Ver [docker/README.md](docker/README.md). |

> O Windows pode mostrar "O Windows protegeu o seu PC" porque o instalador não está assinado digitalmente: clique em **Mais informações** e depois em **Executar mesmo assim**.

### Início rápido
1. Instale e inicie o ngPost Deluxe.
2. Abra **Servers**, adicione o seu servidor Usenet e prima **Test connection**.
3. Abra **Quick Post** e arraste os seus ficheiros ou pastas para a janela. Para postar uma release por cada ficheiro ou pasta, use **Postagem Automática**. O perfil **Recomendado** é um bom ponto de partida (compressão, nome e palavra-passe aleatórios, par2 10 %).
4. Prima **Post Files**. O ficheiro NZB é escrito na pasta escolhida nas definições e cada envio aparece em **History**.

> Novo no ngPost Deluxe? Experimente **Postagem guiada** na barra lateral: faz algumas perguntas e prepara a publicação por si.

Já usa o ngPost? Copie o seu `ngPost.conf` para `%APPDATA%\ngPost Deluxe` e os seus servidores e definições ficam lá.

### Capturas de ecrã

| Postagem guiada (tema claro) | Quick Post (tema claro) |
|---|---|
| ![Postagem guiada (tema claro)](docs/screenshots/guided-post.png) | ![Quick Post (tema claro)](docs/screenshots/quick-post.png) |
| **Postagem Automática (tema claro)** | **Histórico** |
| ![Postagem Automática (tema claro)](docs/screenshots/auto-posting.png) | ![Histórico](docs/screenshots/history.png) |
| **Estatísticas (tema escuro)** | **Definições (tema escuro)** |
| ![Estatísticas (tema escuro)](docs/screenshots/statistics-dark.png) | ![Definições (tema escuro)](docs/screenshots/settings-dark.png) |
| **Servidores (tema escuro)** | **Início (tema claro)** |
| ![Servidores (tema escuro)](docs/screenshots/servers-dark.png) | ![Início](docs/screenshots/home.png) |
| **Ferramentas NZB (tema claro)** | **Pesquisa (tema claro)** |
| ![Ferramentas NZB](docs/screenshots/nzb-tools.png) | ![Pesquisa](docs/screenshots/search.png) |

### O que muda neste fork

**Fácil de usar**
-   **Postagem guiada**: um assistente na barra lateral que pergunta o que quer fazer (uma release, cada item, examinar uma pasta, vigiar uma pasta), o que postar, as opções e onde, e depois prepara a postagem com as mesmas verificações do Quick Post e da Postagem Automática. Lembra-se das últimas escolhas e pode iniciar várias postagens em conjunto
-   **Uma lista única dos posts**: a página Posts mostra todos os posts juntos (estado, barra de progresso, gráfico da velocidade, tamanho, tempo restante, NZB, palavra-passe e um registo de cada post com filtros e pesquisa). Cada post tem uma prioridade, pode ser pausado e reordenado (botões, clique direito, arrastar e largar) e a fila é mantida após um reinício. O Quick Post é agora um formulário que volta a ficar vazio depois de cada post
-   **Postagem Automática, redesenhada**: três escolhas claras (postar o que escolho, analisar uma pasta uma vez, vigiar uma pasta e postar o que chega), pré-visualização do que será postado com os tamanhos, estado da vigilância da pasta sempre visível (pasta, posts do dia, botão de pausa) e escolha do que acontece aos ficheiros depois: nada (por defeito), movê-los para uma pasta "Posted" ou apagá-los
-   **Perfis**: um perfil "Recomendado" já pronto (compressão, nome e palavra-passe aleatórios, par2 10 %) e os seus próprios perfis, guardados a partir do menu de Quick Post e Postagem Automática
-   **Perfis completos**: um perfil guarda também o modelo do nome (`{name}`, `{date}`, `{time}`, `{n}`), os newsgroups, os servidores e a pasta dos NZB. Os newsgroups e servidores podem ser escolhidos para cada post, também para as pastas vigiadas, e os newsgroups mais usados podem ser marcados como favoritos
-   **Verificações antes de postar**: uma janela em palavras simples com a correção num clique (nenhum servidor ou grupo, pastas sem compressão, rar / 7z ou par2 não encontrados, palavra-passe vazia, pasta NZB sem permissão de escrita...)
-   **Lembra as suas escolhas**: o Quick Post e o Auto Posting guardam as últimas opções e o perfil selecionado para o próximo arranque, e o botão Publicar fica sempre visível sob a página com deslocamento
-   **Ajuda no primeiro arranque**: uma barra diz o que falta (servidor, newsgroup) com um botão para a página certa; as **Definições** estão agora em cinco categorias
-   **Newsgroups**: uma caixa com "chips", sugestões e verificações, e um menu para escolher para onde vão os posts quando há vários grupos
-   **Nova interface**: barra lateral (Quick Post, Postagem Automática, Servidores, Definições, Histórico), páginas com cartões, opções avançadas ocultas até serem precisas, um novo ícone e um ecrã vazio que explica o que fazer. **Temas claro e escuro**, ou automático como o Windows (chave `theme`). Defina a variável de ambiente `NGPOST_NO_THEME` para voltar ao aspeto nativo
-   **Nova secção Servidores**: lista dos servidores com um indicador de estado e uma caixa ativo/inativo, ficha de detalhe (palavra-passe visível a pedido) e um botão **Testar ligação** que verifica o acesso. Alterar os servidores durante um envio já não pode fazer o ngPost falhar

**Informado**
-   **Estatísticas** (página Histórico, alternador Lista / Estatísticas): totais e gráficos do período escolhido (hoje, 7 dias, 30 dias, 12 meses, tudo): dados postados, velocidade, resultados, dias e horas mais ativos, grupos de notícias, servidores, como as postagens foram iniciadas e opções usadas, além de classificações. Exportação em documento PDF, página web, ficheiro CSV ou imagens PNG dos gráficos
-   **Página Histórico**: cada upload é registado (`ngPost_history.csv` ao lado da configuração, ou `POST_HISTORY`) com o estado, o número de ficheiros e a duração. A página lista-os com pesquisa, filtro por período, totais, palavras-passe ocultas até serem pedidas, cópia, exportação e pasta do NZB. Atenção: o ficheiro contém as palavras-passe dos arquivos em texto simples
-   **Notificações** quando os posts terminam ou falham: notificação do sistema, Discord, Telegram ou um webhook, uma mensagem no fim ou uma por cada post
-   **Mais notificações**: e-mail, ntfy, Gotify, Pushover e Slack, ao lado da notificação do sistema, Discord, Telegram e webhook (uma mensagem no fim ou uma por post, nunca as palavras-passe)
-   **Ficheiro NFO** escrito junto ao NZB (pode ser postado com os ficheiros, com a palavra-passe se quiser) e informações do vídeo com MediaInfo: duração, vídeo, áudio e legendas
-   **Ficheiro NFO em seis estilos** (Scene, Clean, Box, Elegant, Retro e o antigo Classic) com uma pré-visualização no programa, um banner do programa e uma opção só com caracteres ASCII
-   **Já postado?** Um aviso lista os itens que já estão no histórico, com uma caixa "Postar de novo", em vez de uma pergunta por cada post
-   **Diagnóstico**: o ngPost regista a duração e a velocidade de cada fase (compressão, par2, envio), os erros e os bloqueios, e o botão **Relatório de diagnóstico** guarda um relatório para analisar um problema. Palavras-passe, utilizadores e nomes de ficheiros são ocultados, nada é enviado

**Fiável**
-   **Artigos que falharam**: um artigo que falha é tentado de novo em outro servidor e numa segunda rodada; o botão **Repost missing Articles** posta só os que faltam e corrige o NZB; os arquivos originais são mantidos quando há artigos que falharam
-   **Fila**: os posts que não terminaram são guardados e oferecidos de novo no próximo início (`--resume_queue` na linha de comandos)
-   **Pastas vigiadas lembradas**: se o programa for fechado enquanto a Publicação automática vigia pastas, o arranque seguinte propõe vigiá-las de novo
-   **Senha errada**: o post para, com uma mensagem clara, quando o servidor recusa o login em todas as conexões
-   **Problemas mais claros**: um aviso quando a pasta temporária está sincronizada (OneDrive e semelhantes), uma mensagem quando os ficheiros de origem são lentos a ler e um erro claro com o nome do ficheiro ou pasta movidos antes da compressão (o 7-Zip já não os procura em todos os discos)
-   **Verificação**: quando o upload termina, o ngPost pergunta ao servidor por cada artigo (STAT) e diz se o post está completo, também num servidor de outro fornecedor; os artigos em falta são publicados de novo sozinhos e o NZB é corrigido (desativada por predefinição; Definições, Posts, ou `--verify` na linha de comandos). Os ficheiros originais só são apagados ou movidos depois da verificação
-   **Um post continua onde parou**: depois de um reinício, de uma falha ou de ligações perdidas, usam-se os arquivos e os ficheiros par2 já preparados e só se enviam os artigos que ainda não estão no servidor
-   **Servidores de reserva**: um servidor marcado como «backup» só é usado quando todas as outras ligações se perdem ou são recusadas, assim o post continua sozinho
-   **Disponibilidade dos posts**: **Verificar um NZB** (página Histórico ou `--check`) mostra, ficheiro a ficheiro, quanto de um post ainda está nos servidores; uma vez por hora, quando não se publica nada, os posts antigos do histórico são verificados de novo e é avisado quando um começa a desaparecer (desativada por predefinição; `--check_old`). Clique direito no Histórico: **Publicar de novo**, **Escrever de novo o ficheiro NFO**, **Verificar de novo**; **Verificar de novo** funciona também em vários posts selecionados, com uma só janela de progresso e um só resumo. Se o histórico não tem a palavra-passe de um post, é lida do NZB

**Novo aspeto, Pesquisa e NZB** (1.7)
-   **Novo aspeto**: uma página **Início** com um guia para o primeiro arranque, uma barra lateral com indicadores, a pesquisa rápida **Ctrl+K** (uma página, uma publicação ou uma ação), filtros por estado na página Publicações e animações leves (podem ser desligadas)
-   **Pesquisa na Usenet**: a página **Pesquisa** usa os seus indexadores com a API Newznab (o padrão do Sonarr, Radarr e SABnzbd): todos os indexadores juntos, verificação da disponibilidade, histórico e pesquisas guardadas com aviso dos resultados novos
-   **Envio para o SABnzbd ou NZBGet**: a partir da Pesquisa e depois da publicação (cópia numa pasta, envio para um endereço ou um programa de descarga, com novas tentativas se falhar). O Histórico mostra **NZB enviado**
-   **Ferramentas NZB**: ver o conteúdo de um NZB, mudar o título e a palavra-passe, juntar, dividir, tirar os ficheiros repetidos e verificar os ficheiros descarregados com um ficheiro **SFV**. O NZB que abre nunca é alterado
-   **Pré-visualização antes de publicar**: arquivos, par2, Articles, espaço temporário e tempo de envio (`--dry_run` na linha de comandos), e um aviso no registo quando a pasta temporária pode ser demasiado pequena
-   **Ficheiro de controlo SFV** na publicação, **ficheiro NFO sem publicidade** e mais perfis prontos (Rápido, Proteção máxima, Nome oculto, Manter os arquivos)
-   **Copiar NZB** a partir da página Publicações, um NZB largado em qualquer página abre-se nas Ferramentas NZB, e uma **pesquisa de newsgroups** no seu servidor enquanto escreve

**Rápido e sob controlo**
-   **ParPar** (um gerador de par2 muito mais rápido) está incluído para Windows 64 bits (v0.4.6, domínio público) e é usado automaticamente quando `parpar.exe` está na pasta do ngPost. O par2cmdline de 64 bits foi removido do pacote; a versão de 32 bits continua para Windows 32 bits
-   **Compressão mais rápida no Windows**: a saída do 7-Zip / rar passa a ser lida à medida que chega (um post de 115 MB esperava 200 s, agora 1 s)
-   **Limite de velocidade**: uma velocidade máxima de envio em MB/s para todas as ligações e todas as publicações em conjunto (Definições, Publicações, Upload; `--max_speed` na linha de comandos), para que o resto da sua ligação continue utilizável. Pode ser alterado durante a publicação
-   **Codificação muito mais rápida**: a codificação yEnc e o CRC32 usam as instruções mais rápidas do processador ([rapidyenc](https://github.com/animetosho/rapidyenc), domínio público): 13 a 27 vezes mais rápida num núcleo e cerca de 65 % menos de CPU ao publicar
-   **Teste de velocidade de um servidor** (página Servidores ou `--speed_test`): experimenta 1, 2, 4, 8... ligações, mede a velocidade e o tempo de resposta, aconselha o número de ligações e o tamanho dos artigos e aplica-os com um clique

**Segurança**
-   **Correção de segurança**: possível estouro de heap no buffer de codificação yEnc (com certos dados, a saída podia exceder o buffer)
-   **Palavra-passe do arquivo fora da linha de comandos**: o 7-Zip recebe-a na entrada padrão e o rar através da variável de ambiente `RAR`, por isso já não aparece na lista de processos

**Pacotes e idiomas**
-   **Imagem Docker** da versão de linha de comandos: vigia uma pasta e publica tudo o que chega, com um modelo para **Unraid** e um guia para usar atrás de uma VPN
-   **Instalador para Windows** (64 e 32 bits, com **7-Zip incluído**) e pacotes ZIP portáteis, criados automaticamente no GitHub e publicados nas Releases (`ngPostDeluxe.exe`)
-   **Aviso de nova versão**: uma vez por dia o programa pergunta ao GitHub pela última versão e mostra um botão "Versão X disponível" na barra lateral (não descarrega nada; pode ser desativado nas Definições)
-   **Ajuda em 8 idiomas**, um botão **Feedback** na janela Sobre (abre um novo problema no GitHub já preenchido) e as notificações no relatório de diagnóstico

**Definições e ferramentas**
-   **Exportar e importar as definições**: leve definições, perfis, notificações e servidores para outro computador (Definições, Histórico e fila; `--export_settings` e `--import_settings`). As palavras-passe, os tokens e as pastas do computador nunca estão no ficheiro
-   **NZB_POST_CMD**: os marcadores podem conter espaços (um caminho como `C:\Minhas pastas\arquivo.nzb` continua sendo UM argumento) e o comando é iniciado em segundo plano (o ngPost não espera mais por ele, então o código de saída deixa de ser registrado)
-   **RAR_EXTRA e PAR2_ARGS**: são interpretados respeitando as aspas duplas. O 7-Zip é reconhecido pelo nome do programa e não pelo caminho completo
-   **Gravação automática**: cada alteração das definições é gravada automaticamente (o ficheiro anterior é mantido como `ngPost.conf.bak`)

Os instaladores e pacotes portáteis para Windows e a imagem Docker estão em [Releases](https://github.com/thenormal/ngPost-Deluxe/releases/latest). Nos outros sistemas, compile-o a partir do código-fonte (ver abaixo).<br/>

A lista completa de alterações de cada versão está nas [notas de lançamento](https://github.com/thenormal/ngPost-Deluxe/releases) e no [roteiro](ROADMAP.md).

### Principais funções
-   **Poster de Usenet em linha de comando e com uma GUI agradável** para arquivos binários, desenvolvido em **C++11/Qt5**
-   foi projetado para ser **o mais rápido possível** e oferecer TODAS as funções importantes **para postar dados de forma simples e segura**.
-   pode **compactar** (com o seu programa rar externo) e **gerar os arquivos par2** antes de postar!
-   tem uma **fila** para preparar vários posts (principalmente na GUI com abas).
-   **empacota o post seguinte enquanto envia o atual** (compactação + geração de par2)
-   pode **automatizar** posts **varrendo pastas** e postando cada arquivo/pasta separadamente depois de compactá-los (opcionalmente com nome de arquivo e senha aleatórios) e gerar o par2!
-   pode **monitorar pastas e postar cada novo arquivo/pasta** separadamente depois de compactá-los.
-   pode **apagar automaticamente arquivos/pastas após o post** (apenas no monitoramento da GUI e com --auto e --monitor juntos na linha de comando)
-   pode **executar um COMANDO ou script** depois de cada post (veja NZB_POST_CMD no arquivo de configuração)
-   pode **desligar o computador** quando todos os posts terminarem
-   **perfis** de opções, **ficheiro NFO** com as informações do vídeo (MediaInfo), **verificações antes de postar**, aviso do que já está no histórico e **notificações** (sistema, Discord, Telegram, webhook)
-   assistente **Postagem guiada** e **Estatísticas** dos seus uploads (gráficos, exportação para PDF, página web, CSV ou PNG)
-   está **traduzido para chinês, holandês, inglês, francês, alemão, italiano, português e espanhol**.

### Palavras-chave de configuração alteradas neste fork
O arquivo de configuração funciona como no projeto original (padrão: **~/.ngPost** no Linux e Mac, **ngPost.conf** na pasta de instalação no Windows). Aqui estão listadas apenas as palavras-chave cujo comportamento mudou:

- **NZB_POST_CMD**: comando executado após cada post. Os marcadores podem conter espaços e o comando é iniciado em segundo plano (o código de saída não é registrado)
- **RAR_EXTRA**: para personalizar o comando rar (não é preciso indicar 'a', '-idp' nem '-r'). Desnecessário para o 7-zip, exceto se quiser mudar o nível de compressão.
- **PAR2_PATH**: para mudar o gerador de par2 e poder usar o [Parpar](https://github.com/animetosho/ParPar) ou o [Multipar](http://hp.vector.co.jp/authors/VA021385/). (o par2cmdline é o gerador incluído por padrão; no Windows 64 bits o ParPar é usado automaticamente se `parpar.exe` estiver na pasta do ngPost)
- **PAR2_ARGS**: para personalizar o comando par2, sobretudo se escolher um programa diferente do par2cmdline padrão
- **theme**: tema da interface, `AUTO` (como o Windows), `LIGHT` ou `DARK`
- **history**: `ON` (predefinido) ou `OFF`, histórico dos uploads mostrado na página Histórico. Sem **POST_HISTORY** o ficheiro é `ngPost_history.csv` ao lado da configuração. São adicionadas novas colunas no fim de cada linha: estado, número de ficheiros, duração e ficheiro NZB; a partir da v1.4 também os servidores, as opções, como a postagem foi iniciada e o tamanho exato
- **move_posted**: pasta para onde a Postagem Automática move cada ficheiro ou pasta depois de postado (junto a cada item é criada uma pasta com um nome como `Posted`, um caminho completo é usado tal como está); também `--move_posted`
- **warn_duplicates**: `ON` (por defeito) ou `OFF`, avisa (GUI) ou ignora (linha de comandos) o que já está no histórico; `--allow_repost` posta na mesma
- **limit_speed** (`ON` / `OFF`) e **max_speed** (MB/s): velocidade máxima de envio para todas as ligações em conjunto, também `--max_speed`; só `max_speed` ativa o limite (útil com Docker)
- **gen_nfo**, **nfo_in_post**, **nfo_password**, **nfo_media** (`ON` / `OFF`), **mediainfo_path** e **nfo_text**: ficheiro NFO escrito junto ao NZB, postado com os ficheiros, com a palavra-passe, com as informações do MediaInfo; caminho do MediaInfo; texto livre acrescentado no fim
- **profile**: os perfis de opções guardados a partir da GUI, uma linha por perfil (é melhor geri-los pelo menu de Quick Post e Postagem Automática do que à mão)
- **quick_options**, **auto_options**, **quick_profile** e **auto_profile**: as opções e o perfil do Quick Post e do Auto Posting ao fechar o programa, escritos pelo próprio programa (não é preciso editá-los)
- **check_updates**: `ON` (por defeito) ou `OFF`, uma vez por dia a interface procura uma versão nova no GitHub (a linha de comandos e o Docker nunca o fazem)
- **notify_discord**, **notify_telegram_token**, **notify_telegram_chat**, **notify_webhook** e **notify_when** (`all_done` ou `each`): notificações quando os posts terminam. Trate os endereços e o token como palavras-passe

### Compilar
#### Linux
Dependências (Ubuntu / Debian):
```
sudo apt install build-essential qtbase5-dev qt5-qmake libssl-dev
```
Compilar a versão gráfica, ou apenas a de linha de comandos (não são precisas as bibliotecas gráficas do Qt):
```
# GUI
cd src && qmake ngPost.pro && make -j$(nproc)

# command line only, in its own folder
mkdir build-cmd && cd build-cmd && qmake ../src/ngPost_cmd.pro && make -j$(nproc)
```
O executável **ngPost** é criado na pasta onde compilou: copie-o para uma pasta do seu PATH.

#### Windows
Instale o [Qt 5.15](https://www.qt.io/download) com MinGW e abra `src/ngPost.pro` no Qt Creator, ou a partir de uma linha de comandos do Qt: `mkdir build && cd build && qmake ../src/ngPost.pro CONFIG+=release && mingw32-make`. O programa chama-se `ngPostDeluxe.exe`. O instalador é criado com o [Inno Setup](https://jrsoftware.org/isinfo.php) (`installer/ngPostDeluxe.iss`); todos os passos dos pacotes oficiais estão em `.github/workflows/build-windows.yml`.

#### Docker
Versão de linha de comandos num contentor (ver [docker/README.md](docker/README.md)):
```
docker build -t ngpost-deluxe .
```

#### Outros sistemas
Como é feito em C++/Qt, pode ser compilado e executado em qualquer sistema (macOS, Android...): o mais fácil é [instalar o Qt](https://www.qt.io/download) e abrir `src/ngPost.pro` no Qt Creator.

### Documentação completa
As opções da linha de comando, a lista completa das palavras-chave de configuração e os guias de instalação são os do projeto original: veja o [README do ngPost](https://github.com/mbruel/ngPost#readme). Os guias de instalação de lá se referem aos binários originais, não a este fork.

### FAQ

**O Windows diz «O Windows protegeu o seu PC». É seguro?**<br/>
O instalador não está assinado digitalmente (uma assinatura custa dinheiro), por isso o SmartScreen avisa para qualquer programa desconhecido. Clique em **Mais informações** e depois em **Executar mesmo assim**. O programa é de código aberto e os pacotes são compilados automaticamente a partir deste repositório.

**Onde estão as minhas definições e o meu histórico?**<br/>
Com o instalador: em `%APPDATA%\ngPost Deluxe` (`ngPost.conf` e `ngPost_history.csv`). Com a versão portátil: `ngPost.conf` junto ao programa. Se existir um `ngPost.conf` junto a `ngPostDeluxe.exe`, é usado em vez do de `%APPDATA%`. O histórico pode ser movido com `POST_HISTORY`.

**Como mantenho as definições do ngPost original?**<br/>
Feche o ngPost Deluxe, copie o seu antigo `ngPost.conf` para `%APPDATA%\ngPost Deluxe` e, se tiver uma linha `PAR2_PATH` que aponte para uma pasta antiga, apague-a (o programa usará o seu próprio ParPar). O seu antigo `ngPost_history.csv` também é lido: copie-o para junto da configuração ou mantenha o caminho em `POST_HISTORY`.

**Algo não funciona (compressão, par2, envio…). O que posso fazer?**<br/>
Prima **Diagnostic report** no registo e anexe o ficheiro a uma [issue](https://github.com/thenormal/ngPost-Deluxe/issues). As palavras-passe, os nomes de utilizador e os nomes de ficheiros são mascarados e nada é enviado.

**Tenho de instalar o 7-Zip ou o rar?**<br/>
Não: o 7-Zip está incluído no instalador e no pacote portátil. Nas definições pode escolher outro 7-Zip ou o WinRAR.

**O histórico é privado?**<br/>
Contém as palavras-passe dos arquivos em texto simples: mantenha privados o `ngPost_history.csv` e o `ngPost.conf` (que contém o acesso ao seu servidor) e não os anexe a uma issue pública.

### Licença
O [**ngPost**](https://github.com/mbruel/ngPost) é distribuído sob a licença **GPL v3** (ver [LICENSE](LICENSE)). Copyright (C) 2020 Matthieu Bruel. O ngPost Deluxe é um fork mantido por [thenormal](https://github.com/thenormal).

### Perguntas / Problemas / Pedidos
- para perguntas sobre este fork, entre em contato com o mantenedor no GitHub: [thenormal](https://github.com/thenormal)
- para o programa original, consulte o [projeto original](https://github.com/mbruel/ngPost) e o autor Matthieu Bruel

### Idiomas suportados
Atualmente o ngPost está traduzido para chinês, holandês, inglês, francês, alemão, italiano, português e espanhol (a tradução italiana foi adicionada neste fork).<br/>
Se quiser traduzir o ngPost para o seu idioma, é fácil (há uma GUI prática para isso: QtLinguist). Os arquivos de tradução estão na pasta **src/lang**.

### Agradecimentos
- Matthieu Bruel (mbruel) por criar o ngPost e publicá-lo sob a GPL v3
- Uukrull pelos testes intensivos, pelo feedback e por compilar todos os pacotes de MacOS.
- awsms pelos testes em um servidor real com conexão de 10 Gb/s, que ajudaram a melhorar a velocidade de envio do ngPost e o suporte a multithreading
- animetosho pelo desenvolvimento do ParPar, o gerador de par2 mais rápido de todos!
- demanuel pelo desenvolvimento do NewsUP, que foi o meu primeiro poster
- noobcoder1983, tensai e depois yuppie pela tradução alemã
- tiriclote pela tradução espanhola
- hunesco pela tradução portuguesa
- Peng pela tradução chinesa
- todos os usuários do ngPost ;)

### Apoie este fork
O ngPost Deluxe é gratuito. Se lhe for útil, pode apoiar o seu desenvolvimento no Ko-fi:<br/>
[![Ko-fi](https://img.shields.io/badge/Ko--fi-support%20ngPost%20Deluxe-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/thenormal)

### Apoie o autor original
O ngPost foi criado por Matthieu Bruel. Se você usa o aplicativo e quer contribuir com o esforço, faça-o pelo [projeto original](https://github.com/mbruel/ngPost).
