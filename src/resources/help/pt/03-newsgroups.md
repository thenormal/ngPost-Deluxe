# Newsgroups

Os newsgroups são os locais da Usenet onde os seus artigos são publicados. Definem-se em **Definições**, categoria **Publicações**, cartão **Newsgroups**.

## A caixa dos grupos

Cada newsgroup é uma pequena «etiqueta»:

- Escreva um nome e carregue em **Enter**, **Tab**, vírgula ou espaço para o adicionar.
- Enquanto escreve, é sugerida uma lista curta de grupos comuns.
- Clique no **×** de uma etiqueta, ou carregue em **Backspace** na caixa vazia, para a remover.
- Um nome que não é válido (por exemplo, sem um ponto) aparece a vermelho.

Um nome válido tem letras minúsculas, algarismos, `+`, `_` ou `-`, separados por pontos, por exemplo `alt.binaries.test`.

## Pesquisa no servidor

Enquanto escreve numa caixa de grupos, depois de pelo menos 3 letras e uma breve pausa, o ngPost pergunta ao seu **primeiro servidor ativo** (não a um de reserva) apenas pelos grupos que contêm o que escreveu (`LIST ACTIVE *texto*`). A lista completa do servidor nunca é descarregada. Os grupos encontrados (50 no máximo) juntam-se às sugestões, ao lado dos favoritos e dos grupos habituais. Ao servidor só vão as letras e os sinais de um nome de grupo.

Se o servidor não permitir o comando, uma mensagem di-lo uma vez e esse servidor não volta a ser consultado até o programa reiniciar. Depois de um erro de ligação ou de início de sessão não volta a ser consultado durante um minuto. As outras sugestões continuam a funcionar.

## Favoritos

Clique na estrela de um grupo para o tornar favorito (outro clique remove-o). Os favoritos aparecem primeiro nas sugestões, em todas as caixas de grupos. O botão da estrela à direita da caixa mostra-os: clique num para o adicionar à caixa ou o remover. São guardados no ficheiro de configuração (chave `favorite_groups`).

## Os grupos de uma só publicação

O Quick Post e a publicação automática têm a sua própria caixa **Newsgroups**. Vazia, mostra os grupos das Definições, que são os usados. Preencha-a para publicar noutros grupos sem mudar as Definições; um perfil pode guardar estes grupos. O menu "Para onde vão as publicações" das Definições também se aplica a eles.

## Verificações antes de publicar

O ngPost não inicia uma publicação se não houver nenhum newsgroup, ou se algum deles não for válido. A mensagem pede-lhe que os corrija nas Definições.

## Para onde vão as publicações

Quando tem vários grupos, o menu ao lado da caixa escolhe para onde vai cada artigo:

- **Todos os grupos em cada publicação** (predefinido): cada artigo é publicado em todos os grupos.
- **Um grupo aleatório para cada publicação**: cada publicação vai para um grupo da lista, escolhido ao acaso.
- **Um grupo aleatório para cada ficheiro**: cada ficheiro vai para um grupo escolhido ao acaso. Isto precisa da opção de **ofuscação dos artigos** (em Privacidade).

Use um grupo de teste como `alt.binaries.test` enquanto aprende. Nas publicações a sério, use os grupos que o seu fornecedor e a comunidade esperam.
