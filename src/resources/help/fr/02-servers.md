# Serveurs et connexions

Un serveur est votre fournisseur Usenet. Vous pouvez en saisir plusieurs : les envois sont téléversés sur tous les serveurs activés.

## Champs

- **Hôte** et **Port** : fournis par votre fournisseur. Les ports habituels sont 563 (ou 443) avec SSL et 119 sans.
- **SSL** : utilisez-le dès que votre fournisseur le propose. Il chiffre la connexion.
- **Nom d'utilisateur** et **Mot de passe** : votre compte.
- **Connexions** : le nombre de connexions ouvertes en parallèle. Plus de connexions peuvent aller plus vite, mais votre fournisseur a une limite (souvent de 20 à 50). La dépasser provoque des erreurs.
- **utiliser pour vérifier** : le serveur est interrogé pour [vérifier les posts](07-failed-articles.md) et les fichiers NZB. Choisissez un serveur d'un autre fournisseur ; désactivez-le s'il doit seulement vérifier (il n'est alors pas utilisé pour l'envoi).
- **secours** : le serveur n'est pas utilisé au début d'un envoi. Si les connexions aux autres serveurs sont perdues ou refusées, l'envoi continue dessus automatiquement. Avec plusieurs serveurs de secours, ils sont utilisés l'un après l'autre, dans l'ordre de la liste (la priorité).

## Tester la connexion

Cliquez sur **Tester la connexion** avant de poster. Le test se connecte et s'identifie, et vous dit si l'hôte, le port, le réglage SSL ou les identifiants sont incorrects.

## Test de vitesse

**Test de vitesse...** mesure la vitesse d'envoi du serveur : des articles de données aléatoires sont postés dans `alt.binaries.test` (le groupe fait pour les tests) avec 1, 2, 4, 8... connexions, jusqu'au maximum choisi, quelques secondes chacun (au plus 50 Mo chacun). Il mesure aussi le temps de connexion et l'aller-retour. Cela compte dans votre quota si votre abonnement en a un.

Le conseil : le **nombre de connexions** est le plus petit qui atteint 90 % de la meilleure vitesse (plus de connexions ne vont pas plus vite et chargent le serveur), la **taille des articles** dépasse 700 Kio seulement quand l'aller-retour est long (au plus 900 Kio, sous la limite de 1 Mo de certains fournisseurs). **Appliquer le conseil** change le serveur et la taille des articles des paramètres. Si le serveur refuse des connexions, le test s'arrête là : c'est la limite de votre fournisseur.

## Indexeurs et programmes de téléchargement

La page Serveurs a deux cartes de plus pour la page [Recherche](08b-search.md) : **Indexeurs (page Recherche)**, avec l'adresse et la clé API de vos indexeurs Newznab, et **Programmes de téléchargement (page Recherche)**, avec SABnzbd ou NZBGet (adresse et clé API, ou nom d'utilisateur et mot de passe). **Tester la connexion** les vérifie. Les mêmes programmes de téléchargement peuvent recevoir le NZB de chaque post, voir **Après l'envoi** dans [Fichiers NZB](09-nzb-files.md).

## Erreurs courantes

- *Connexion impossible* : hôte ou port incorrect, pas d'internet, ou un pare-feu ou un VPN bloque la connexion.
- *Échec de l'authentification* : nom d'utilisateur ou mot de passe incorrect. Ne réessayez que quelques fois : les fournisseurs peuvent bloquer temporairement un compte après de nombreuses connexions échouées.
- *Trop de connexions* : diminuez le nombre de connexions.

Voir aussi [Problèmes courants](12-problems.md).
