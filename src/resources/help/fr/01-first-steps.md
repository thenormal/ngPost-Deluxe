# Premiers pas

Cette page vous accompagne de l'installation jusqu'à votre premier envoi.

## Ce qu'il vous faut

- Un compte chez un **fournisseur Usenet** (nom d'hôte, port, nom d'utilisateur et mot de passe).
- Les fichiers ou dossiers que vous voulez poster.
- En option, les outils pour compresser (**7-Zip** ou **RAR**) et pour créer les fichiers par2 (**ParPar** ou **par2**). L'installateur Windows inclut déjà 7-Zip et ParPar.

## Votre premier envoi

Tant qu'un serveur et un newsgroup ne sont pas définis, une barre bleue en haut de Post Rapide et de Post Auto vous dit ce qui manque, avec un bouton qui ouvre la bonne page. Elle disparaît toute seule.

1. Ouvrez **Serveurs**, ajoutez votre fournisseur et cliquez sur **Tester la connexion**. Voir [Serveurs et connexions](02-servers.md).
2. Ouvrez **Paramètres**, catégorie **Envois**, carte **Newsgroups**, et ajoutez au moins un newsgroup. Voir [Newsgroups](03-newsgroups.md).
3. Ouvrez **Post Rapide**, cliquez sur **Choisir des fichiers** (ou glissez des fichiers et des dossiers dans la fenêtre).
4. Choisissez les options voulues (compression, par2, mot de passe) et cliquez sur **Poster Fichiers**.
5. Suivez la progression en bas de la fenêtre et dans le journal. À la fin, le **fichier NZB** est enregistré et indiqué dans le journal.

Le fichier NZB est la « carte » de votre envoi : sans lui, personne ne peut retrouver les articles, surtout si vous utilisez l'obfuscation. Gardez-le précieusement.

## Où se trouvent les choses

La barre de gauche a une icône pour chaque page (un nombre indique les posts en cours, ou les nouveaux posts des recherches enregistrées) :

- **Accueil** : la page sur laquelle le programme s'ouvre. Les chiffres du jour, le graphique de la vitesse totale, les avis (par exemple des Articles manquants, avec les boutons **Vérifier à nouveau** et **Reposter**), les posts en cours et les derniers posts. Tant qu'un serveur et un newsgroup ne sont pas réglés, elle affiche à la place trois étapes (ajouter le serveur, choisir un newsgroup, poster) et un bouton pour importer une configuration existante. Dans **Paramètres**, vous pouvez choisir d'ouvrir plutôt sur **Envois** (**Toujours démarrer sur l'accueil**).
- **Post guidé** : répondez à quelques questions et le post est préparé pour vous. Voir [Post guidé](01b-guided-post.md).
- **Quick Post** : postez tout de suite des fichiers et des dossiers.
- **Auto Posting** : analyser ou surveiller des dossiers.
- **Envois** : les posts en cours, avec des filtres par état.
- **Recherche** : trouvez des posts sur Usenet avec vos indexeurs. Voir [Recherche](08b-search.md).
- **Outils NZB** : voir, fusionner, diviser et nettoyer des fichiers NZB. Voir [Outils NZB](09c-nzb-tools.md).
- **Serveurs** : vos fournisseurs Usenet, indexeurs et programmes de téléchargement.
- **Paramètres** : options par défaut du programme, en cinq catégories (Général, Envois, Fichiers NZB, Notifications, Historique et file d'attente).
- **Historique** : tout ce que vous avez posté, avec ses [statistiques](09b-statistics.md).
- **Aide** : cette section.

Vous pouvez déposer des fichiers et des dossiers sur n'importe quelle page pour les poster.

## Recherche rapide

**Ctrl+K** (ou le bouton **Aller à...** en haut de la barre de gauche) ouvre une fenêtre pour sauter à une page, à un post, à l'Historique ou à une action : écrivez quelques lettres et appuyez sur Entrée. Elle cherche dans tout l'Historique ; quand il y a plus de résultats que de lignes, la dernière ligne les ouvre tous dans la page Historique.

## Apparence et zone de notification

Dans **Paramètres**, catégorie **Général**, vous pouvez choisir le thème (clair, sombre ou **Suivre Windows**), **Réduire les animations**, et afficher une icône dans la **zone de notification** avec la vitesse et un menu (Ouvrir, **Tout mettre en pause**, Quitter). Avec **Quand la fenêtre est fermée, continuer dans la zone de notification**, les posts continuent après la fermeture de la fenêtre. Un clic sur la notification d'un post l'ouvre. Si vous relancez ngPost alors qu'il tourne déjà (caché dans la zone de notification, par exemple), la fenêtre en cours passe au premier plan et la nouvelle copie se ferme ; un fichier `.nzb` qui lui est donné s'ouvre dans les Outils NZB.

## Nouvelles versions

Une fois par jour, au démarrage du programme, ngPost Deluxe demande à GitHub s'il existe une version plus récente (GitHub ne voit que votre adresse IP). S'il y en a une, un bouton **Version X available** apparaît en bas de la barre de gauche : cliquez dessus pour ouvrir la page de la version. Rien n'est téléchargé ni installé automatiquement, et les versions candidates ne sont jamais signalées.

Pour désactiver cette vérification, décochez **Chercher une nouvelle version au démarrage du programme** dans **Paramètres**, catégorie **Général**, carte **Interface**. La version en ligne de commande et l'image Docker ne vérifient jamais.

## Changer d'ordinateur ou partager une configuration

Dans **Paramètres**, catégorie **Historique et file d'attente**, carte **Exporter et importer les paramètres**, **Exporter les paramètres...** écrit un fichier texte avec les paramètres du programme, les profils, les newsgroups favoris, les notifications choisies et, si vous le voulez, les serveurs. **Importer les paramètres...** lit ce fichier sur un autre ordinateur et montre ce qu'il contient avant de changer quoi que ce soit.

Le fichier ne contient jamais de mot de passe, de jeton, d'adresse de notification, le mot de passe fixe des archives ni de dossier de l'ordinateur. Les serveurs importés restent désactivés jusqu'à ce que vous saisissiez leur mot de passe dans **Serveurs**. Les serveurs que vous avez déjà ne sont pas touchés, et un profil du même nom est conservé sauf si vous demandez de le remplacer. L'ancienne configuration est conservée à côté de la nouvelle (`.before-import`) et ngPost redémarre pour utiliser les nouveaux paramètres.

En ligne de commande : `--export_settings fichier` et `--import_settings fichier` (puis le programme quitte).

Suite : [Serveurs et connexions](02-servers.md).
