# Nouveautés

Une courte liste de ce qui a changé dans chaque version. Toute l'histoire est dans le changelog, sur la page du projet.

## Version 1.7

- **Accueil** : la page sur laquelle le programme s'ouvre. Les chiffres du jour, le graphique de la vitesse totale, les avis (par exemple des Articles manquants, avec les boutons pour vérifier à nouveau ou reposter), les envois en cours et les derniers envois. Au premier démarrage, elle montre trois étapes pour se préparer. Voir [Premiers pas](01-first-steps.md).
- **Recherche rapide (Ctrl+K)** : une seule zone pour aller à une page, un envoi, l'Historique ou une action.
- **Recherche** : trouvez des envois sur Usenet avec vos indexeurs, envoyez leur NZB à SABnzbd ou NZBGet, ou enregistrez-le. Vous pouvez enregistrer une recherche et être prévenu quand de nouveaux envois apparaissent. Voir [Recherche](08b-search.md).
- **Outils NZB** : voyez ce qu'il y a dans un NZB, changez son titre ou son mot de passe, fusionnez, divisez et retirez les fichiers en double. Voir [Outils NZB](09c-nzb-tools.md).
- **Fichier de contrôle SFV** : la nouvelle option **Ajouter au post un fichier de contrôle SFV** (Paramètres > Fichiers NZB) ajoute au post le CRC32 de chaque fichier, et l'onglet **Vérifier** des Outils NZB contrôle ce que vous avez téléchargé. Voir [Fichiers NZB](09-nzb-files.md) et [Outils NZB](09c-nzb-tools.md).
- **Aperçu et avertissement d'espace** : le lien **Aperçu** de Quick Post montre ce que sera le post (archives, par2, Articles, espace temporaire, durée d'envoi) avant de poster ; `--dry_run` fait la même chose en ligne de commande. Si le dossier temporaire risque d'être trop petit, un avertissement est écrit dans le journal du post, aussi pour Guided Post, Auto Posting et la ligne de commande. Voir [Quick Post](04-quick-post.md).
- **Copier le NZB** dans la page Posts : copie le fichier NZB d'un post pour le coller dans un dossier, un e-mail ou un chat ; **Ouvrir le dossier NZB** sélectionne maintenant le fichier sous Windows. Voir [File d'attente](05-queue.md).
- **Les fichiers NZB s'ouvrent dans les Outils NZB** : **Voir le contenu** dans la page Recherche, un NZB déposé sur une page ou un NZB ouvert avec ngPost. Voir [Recherche](08b-search.md).
- **Petites corrections** : la molette de la souris sur un champ numérique ou une liste non sélectionnée fait maintenant défiler la page au lieu de changer la valeur ; le filtre choisi dans la page Posts est conservé au redémarrage ; dans Auto Posting, la liste vide des fichiers et les nombres de la carte Archive ne sont plus coupés dans les petites fenêtres.
- **Plus de profils prêts à l'emploi** : en plus de Recommandé, quatre nouveaux dans le menu Profil : Rapide, Protection maximale, Nom masqué sans mot de passe et Garder les archives. Voir [Quick Post](04-quick-post.md).
- **Après l'envoi** : quand un envoi est complet, son NZB peut être copié dans un dossier, envoyé à une adresse ou envoyé à SABnzbd ou NZBGet. Dans l'Historique, la colonne **NZB envoyé** montre comment cela s'est passé. Voir [Fichiers NZB](09-nzb-files.md).
- **Recherche de newsgroups sur le serveur** : pendant que vous tapez dans une zone de newsgroups, le premier serveur actif suggère les groupes qui correspondent.
- **Zone de notification** : une icône avec la vitesse et un menu, et les envois peuvent continuer quand la fenêtre est fermée. Un clic sur une notification ouvre cet envoi.
- **Page Envois et journal** : des filtres par état, les serveurs de chaque envoi, et un journal avec des filtres et un bouton pour le copier dans un signalement.
- **Animations légères** (vous pouvez les réduire dans les Paramètres), un thème clair pour les nouveaux utilisateurs, et l'interface et l'Aide en 8 langues.

## Versions précédentes

- **1.6** : vérification des envois, un envoi qui reprend là où il s'était arrêté, Vérifier un NZB, disponibilité des anciens envois, serveurs de secours, test de vitesse d'un serveur, encodage beaucoup plus rapide.
- **1.5** : une liste unique de tous les envois avec un journal pour chacun, priorité et pause, profils complets, newsgroups favoris, fichier NFO en six styles, plus de notifications, export et import des paramètres.
- **1.4** : Post guidé, Statistiques, limite de bande passante.
- **1.3** : Auto Posting redessiné, profils, vérifications avant l'envoi, fichier NFO avec MediaInfo, notifications, Aide en 8 langues.
- **1.2 et avant** : Articles en échec récupérés avec Reposter les manquants, une file d'attente qui survit à un redémarrage, page Historique, page Serveurs avec Tester la connexion, la nouvelle interface avec thèmes clair et sombre.
