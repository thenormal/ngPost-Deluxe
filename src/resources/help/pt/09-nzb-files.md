# Ficheiros NZB

Um ficheiro NZB lista os artigos de uma publicação. Qualquer pessoa que o tenha pode descarregar a publicação da Usenet.

## Onde é guardado

A pasta define-se em **Definições**, categoria **Ficheiros NZB**. O ficheiro toma o nome da publicação (o primeiro ficheiro ou pasta).

## Como usá-lo

- Partilhe-o juntamente com a palavra-passe do arquivo, se definiu uma.
- Um programa de descarga (um leitor de notícias) abre-o e descarrega os ficheiros.
- Com a ofuscação, o NZB é a **única** forma de encontrar a sua publicação: guarde uma cópia.

## Depois da publicação

Nas **Definições**, categoria **Ficheiros NZB**, cartão **Depois da publicação**, o NZB pode ir também para outros destinos, assim que a publicação está **completa** (depois da sua verificação, se estiver ativa). O ficheiro NZB fica sempre na pasta dos ficheiros NZB.

- **Copiá-lo para a pasta**: por exemplo a pasta vigiada do SABnzbd ou do NZBGet.
- **Enviá-lo para o endereço**: HTTP ou HTTPS (o ficheiro é enviado num formulário, campo `file`) ou FTP (é posto na pasta do endereço).
- **Enviá-lo para**: um programa de transferência da página **Servidores** (SABnzbd ou NZBGet), com a sua **Categoria** (vazia: a do programa).

O NZB de uma publicação com Articles em falta **não** é enviado: é enviado quando forem publicados de novo. Um envio que falha é repetido ao fim de 30 segundos, 2 minutos e 10 minutos, e depois recebe uma notificação (*a publicação tem erros*). Na linha de comandos valem as mesmas definições e o programa espera pelos envios antes de sair (`--nzb_upload_url` e `--nzb_post_cmd` seguem a mesma regra).

## Verificar um NZB

Na linha de comandos, `--check` verifica se os artigos de um NZB ainda estão disponíveis no servidor.

No **Histórico**, clique com o botão direito numa publicação e escolha **Verificar de novo**: a mesma verificação, com os servidores marcados **usar para verificar** (ou os servidores ativos); o resultado vai para a coluna **Verificado**. Com várias publicações selecionadas (Shift ou Ctrl), clique com o botão direito numa delas: **Verificar de novo** verifica-as uma a seguir à outra, com uma só janela (*Publicação 3 de 20*, com **Parar**) e um só resumo no fim; o resultado de cada publicação vai para a sua coluna **Verificado**. Não há espera antes de perguntar ao servidor: deixe as publicações novas propagarem-se pelos servidores antes de começar.

Na página **Histórico**, o botão **Verificar um NZB...** (ou um ficheiro NZB largado na página) abre uma janela que verifica qualquer NZB, seu ou não: quantos artigos ainda lá estão, ficheiro a ficheiro. **Verificação rápida** só pergunta por 200 artigos distribuídos pela publicação: muito mais rápido, a percentagem é então uma estimativa.

## Histórico

A página **Histórico** lista os seus envios passados (data, nome, tamanho, velocidade, arquivo, palavra-passe, grupos). Pode desativar o histórico nas Definições. A palavra-passe é guardada em texto simples. **Mostrar palavras-passe** mostra-as na coluna **Palavra-passe**; uma publicação sem palavra-passe mostra *-* aí. Faça duplo clique numa palavra-passe para a copiar. Nas publicações feitas sem arquivo antes da 1.7.3 (a sua linha não tem palavra-passe), a palavra-passe é lida do NZB da publicação, se o ficheiro ainda lá estiver.

A vista **Estatísticas** desta página (o seletor ao lado de **Lista**) transforma o histórico em totais e gráficos: veja [Estatísticas](09b-statistics.md).

A coluna **NZB enviado** mostra o que aconteceu depois da publicação: *OK* (cada destino recebeu o NZB), *failed* (um envio falhou mesmo depois da última tentativa), *not sent* (a publicação não estava completa) ou *-* (nada para enviar, ou uma publicação mais antiga). Clique com o botão direito numa publicação e escolha **Enviar o NZB de novo** para enviar o ficheiro dessa linha para os destinos escolhidos nas Definições (não está disponível se o ficheiro já não existir ou se não houver destino escolhido).

A coluna **Verificado** mostra o resultado da [verificação](07-failed-articles.md) de cada publicação: OK, o número de artigos em falta, ou não verificado (*-* para uma publicação que não foi verificada). Clique com o botão direito numa publicação para mais ações: copiar a palavra-passe, o nome ou o nome do arquivo, abrir a pasta do NZB, **Publicar de novo** (os seus ficheiros vão para o Quick Post, prontos a publicar), **Escrever o arquivo NFO novamente** (ao lado do NZB, com o estilo escolhido agora) e **Verificar de novo**. As publicações feitas antes da versão 1.6 não guardam os seus ficheiros: Publicar de novo e Escrever o arquivo NFO novamente não estão disponíveis para elas.

### Publicações já presentes no histórico

Antes de uma publicação começar, o ngPost procura no histórico uma publicação bem-sucedida com o mesmo nome de NZB e o mesmo tamanho total dos ficheiros. Na **Postagem Rápida** uma janela pergunta se a quer publicar de novo (**Postar mesmo assim** ou **Cancelar**). Na **Postagem Automática** e na linha de comandos a publicação é ignorada e uma linha no registo di-lo. Para a publicar mesmo assim, use a opção `--allow_repost` ou desative o aviso em **Definições**, categoria **Histórico e fila** (cartão Histórico dos envios). A verificação precisa de o histórico estar ativado e só olha para o nome e o tamanho: uma pasta renomeada não é reconhecida.

