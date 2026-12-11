# Primeiros passos

Esta página leva-o desde uma instalação nova até à sua primeira publicação.

## O que precisa

- Uma conta num **fornecedor de Usenet** (nome do host, porta, nome de utilizador e palavra-passe).
- Os ficheiros ou pastas que quer publicar.
- Opcionalmente, as ferramentas para comprimir (**7-Zip** ou **RAR**) e para criar ficheiros par2 (**ParPar** ou **par2**). O instalador do Windows já inclui o 7-Zip e o ParPar.

## A sua primeira publicação

Enquanto não houver um servidor e um newsgroup definidos, uma barra azul no topo de Postagem Rápida e de Postagem Automática diz-lhe o que falta, com um botão que abre a página certa. Desaparece sozinha.

1. Abra **Servidores**, adicione o seu fornecedor e carregue em **Testar ligação**. Veja [Servidores e ligações](02-servers.md).
2. Abra **Definições**, categoria **Publicações**, cartão **Newsgroups**, e adicione pelo menos um newsgroup. Veja [Newsgroups](03-newsgroups.md).
3. Abra **Postagem Rápida**, carregue em **Selecionar ficheiros** (ou arraste ficheiros e pastas para a janela).
4. Escolha as opções que quer (compressão, par2, palavra-passe) e carregue em **Postar Arquivos**.
5. Acompanhe o progresso na parte de baixo da janela e no registo. No fim, o **ficheiro NZB** é guardado e mostrado no registo.

O ficheiro NZB é o «mapa» da sua publicação: sem ele ninguém consegue encontrar os artigos, sobretudo se usar a ofuscação. Guarde-o bem.

## Onde está cada coisa

A barra da esquerda tem um ícone para cada página (um número mostra as publicações em curso, ou as publicações novas das pesquisas guardadas):

- **Início**: a página com que o programa abre. Os números do dia, o gráfico da velocidade total, os avisos (por exemplo Articles em falta, com os botões **Verificar de novo** e **Publicar de novo**), as publicações em curso e as últimas publicações. Enquanto não houver um servidor e um newsgroup configurados, mostra em vez disso três passos (adicionar o servidor, escolher um newsgroup, publicar) e um botão para importar uma configuração existente. Nas **Definições** pode escolher abrir em **Publicações** (**Abrir sempre no Início**).
- **Postagem guiada**: responda a algumas perguntas e a publicação é preparada por si. Veja [Postagem guiada](01b-guided-post.md).
- **Quick Post**: publique já ficheiros e pastas.
- **Auto Posting**: analisar ou vigiar pastas.
- **Publicações**: as publicações em curso, com filtros por estado.
- **Pesquisa**: encontre publicações na Usenet com os seus indexadores. Veja [Pesquisa](08b-search.md).
- **Ferramentas NZB**: ver, juntar, dividir e limpar ficheiros NZB. Veja [Ferramentas NZB](09c-nzb-tools.md).
- **Servidores**: os seus fornecedores de Usenet, indexadores e programas de transferência.
- **Definições**: opções por defeito do programa, em cinco categorias (Geral, Publicações, Ficheiros NZB, Notificações, Histórico e fila).
- **Histórico**: tudo o que publicou, com as suas [estatísticas](09b-statistics.md).
- **Ajuda**: esta secção.

Pode largar ficheiros e pastas em qualquer página para os publicar.

## Pesquisa rápida

**Ctrl+K** (ou o botão **Ir para...** no topo da barra da esquerda) abre uma janela para saltar para uma página, uma publicação, o Histórico ou uma ação: escreva algumas letras e prima Enter. Pesquisa em todo o Histórico; quando há mais resultados do que linhas, a última linha abre-os todos na página Histórico.

## Aspeto e área de notificação

Nas **Definições**, categoria **Geral**, pode escolher o tema (claro, escuro ou **Seguir o Windows**), **Reduzir animações**, e mostrar um ícone na **área de notificação** com a velocidade e um menu (Abrir, **Pausar tudo**, Sair). Com **Ao fechar a janela, continuar na área de notificação** as publicações continuam depois de fechar a janela. Um clique na notificação de uma publicação abre-a. Se iniciar o ngPost outra vez enquanto já está em execução (escondido na área de notificação, por exemplo), a janela em execução passa para o primeiro plano e a nova cópia fecha-se; um ficheiro `.nzb` que lhe seja dado abre-se nas Ferramentas NZB.

## Novas versões

Uma vez por dia, ao iniciar o programa, o ngPost Deluxe pergunta ao GitHub se existe uma versão mais recente (o GitHub só vê o seu endereço IP). Se existir, aparece um botão **Version X available** na parte de baixo da barra da esquerda: clique para abrir a página da versão. Nada é descarregado nem instalado sozinho, e as versões candidatas nunca são anunciadas.

Para desativar, desmarque **Procurar uma nova versão ao iniciar o programa** em **Definições**, categoria **Geral**, cartão **Interface**. A versão de linha de comandos e a imagem Docker nunca fazem esta verificação.

## Mudar de computador ou partilhar uma configuração

Em **Definições**, categoria **Histórico e fila**, cartão **Exportar e importar as definições**, **Exportar as definições...** escreve um ficheiro de texto com as definições do programa, os perfis, os newsgroups favoritos, as notificações escolhidas e, se quiser, os servidores. **Importar as definições...** lê esse ficheiro noutro computador e mostra o que contém antes de alterar o que quer que seja.

O ficheiro nunca tem uma palavra-passe, um token, o endereço de uma notificação, a palavra-passe fixa dos arquivos nem uma pasta do computador. Os servidores importados ficam desligados até escrever a palavra-passe em **Servidores**. Os servidores que já tem não são tocados, e um perfil com o mesmo nome mantém-se, a menos que peça para o substituir. A configuração anterior é guardada junto da nova (`.before-import`) e o ngPost reinicia para usar as novas definições.

Na linha de comandos: `--export_settings ficheiro` e `--import_settings ficheiro` (depois o programa sai).

Seguinte: [Servidores e ligações](02-servers.md).
