# Ferramentas NZB

A página **Ferramentas NZB** trabalha com ficheiros NZB: ver o que contêm, mudar o título e a palavra-passe, juntá-los, dividi-los e retirar os ficheiros duplicados.

Escolha os ficheiros NZB com **Adicionar ficheiros NZB...** ou arraste-os para a página. O NZB que abre **nunca é alterado**: cada resultado é um **ficheiro novo ao lado do original**, e um ficheiro existente nunca é substituído (é acrescentado um número ao nome). Um ficheiro NZB largado noutra página do programa (não no Quick Post, Guided Post e Histórico, que o usam eles próprios), ou aberto com o ngPost (duplo clique, **Abrir com**), também se abre aqui.

## Conteúdo

Os ficheiros do NZB com o seu tamanho e o número de Articles; por cima da tabela estão o título, a palavra-passe e os newsgroups.

## Título e palavra-passe

O título e a palavra-passe estão escritos no cabeçalho do NZB. Altere-os, ou deixe um campo vazio para o retirar, e prima **Guardar como NZB novo**: o ficheiro é `nome_edited.nzb`.

## Juntar

**Juntar os ficheiros NZB da lista** põe todos os ficheiros NZB da lista num só: `nome_merged.nzb`. O título e a palavra-passe são os do primeiro. **Retirar os ficheiros duplicados** (ativo por defeito) deixa um só ficheiro dos idênticos.

## Dividir

**Dividir o NZB selecionado** corta-o em vários ficheiros NZB: `nome_part1.nzb`, `nome_part2.nzb`... Escolha um número máximo de ficheiros por parte, um tamanho máximo, ou ambos: uma parte fecha-se logo que se atinge um limite. Um ficheiro nunca é cortado. A janela diz quantos ficheiros NZB vai obter, e o título de cada parte recebe *(part 1/3)*.

## Ficheiros duplicados

**Procurar** procura no NZB selecionado os ficheiros que estão duplicados: mesmo nome e mesmos Articles. Com **Também os ficheiros com o mesmo nome e tamanho mas outros Articles** encontra também um ficheiro que foi publicado de novo. O primeiro ficheiro de cada grupo é mantido; assinale os que quer retirar e prima **Guardar sem os ficheiros assinalados**: `nome_nodup.nzb`.

## Verificar

**Verificar** verifica os ficheiros que descarregou com o ficheiro SFV da publicação (ver [Ficheiros NZB](09-nzb-files.md)). Escolha o ficheiro SFV com **Escolher SFV...** ou largue-o na página, confirme a pasta com os ficheiros descarregados (por predefinição é a pasta do ficheiro SFV; mude-a com **Escolher pasta...**) e prima **Verificar os ficheiros**.

O CRC32 de cada ficheiro é calculado e comparado com o do ficheiro SFV. A tabela mostra, para cada ficheiro, **OK**, **Diferente** (o ficheiro está danificado ou incompleto: ponha o rato por cima para ver o CRC32 esperado e o encontrado) ou **Em falta**. No fim, uma linha diz quantos ficheiros estão corretos. **Parar** termina a verificação. Nada é alterado; para reparar um ficheiro diferente são precisos os ficheiros par2. Um nome de ficheiro do SFV que tente sair da pasta nunca é lido.

## Bom saber

- Depois de cada alteração os números nos assuntos (`[1/10]`, `[2/10]`...) são reescritos, para o SABnzbd e o NZBGet mostrarem a contagem certa.
- Para verificar se os Articles de um NZB ainda estão no servidor, veja [Ficheiros NZB](09-nzb-files.md).
