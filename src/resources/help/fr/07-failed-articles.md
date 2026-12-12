# Articles échoués et reposter

Pendant un téléversement, certains articles peuvent échouer (une connexion tombe, le serveur les refuse). ngPost essaie chaque article plusieurs fois. Si certains échouent encore, l'envoi se termine en orange et le journal indique combien d'articles ont échoué.

## Reposter les articles manquants

Quand des articles ont échoué, sélectionnez le post dans la page **Posts** : le bouton **Reposter les articles manquants** reposte **seulement ces articles** et corrige le fichier NZB. Pas besoin de renvoyer tout le post.

Le repost apparaît comme une nouvelle ligne dans la liste ; s'il se termine sans erreur, plus rien ne manque.

## Vérification des posts

Dans **Paramètres**, catégorie **Envois**, carte **Vérification des posts**, activez **Vérifier chaque post**. Une fois l'envoi terminé, ngPost interroge le serveur pour chaque article (c'est rapide : rien n'est téléchargé). Le post affiche **Vérification** dans la page **Envois** et l'Historique reçoit le résultat dans la colonne **Vérifié**. Pendant ce temps, la barre en bas de la fenêtre et la ligne du post comptent les articles vérifiés (par exemple *Vérification 120/308*) ; pendant l'attente avant la vérification, la barre bouge sans pourcentage.

- **Quel serveur** : les serveurs cochés **utiliser pour vérifier** dans **Serveurs**. Un serveur d'un autre fournisseur montre que le post s'est vraiment propagé ; il peut être désactivé, pour servir seulement à vérifier. Si aucun serveur n'est coché, les serveurs du post sont interrogés.
- **Attente et essais** : un nouveau post peut mettre du temps à arriver sur un autre serveur. ngPost attend avant de vérifier (30 secondes par défaut) et cherche de nouveau les articles manquants (3 essais par défaut) avant de les déclarer manquants.
- **Reposter ce qui manque** : activé par défaut. Les articles manquants sont repostés automatiquement et le NZB est corrigé, comme avec le bouton ci-dessus. L'Historique affiche alors *OK (n repostés)*.
- Les fichiers originaux sont supprimés ou déplacés (option du Post Auto) seulement après la vérification, et seulement si rien ne manque.
- Un article qui n'a pas pu être vérifié (serveur arrêté, pas de réponse) est indiqué **non vérifié**, jamais OK. **Arrêter** dans la page **Envois** arrête la vérification : le post reste envoyé.

## Conseils

- Si beaucoup d'articles échouent, la cause est généralement la connexion. Diminuez le nombre de connexions, ou vérifiez les limites du fournisseur.
- Si les mêmes articles échouent encore et encore, vérifiez votre compte et les newsgroups.
- Le nombre de tentatives se règle avec l'option `--retry` (5 par défaut) ou dans le fichier de configuration.

Voir [Serveurs et connexions](02-servers.md).
