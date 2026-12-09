# Recherche

La page **Recherche** trouve des posts que d'autres personnes ont envoyés sur Usenet et prépare leur fichier NZB. ngPost ne fait que chercher et préparer le NZB : il ne **télécharge pas**. Le téléchargement est fait par votre programme de téléchargement (SABnzbd ou NZBGet).

## Ce qu'il faut

- Un compte chez un **indexeur** qui a l'**API Newznab** (le standard utilisé aussi par Sonarr, Radarr et SABnzbd). Son adresse et votre **clé API** sont dans votre profil sur l'indexeur.
- Pour envoyer les fichiers NZB : SABnzbd ou NZBGet, sur cet ordinateur, sur un NAS ou sur un serveur.

Les deux se règlent dans la page **Serveurs** : la carte **Indexeurs (page Recherche)** et la carte **Programmes de téléchargement (page Recherche)**. Écrivez l'adresse (et la clé API, ou le nom d'utilisateur et le mot de passe) puis appuyez sur **Tester la connexion**. Si une adresse commence par `http://` et n'est pas sur votre réseau local, la clé ou le mot de passe circule en clair : utilisez `https://` si vous le pouvez.

Tant qu'il n'y a pas d'indexeur, la page Recherche affiche un bouton **Ajouter un indexeur**.

## Chercher

1. Écrivez une partie du nom, ou choisissez seulement une **Catégorie**.
2. Choisissez **Tous les indexeurs** ou un seul, puis appuyez sur **Rechercher**. Avec plusieurs indexeurs, les résultats sont réunis et un même post n'apparaît qu'une fois.
3. Le tableau se trie par n'importe quelle colonne. **Plus de résultats** demande les suivants.

Le nombre de requêtes restantes pour aujourd'hui (à la dernière recherche) est affiché quand l'indexeur l'indique : les comptes gratuits en ont peu.

### Filtres

Le bouton **Filtres** contient la taille (**Taille à partir de**, jusqu'à), l'**Âge jusqu'à** en jours, le **Newsgroup** et le nombre de **Fichiers au moins**. Ils sont envoyés avec la recherche suivante (un indexeur qui les connaît renvoie moins de résultats) et masquent aussitôt les résultats qui ne correspondent pas. Un post n'est pas masqué à cause d'une information que son indexeur ne donne pas. **Effacer les filtres** les retire.

## Après avoir trouvé un post

Sélectionnez un ou plusieurs posts, puis :

- **Envoyer à SABnzbd / NZBGet** : ngPost envoie lui-même le fichier NZB, donc la clé API de l'indexeur reste dans ngPost. Le programme de téléchargement télécharge les posts.
- **Voir le contenu** : enregistre le fichier NZB et l'ouvre dans la page [Outils NZB](09c-nzb-tools.md), pour voir ses fichiers, tailles et mot de passe avant de télécharger.
- **Enregistrer le NZB** : les fichiers sont enregistrés dans le dossier indiqué (**Modifier...** pour en choisir un autre). Avec **Ouvrir après l'enregistrement**, ils s'ouvrent avec le programme de votre ordinateur pour les fichiers `.nzb`.
- **Vérifier la disponibilité...** : avant de télécharger, vos serveurs (page Serveurs) sont interrogés pour savoir si les Articles sont toujours là. L'indexeur le compte comme un téléchargement.

## Recherches enregistrées

**Enregistrer cette recherche** garde le texte, l'indexeur, la catégorie et les filtres. Une recherche enregistrée est revérifiée toutes les quelques heures **tant que le programme est ouvert** (toutes les 6 heures par défaut, de 1 à 24 : **Vérifier les recherches enregistrées toutes les**). Chaque vérification coûte **une requête sur chaque indexeur**. Quand de nouveaux posts apparaissent, vous recevez un avis et un nombre à côté de Recherche dans la barre de gauche ; les nouveaux posts sont en gras (« Nouveau depuis la dernière fois »). Rien n'est téléchargé ni envoyé automatiquement : c'est le travail de Sonarr et Radarr.

Ouvrez, **Vérifier maintenant**, renommez ou supprimez une recherche enregistrée depuis la liste **Recherches enregistrées**.

## Historique des recherches

Les 50 dernières recherches sont proposées pendant que vous écrivez. Dans **Paramètres**, vous pouvez les désactiver et vider la liste. Elles sont gardées dans un fichier à part (`ngPost_search_history.json`) qui n'est jamais exporté avec les paramètres.

Voir aussi [Fichiers NZB](09-nzb-files.md) et [Outils NZB](09c-nzb-tools.md).
