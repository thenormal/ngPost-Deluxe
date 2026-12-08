# Servidores e ligações

Um servidor é o seu fornecedor de Usenet. Pode introduzir vários: as publicações são enviadas para todos os servidores ativados.

## Campos

- **Host** e **Porta**: dados pelo seu fornecedor. As portas habituais são 563 (ou 443) com SSL e 119 sem.
- **SSL**: use-o sempre que o seu fornecedor o ofereça. Cifra a ligação.
- **Utilizador** e **Palavra-passe**: a sua conta.
- **Ligações**: quantas ligações são abertas em paralelo. Mais ligações podem ser mais rápidas, mas o seu fornecedor tem um limite (muitas vezes de 20 a 50). Passar o limite provoca erros.
- **usar para verificar**: o servidor é consultado para [verificar as publicações](07-failed-articles.md) e os ficheiros NZB. Escolha um servidor de outro fornecedor; desative-o se só deve verificar (assim não é usado para o upload).
- **reserva**: o servidor não é usado no início de uma publicação. Se as ligações aos outros servidores se perderem ou forem recusadas, a publicação continua nele automaticamente. Com vários servidores de reserva, são usados um após o outro, pela ordem da lista (a prioridade).

## Testar ligação

Carregue em **Testar ligação** antes de publicar. O teste liga-se e inicia sessão, e diz-lhe se o host, a porta, a definição SSL ou as credenciais estão errados.

## Teste de velocidade

**Teste de velocidade...** mede a velocidade de upload do servidor: são publicados artigos de dados aleatórios em `alt.binaries.test` (o grupo feito para testes) com 1, 2, 4, 8... ligações, até ao máximo que escolher, alguns segundos cada (no máximo 50 MB cada). Também mede o tempo de ligação e a ida e volta. Conta na sua quota se o seu plano tiver uma.

O conselho: o **número de ligações** é o menor que atinge 90 % da melhor velocidade (mais ligações não são mais rápidas e carregam o servidor), o **tamanho dos artigos** só passa de 700 KiB quando a ida e volta é longa (no máximo 900 KiB, abaixo do limite de 1 MB de alguns fornecedores). **Aplicar o conselho** altera o servidor e o tamanho dos artigos nas definições. Se o servidor recusar ligações, o teste para aí: é o limite do seu fornecedor.

## Indexadores e programas de transferência

A página Servidores tem mais dois cartões para a página [Pesquisa](08b-search.md): **Indexadores (página Pesquisa)**, com o endereço e a chave API dos seus indexadores Newznab, e **Programas de transferência (página Pesquisa)**, com SABnzbd ou NZBGet (endereço e chave API, ou nome de utilizador e palavra-passe). **Testar ligação** verifica-os. Os mesmos programas de transferência podem receber o NZB de cada publicação, veja **Depois da publicação** em [Ficheiros NZB](09-nzb-files.md).

## Erros comuns

- *Não é possível ligar*: host ou porta errados, sem internet, ou uma firewall ou uma VPN bloqueia a ligação.
- *Falha na autenticação*: nome de utilizador ou palavra-passe errados. Tente apenas algumas vezes: os fornecedores podem bloquear temporariamente uma conta depois de muitos inícios de sessão falhados.
- *Demasiadas ligações*: diminua o número de ligações.

Veja também [Problemas comuns](12-problems.md).
