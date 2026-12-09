# Linha de comandos

O programa também pode funcionar sem janela, para um servidor, um NAS ou um script. A versão de linha de comandos é o mesmo programa compilado sem a janela (ou a imagem Docker).

## Exemplos

Publicar dois elementos com compressão, nome e palavra-passe aleatórios, e par2:

    ngPost -i /tmp/file1 -i /tmp/folder1 -o /nzb/myPost.nzb --compress --gen_name --gen_pass --gen_par2

Publicar cada elemento de uma pasta, uma publicação cada um:

    ngPost --auto /data/folder1 --compress --gen_par2 --gen_name --gen_pass --rar_size 42

Vigiar uma pasta e mover os ficheiros para uma pasta «Posted» depois de publicados:

    ngPost --monitor /data/folder1 --compress --gen_par2 --gen_name --gen_pass --move_posted Posted

`--move_posted` aceita um nome como `Posted` (a pasta é criada junto a cada ficheiro ou pasta) ou um caminho completo. Use `--rm_posted` em vez disso para apagar os ficheiros depois de publicados. Ambos só se aplicam quando tudo foi publicado sem erros.

## Opções úteis

- `-c` ficheiro de configuração (caso contrário `$HOME/.ngPost`)
- `-g` newsgroups, separados por vírgulas
- `-o` ficheiro NZB de saída
- `-S` servidor numa só cadeia
- `--disp_progress` BAR ou FILES
- `--resume_queue` publicar de novo as publicações não terminadas
- `--allow_repost` publicar de novo os ficheiros que já estão no histórico (por predefinição são ignorados)
- `--verify` depois do upload, verificar se os artigos da publicação estão no servidor e publicar de novo o que falta; o mesmo que as chaves `verify_posts`, `verify_wait`, `verify_tries` e `verify_repost` do ficheiro de configuração
- `--check ficheiro.nzb` verificar se os artigos de um NZB estão no servidor (servidores com `nzbCheck = true`, senão os servidores ativos); o código de saída é o número de artigos em falta ou não verificados
- `--check_old` verificar de novo se as publicações antigas do histórico ainda estão nos servidores (as não verificadas há `check_old_days` dias, `check_old_sample` artigos cada), e sair; o código de saída é o número de publicações com artigos em falta. As chaves `check_old_posts`, `check_old_days` e `check_old_sample` do ficheiro de configuração definem a verificação periódica
- `--dry_run` mostra como seria o post dos ficheiros `-i` (arquivos, par2, Articles, tamanho a enviar, espaço temporário, tempo de envio) e sai, sem ligar aos servidores e sem publicar
- `--speed_test` teste de velocidade de cada servidor ativo (até às suas ligações), depois o conselho: número de ligações e tamanho dos artigos
- `--max_speed MB/s` limita a velocidade de envio, para todas as ligações em conjunto (0: sem limite); equivale às chaves `limit_speed` e `max_speed` do ficheiro de configuração
- `--gen_nfo` escrever um ficheiro NFO junto ao nzb; `--nfo_in_post` publicá-lo também; `--nfo_password` escrever nele a palavra-passe do arquivo; `--nfo_text file.txt` acrescentar um texto no fim; `--no_nfo_media` omitir a informação multimédia (MediaInfo); `--mediainfo_path caminho` escolher o programa MediaInfo; `--nfo_style nome` escolher o aspeto (classic, clean, box, scene, elegant, retro); `--nfo_ascii` só caracteres ASCII; `--no_nfo_banner` exclui o banner com o nome do programa; `--no_nfo_credit` exclui o nome do programa
- `--gen_sfv` adicionar à publicação um ficheiro de controlo SFV (o CRC32 de cada ficheiro) e escrever uma cópia junto ao nzb
- `--notify_discord URL`, `--notify_telegram_token T` com `--notify_telegram_chat ID`, `--notify_webhook URL` e `--notify_when each|all_done`: notificações no fim das publicações (veja [Progresso e registo](06-progress-and-log.md))
- `--notify_slack URL`, `--notify_ntfy URL`, `--notify_gotify_url URL` com `--notify_gotify_token T`, `--notify_pushover_token T` com `--notify_pushover_user K`, `--notify_email_host`, `--notify_email_port`, `--notify_email_security starttls|ssl|none`, `--notify_email_user`, `--notify_email_pass`, `--notify_email_from`, `--notify_email_to`: os outros canais
- `--export_settings ficheiro` escreve as definições, perfis, notificações e servidores (nunca as palavras-passe) num ficheiro; `--import_settings ficheiro` junta esse ficheiro à configuração (a anterior fica como `.before-import`); ambos saem sem publicar
- `--help` a lista completa

Veja [Postagem Automática](08-auto-posting.md).