## Disponibilidade das publicações antigas

Em **Definições**, categoria **Histórico e fila**, cartão **Disponibilidade das publicações antigas**, ative **Verificar de vez em quando se as publicações antigas ainda estão nos servidores**. Uma vez por hora, quando nada está a ser publicado, o ngPost verifica de novo até 10 publicações do Histórico não verificadas há 7 dias (pode ser alterado), com uma amostra de 200 artigos cada (0: todos), com os servidores marcados **usar para verificar** (senão os servidores ativos). O resultado vai para as colunas **Verificado** e **Última verificação** do Histórico. Uma publicação que começa a desaparecer, ou perde mais artigos, é escrita no registo e notificada se as notificações de erros estiverem ativas. A verificação para assim que começa uma publicação. **Verificar agora** verifica logo todas as publicações do Histórico.

Funciona enquanto a janela está aberta, ou com pastas vigiadas (Docker). Na linha de comandos, `--check_old` verifica uma vez as publicações pendentes e sai (para uma tarefa agendada).

## Ficheiro NFO

Um NFO é um pequeno ficheiro de texto que descreve a publicação: o seu nome, a data, os ficheiros com os respetivos tamanhos, como foi preparada (arquivo e par2) e um texto seu. Ative-o no cartão **Arquivo NFO** da Postagem Rápida ou da Postagem Automática (é o mesmo cartão: as definições são partilhadas).

- **Escrever um ficheiro NFO junto ao nzb**: `nome.nfo` é guardado na mesma pasta que `nome.nzb`.
- **Publicar também o ficheiro NFO com os ficheiros**: é enviado com a publicação e aparece no NZB.
- **Incluir informação multimédia (MediaInfo)**: ativado por predefinição. Para os ficheiros de vídeo e áudio, o NFO lista a duração, o vídeo (formato, tamanho, taxa de fotogramas, HDR), as faixas de áudio (idioma, formato, canais, taxa de bits) e as legendas. No máximo são descritos 20 ficheiros (os outros são contados) e a leitura pára ao fim de 20 segundos. Usa o programa gratuito MediaInfo: vem com o instalador do Windows e a imagem Docker; em Linux e macOS instale o pacote `mediainfo`, ou escolha o programa nas Definições. Sem o MediaInfo, o NFO simplesmente não tem secção multimédia.
- **Escrever a palavra-passe do arquivo**: desativado por predefinição. Num NFO publicado, a palavra-passe pode ser lida por quem descarregar a publicação.
- **Estilo** (botão **Pré-visualização...**): o aspeto do ficheiro. **Scene** (predefinição) tem um grande banner e secções decoradas, **Clean** é simples e moderno, **Box** põe tudo numa moldura, **Elegant** é centrado, **Retro** usa barras sombreadas e **Classic** é o formato simples das versões anteriores. A pré-visualização mostra uma publicação de exemplo e segue as suas escolhas. Se os símbolos aparecerem mal no programa com que abre o NFO, marque **Só caracteres ASCII**. Na linha de comandos: `--nfo_style nome` e `--nfo_ascii`. **Mostrar o banner com o nome do programa** e **Mostrar o nome do programa** desativam, em separado, o grande título no topo e o nome do programa (a linha no fim e a linha *Posted with*). Ambos estão ativados por predefinição; com os dois desativados, o NFO não menciona o programa. Na linha de comandos: `--no_nfo_banner` e `--no_nfo_credit`.
- **Texto acrescentado no fim**: notas, ligações, o que quiser dizer. O mesmo texto é usado em todas as publicações.

Quando os nomes dos ficheiros estão escondidos (ofuscação dos artigos ou dos nomes dos ficheiros), o NFO que é publicado não lista nenhum nome de ficheiro nem informação multimédia, e o próprio ficheiro recebe um nome aleatório. Na linha de comandos use `--gen_nfo`, `--nfo_in_post`, `--nfo_password` e `--nfo_text file.txt`, mais `--no_nfo_media` e `--mediainfo_path caminho`.

## Ficheiro de controlo SFV

Um ficheiro SFV é uma pequena lista com o CRC32 de cada ficheiro da publicação. Quem descarrega a publicação pode usá-lo, com um programa como o QuickSFV, o cksfv ou a verificação do seu descarregador, para ver se cada ficheiro é exatamente o que foi publicado. Serve apenas para verificar: para reparar são precisos os ficheiros par2.

Ative-o em **Definições > Ficheiros NZB**: **Adicionar à publicação um ficheiro de controlo SFV** (desativado por predefinição).

- O ficheiro tem o nome da publicação (`nome.sfv`). Lista os ficheiros publicados (os arquivos, se comprimir), mas não os ficheiros par2 nem o NFO.
- É publicado com os ficheiros, por isso aparece no NZB, e é guardada uma cópia junto ao NZB.
- Quando os nomes dos ficheiros estão ocultos (ofuscação), **não** é publicado, porque os mostraria: só é escrita a cópia junto ao NZB, com os nomes verdadeiros.
- Os CRC32 são calculados antes do envio, depois de criados os arquivos e os ficheiros par2. Isto lê os ficheiros mais uma vez, por isso, numa publicação muito grande, o envio começa após uma breve espera (a janela continua utilizável e **Parar** funciona).

Na linha de comandos use `--gen_sfv`.
