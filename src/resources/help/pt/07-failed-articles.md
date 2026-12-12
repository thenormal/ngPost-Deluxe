# Artigos falhados e repostagem

Durante um envio, alguns artigos podem falhar (uma ligação cai, o servidor recusa-os). O ngPost tenta cada artigo várias vezes. Se alguns continuarem a falhar, a publicação termina a laranja e o registo diz quantos artigos falharam.

## Repostar os artigos em falta

Quando alguns artigos falharam, selecione a publicação na página **Publicações**: o botão **Publicar de novo os artigos em falta** publica de novo **apenas esses artigos** e corrige o ficheiro NZB. Não é preciso enviar de novo toda a publicação.

A nova publicação aparece como uma linha nova na lista; se terminar sem erros, já não falta nada.

## Verificação das publicações

Em **Definições**, categoria **Publicações**, cartão **Verificação das publicações**, ative **Verificar cada publicação**. Terminado o upload, o ngPost pergunta ao servidor por cada artigo (é rápido: nada é transferido). A publicação mostra **A verificar** na página **Publicações** e o Histórico recebe o resultado na coluna **Verificado**. Enquanto decorre, a barra no fundo da janela e a linha da publicação contam os artigos verificados (por exemplo *A verificar 120/308*); durante a espera antes da verificação, a barra move-se sem percentagem.

- **Que servidor**: os servidores marcados **usar para verificar** em **Servidores**. Um servidor de outro fornecedor mostra que a publicação se propagou mesmo; pode estar desativado, para ser usado apenas para verificar. Se nenhum servidor estiver marcado, são consultados os servidores da publicação.
- **Espera e tentativas**: uma nova publicação pode demorar a chegar a outro servidor. O ngPost espera antes de verificar (30 segundos por predefinição) e procura de novo os artigos em falta (3 tentativas por predefinição) antes de os declarar em falta.
- **Publicar de novo o que falta**: ativo por predefinição. Os artigos em falta são publicados de novo automaticamente e o NZB é corrigido, como com o botão acima. O Histórico mostra então *OK (n publicados de novo)*.
- Os ficheiros originais só são apagados ou movidos (opção da Postagem Automática) depois da verificação, e só se nada faltar.
- Um artigo que não pôde ser verificado (servidor em baixo, sem resposta) aparece como **não verificado**, nunca como OK. **Parar** na página **Publicações** para a verificação: a publicação fica enviada.

## Dicas

- Se falharem muitos artigos, a causa costuma ser a ligação. Diminua o número de ligações, ou verifique os limites do fornecedor.
- Se os mesmos artigos falharem vezes sem conta, verifique a sua conta e os newsgroups.
- O número de tentativas pode ser definido com a opção `--retry` (5 por predefinição) ou no ficheiro de configuração.

Veja [Servidores e ligações](02-servers.md).
