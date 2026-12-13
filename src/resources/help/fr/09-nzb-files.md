# Fichiers NZB

Un fichier NZB liste les articles d'un envoi. Toute personne qui l'a peut télécharger l'envoi depuis Usenet.

## Où il est enregistré

Le dossier se définit dans **Paramètres**, catégorie **Fichiers NZB**. Le fichier prend le nom de l'envoi (le premier fichier ou dossier).

## L'utiliser

- Partagez-le avec le mot de passe de l'archive, si vous en avez défini un.
- Un programme de téléchargement (un lecteur de news) l'ouvre et télécharge les fichiers.
- Avec l'obfuscation, le NZB est le **seul** moyen de retrouver votre envoi : gardez-en une copie.

## Après l'envoi

Dans **Paramètres**, catégorie **Fichiers NZB**, carte **Après l'envoi**, le NZB peut aussi aller à d'autres destinations, une fois le post **complet** (après sa vérification, si elle est activée). Le fichier NZB reste toujours dans le dossier des fichiers NZB.

- **Le copier dans le dossier** : par exemple le dossier surveillé de SABnzbd ou NZBGet.
- **L'envoyer à l'adresse** : HTTP ou HTTPS (le fichier est envoyé dans un formulaire, champ `file`) ou FTP (il est mis dans le dossier de l'adresse).
- **L'envoyer à** : un programme de téléchargement de la page **Serveurs** (SABnzbd ou NZBGet), avec sa **Catégorie** (vide : celle du programme).

Le NZB d'un post avec des Articles manquants n'est **pas** envoyé : il l'est une fois qu'ils sont repostés. Un envoi qui échoue est retenté après 30 secondes, 2 minutes et 10 minutes, puis vous recevez une notification (*le post a des erreurs*). En ligne de commande, les mêmes réglages s'appliquent et le programme attend les envois avant de quitter (`--nzb_upload_url` et `--nzb_post_cmd` suivent la même règle).

## Vérifier un NZB

En ligne de commande, `--check` vérifie que les articles d'un NZB sont toujours disponibles sur le serveur.

Dans l'**Historique**, clic droit sur un post puis **Vérifier à nouveau** : la même vérification, avec les serveurs cochés **utiliser pour vérifier** (ou les serveurs activés) ; le résultat va dans la colonne **Vérifié**. Avec plusieurs posts sélectionnés (Maj ou Ctrl), clic droit sur l'un d'eux : **Vérifier à nouveau** les vérifie l'un après l'autre, avec une seule fenêtre (*Envoi 3 sur 20*, avec **Stop**) et un seul récapitulatif à la fin ; le résultat de chaque post va dans sa colonne **Vérifié**. Il n'y a pas d'attente avant d'interroger le serveur : laissez les nouveaux posts se propager sur les serveurs avant de commencer.

Dans la page **Historique**, le bouton **Vérifier un NZB...** (ou un fichier NZB déposé sur la page) ouvre une fenêtre qui vérifie n'importe quel NZB, le vôtre ou non : combien d'articles sont encore là, fichier par fichier. **Vérification rapide** n'interroge que 200 articles répartis sur le post : beaucoup plus rapide, le pourcentage est alors une estimation.

## Historique

La page **Historique** liste vos téléversements passés (date, nom, taille, vitesse, archive, mot de passe, groupes). Vous pouvez désactiver l'historique dans les Paramètres. Le mot de passe est enregistré en clair. **Afficher les mots de passe** les affiche dans la colonne **Mot de passe** ; un post sans mot de passe y affiche *-*. Double-cliquez sur un mot de passe pour le copier. Pour les posts faits sans archive avant la 1.7.3 (leur ligne n'a pas de mot de passe), le mot de passe est lu dans le NZB du post, si le fichier est encore là.

La vue **Statistiques** de cette page (la bascule à côté de **Liste**) transforme l'historique en totaux et graphiques : voir [Statistiques](09b-statistics.md).

La colonne **NZB envoyé** montre ce qui s'est passé après l'envoi : *OK* (chaque destination a reçu le NZB), *failed* (un envoi a échoué même après le dernier essai), *not sent* (le post n'était pas complet) ou *-* (rien à envoyer, ou un post plus ancien). Clic droit sur un post et choisissez **Renvoyer le NZB** pour envoyer le fichier de cette ligne aux destinations choisies dans les Paramètres (non disponible si le fichier n'existe plus ou si aucune destination n'est choisie).

La colonne **Vérifié** montre le résultat de la [vérification](07-failed-articles.md) de chaque post : OK, le nombre d'articles manquants, ou non vérifié (*-* pour un post qui n'a pas été vérifié). Clic droit sur un post pour d'autres actions : copier le mot de passe, le nom ou le nom de l'archive, ouvrir le dossier du NZB, **Reposter** (ses fichiers vont dans Quick Post, prêts à être postés), **Réécrire le fichier NFO** (à côté du NZB, avec le style choisi maintenant) et **Vérifier à nouveau**. Les posts faits avant la version 1.6 ne gardent pas leurs fichiers : Reposter et Réécrire le fichier NFO ne sont pas disponibles pour eux.

### Envois déjà dans l'historique

Avant qu'un envoi ne démarre, ngPost cherche dans l'historique un envoi réussi ayant le même nom de NZB et la même taille totale de fichiers. Dans **Post Rapide**, une fenêtre demande s'il faut le reposter (**Poster quand même** ou **Annuler**). Dans **Post Auto** et en ligne de commande, l'envoi est ignoré et une ligne du journal l'indique. Pour le poster malgré tout, utilisez l'option `--allow_repost` ou désactivez l'avertissement dans **Paramètres**, catégorie **Historique et file d'attente** (carte Historique des téléversements). La vérification demande que l'historique soit activé, et elle ne regarde que le nom et la taille : un dossier renommé n'est pas reconnu.

