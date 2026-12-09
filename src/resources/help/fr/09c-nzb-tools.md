# Outils NZB

La page **Outils NZB** travaille sur les fichiers NZB : voir ce qu'ils contiennent, changer le titre et le mot de passe, les fusionner, les diviser et retirer les fichiers en double.

Choisissez les fichiers NZB avec **Ajouter des fichiers NZB...** ou déposez-les sur la page. Le NZB que vous ouvrez n'est **jamais modifié** : chaque résultat est un **nouveau fichier à côté de l'original**, et un fichier existant n'est jamais écrasé (un numéro est ajouté au nom). Un fichier NZB déposé sur une autre page du programme (pas sur Quick Post, Guided Post et l'Historique, qui l'utilisent eux-mêmes), ou ouvert avec ngPost (double clic, **Ouvrir avec**), s'ouvre aussi ici.

## Contenu

Les fichiers du NZB avec leur taille et le nombre d'Articles ; au-dessus du tableau, le titre, le mot de passe et les newsgroups.

## Titre et mot de passe

Le titre et le mot de passe sont écrits dans l'en-tête du NZB. Changez-les, ou laissez un champ vide pour le retirer, puis appuyez sur **Enregistrer comme nouveau NZB** : le fichier est `nom_edited.nzb`.

## Fusionner

**Fusionner les fichiers NZB de la liste** met tous les fichiers NZB de la liste en un seul : `nom_merged.nzb`. Le titre et le mot de passe sont ceux du premier. **Retirer les fichiers en double** (activé par défaut) ne garde qu'un seul des fichiers identiques.

## Diviser

**Diviser le NZB sélectionné** le coupe en plusieurs fichiers NZB : `nom_part1.nzb`, `nom_part2.nzb`... Choisissez un nombre maximal de fichiers par partie, une taille maximale, ou les deux : une partie est fermée dès qu'une limite est atteinte. Un fichier n'est jamais coupé. La fenêtre indique combien de fichiers NZB vous obtiendrez, et le titre de chaque partie reçoit *(part 1/3)*.

## Fichiers en double

**Rechercher** cherche dans le NZB sélectionné les fichiers qui sont en double : même nom et mêmes Articles. Avec **Aussi les fichiers de même nom et de même taille mais d'autres Articles**, il trouve aussi un fichier qui a été posté de nouveau. Le premier fichier de chaque groupe est gardé ; cochez ceux que vous voulez retirer et appuyez sur **Enregistrer sans les fichiers cochés** : `nom_nodup.nzb`.

## Vérifier

**Vérifier** contrôle les fichiers que vous avez téléchargés avec le fichier SFV du post (voir [Fichiers NZB](09-nzb-files.md)). Choisissez le fichier SFV avec **Choisir le SFV...** ou déposez-le sur la page, vérifiez le dossier des fichiers téléchargés (par défaut, c'est le dossier du fichier SFV ; changez-le avec **Choisir le dossier...**) et appuyez sur **Vérifier les fichiers**.

Le CRC32 de chaque fichier est calculé et comparé à celui du fichier SFV. Le tableau montre pour chaque fichier **OK**, **Différent** (le fichier est endommagé ou incomplet : placez la souris dessus pour voir le CRC32 attendu et celui trouvé) ou **Manquant**. À la fin, une ligne indique combien de fichiers sont corrects. **Arrêter** interrompt le contrôle. Rien n'est modifié ; pour réparer un fichier différent, il faut les fichiers par2. Un nom de fichier du fichier SFV qui tente de sortir du dossier n'est jamais lu.

## Bon à savoir

- Après chaque changement, les numéros dans les sujets (`[1/10]`, `[2/10]`...) sont réécrits, donc SABnzbd et NZBGet affichent le bon compte.
- Pour vérifier que les Articles d'un NZB sont toujours sur le serveur, voir [Fichiers NZB](09-nzb-files.md).
