# Pesquisa

A página **Pesquisa** encontra publicações que outras pessoas fizeram na Usenet e prepara o respetivo ficheiro NZB. O ngPost apenas pesquisa e prepara o NZB: **não descarrega**. A transferência é feita pelo seu programa de transferências (SABnzbd ou NZBGet).

## O que é preciso

- Uma conta num **indexador** com a **API Newznab** (o padrão que o Sonarr, o Radarr e o SABnzbd também usam). O endereço e a sua **chave API** estão no seu perfil do indexador.
- Para enviar os ficheiros NZB: SABnzbd ou NZBGet, neste computador, num NAS ou num servidor.

Ambos se configuram na página **Servidores**: o cartão **Indexadores (página Pesquisa)** e o cartão **Programas de transferência (página Pesquisa)**. Escreva o endereço (e a chave API, ou o nome de utilizador e a palavra-passe) e prima **Testar ligação**. Se um endereço começar por `http://` e não estiver na sua rede local, a chave ou a palavra-passe viaja em claro: use `https://` se puder.

Enquanto não houver um indexador, a página Pesquisa mostra um botão **Adicionar um indexador**.

## Pesquisar

1. Escreva uma parte do nome, ou escolha apenas uma **Categoria**.
2. Escolha **Todos os indexadores** ou um só e prima **Pesquisar**. Com vários indexadores os resultados são juntos e a mesma publicação aparece uma só vez.
3. A tabela ordena-se por qualquer coluna. **Mais resultados** pede os seguintes.

O número de pedidos que restam para hoje (na última pesquisa) é mostrado quando o indexador o indica: as contas gratuitas têm poucos.

### Filtros

O botão **Filtros** contém o tamanho (**Tamanho desde**, até), a **Idade até** em dias, o **Newsgroup** e o número de **Ficheiros, no mínimo**. São enviados com a pesquisa seguinte (um indexador que os conhece devolve menos resultados) e ocultam logo os resultados que não correspondem. Uma publicação não é ocultada por uma informação que o seu indexador não dá. **Limpar os filtros** retira-os.

## Depois de encontrar uma publicação

Selecione uma ou várias publicações e depois:

- **Enviar para SABnzbd / NZBGet**: o ngPost envia ele próprio o ficheiro NZB, por isso a chave API do indexador fica no ngPost. O programa de transferências descarrega as publicações.
- **Ver conteúdo**: guarda o ficheiro NZB e abre-o na página [Ferramentas NZB](09c-nzb-tools.md), para ver ficheiros, tamanhos e palavra-passe antes de descarregar.
- **Guardar o NZB**: os ficheiros são guardados na pasta indicada (**Alterar...** para escolher outra). Com **Abrir depois de guardar** abrem-se com o programa do seu computador para ficheiros `.nzb`.
- **Verificar disponibilidade...**: antes de descarregar, perguntam-se aos seus servidores (página Servidores) se os Articles ainda lá estão. O indexador conta isto como uma transferência.

## Pesquisas guardadas

**Guardar esta pesquisa** mantém o texto, o indexador, a categoria e os filtros. Uma pesquisa guardada é verificada de novo de poucas em poucas horas **enquanto o programa estiver aberto** (de 6 em 6 horas por defeito, de 1 a 24: **Verificar as pesquisas guardadas a cada**). Cada verificação custa **um pedido em cada indexador**. Quando aparecem publicações novas recebe um aviso e um número junto a Pesquisa na barra da esquerda; as novas aparecem a negrito («Novo desde a última vez»). Nada é descarregado nem enviado sozinho: isso é trabalho do Sonarr e do Radarr.

Abra, **Verificar agora**, mude o nome ou remova uma pesquisa guardada a partir da lista **Pesquisas guardadas**.

## Histórico das pesquisas

As últimas 50 pesquisas são sugeridas enquanto escreve. Nas **Definições** pode desativá-lo e esvaziar a lista. Ficam guardadas num ficheiro à parte (`ngPost_search_history.json`) que nunca é exportado com as definições.

Veja também [Ficheiros NZB](09-nzb-files.md) e [Ferramentas NZB](09c-nzb-tools.md).