## Disponibilité des anciens posts

Dans **Paramètres**, catégorie **Historique et file d'attente**, carte **Disponibilité des anciens posts**, activez **Vérifier de temps en temps que les anciens posts sont toujours sur les serveurs**. Une fois par heure, quand rien n'est posté, ngPost revérifie jusqu'à 10 posts de l'Historique non vérifiés depuis 7 jours (modifiable), avec un échantillon de 200 articles chacun (0 : tous), avec les serveurs cochés **utiliser pour vérifier** (sinon les serveurs activés). Le résultat va dans les colonnes **Vérifié** et **Dernière vérification** de l'Historique. Un post qui commence à disparaître, ou perd d'autres articles, est écrit dans le journal et notifié si les notifications d'erreurs sont actives. La vérification s'arrête dès qu'un post commence. **Vérifier maintenant** vérifie tout de suite tous les posts de l'Historique.

Cela fonctionne quand la fenêtre est ouverte, ou avec des dossiers surveillés (Docker). En ligne de commande, `--check_old` vérifie une fois les posts dus et quitte (pour une tâche planifiée).

## Fichier NFO

Un NFO est un petit fichier texte qui décrit l'envoi : son nom, la date, les fichiers avec leur taille, la façon dont il a été préparé (archive et par2) et un texte de votre choix. Activez-le dans la carte **Fichier NFO** de Post Rapide ou de Post Auto (c'est la même carte : les réglages sont partagés).

- **Écrire un fichier NFO à côté du nzb** : `nom.nfo` est enregistré dans le même dossier que `nom.nzb`.
- **Poster aussi le fichier NFO avec les fichiers** : il est téléversé avec l'envoi et apparaît dans le NZB.
- **Inclure les informations médias (MediaInfo)** : activé par défaut. Pour les fichiers vidéo et audio, le NFO liste la durée, la vidéo (format, taille, fréquence d'images, HDR), les pistes audio (langue, format, canaux, débit) et les sous-titres. Au plus 20 fichiers sont décrits (les autres sont comptés) et la lecture s'arrête après 20 secondes. Il utilise le programme gratuit MediaInfo : il est fourni avec l'installateur Windows et l'image Docker ; sous Linux et macOS, installez le paquet `mediainfo`, ou choisissez le programme dans les Paramètres. Sans MediaInfo, le NFO n'a simplement pas de section médias.
- **Écrire le mot de passe de l'archive** : désactivé par défaut. Dans un NFO posté, le mot de passe peut être lu par toute personne qui télécharge l'envoi.
- **Style** (bouton **Aperçu...**) : l'aspect du fichier. **Scene** (par défaut) a une grande bannière et des sections décorées, **Clean** est simple et moderne, **Box** met tout dans un cadre, **Elegant** est centré, **Retro** utilise des barres ombrées et **Classic** est le format simple des versions précédentes. L'aperçu montre un post d'exemple et suit vos choix. Si les symboles s'affichent mal dans le programme qui ouvre le NFO, cochez **Seulement des caractères ASCII**. En ligne de commande : `--nfo_style nom` et `--nfo_ascii`. **Afficher la bannière avec le nom du programme** et **Afficher le nom du programme** désactivent, séparément, le grand titre en haut et le nom du programme (la ligne à la fin et la ligne *Posted with*). Les deux sont activées par défaut ; avec les deux désactivées, le NFO ne mentionne pas le programme. En ligne de commande : `--no_nfo_banner` et `--no_nfo_credit`.
- **Texte ajouté à la fin** : notes, liens, tout ce que vous voulez dire. Le même texte est utilisé pour tous les envois.

Quand les noms des fichiers sont masqués (obfuscation des articles ou des noms de fichiers), le NFO posté ne liste aucun nom de fichier ni information média, et le fichier lui-même reçoit un nom aléatoire. En ligne de commande, utilisez `--gen_nfo`, `--nfo_in_post`, `--nfo_password` et `--nfo_text file.txt`, ainsi que `--no_nfo_media` et `--mediainfo_path chemin`.

## Fichier de contrôle SFV

Un fichier SFV est une petite liste avec le CRC32 de chaque fichier du post. Celui qui télécharge le post peut l'utiliser, avec un programme comme QuickSFV, cksfv ou la vérification de son téléchargeur, pour voir si chaque fichier est exactement celui qui a été posté. Il sert seulement à vérifier : pour réparer, il faut les fichiers par2.

Activez-le dans **Paramètres > Fichiers NZB** : **Ajouter au post un fichier de contrôle SFV** (désactivé par défaut).

- Le fichier porte le nom du post (`nom.sfv`). Il liste les fichiers postés (les archives si vous compressez), mais pas les fichiers par2 ni le NFO.
- Il est posté avec les fichiers, donc il apparaît dans le NZB, et une copie est enregistrée à côté du NZB.
- Quand les noms des fichiers sont masqués (obfuscation), il n'est **pas** posté, car il les montrerait : seule la copie à côté du NZB est écrite, avec les vrais noms.
- Les CRC32 sont calculés avant l'envoi, une fois les archives et les fichiers par2 créés. Cela relit les fichiers une fois de plus : pour un très gros post, l'envoi démarre après une courte attente (la fenêtre reste utilisable et **Stop** fonctionne).

En ligne de commande, utilisez `--gen_sfv`.
