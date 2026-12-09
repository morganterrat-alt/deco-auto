# Deco Auto v2 : mod Geometry Dash (Windows)

Mod Geode qui genere la deco autour du gameplay dans l'editeur de niveaux, avec des indications.
Fait pour Geometry Dash 2.2091 et Geode 6.1.0.

## 1. Compiler le mod (gratuit, sans rien installer)

Le mod est en C++ : il faut le compiler pour obtenir le fichier `.geode`. GitHub le fait pour toi.

1. Cree un compte sur github.com (gratuit).
2. Clique sur **New repository**, nomme-le `deco-auto`, laisse en **Public** et valide.
3. Sur la page du repo, clique sur **uploading an existing file** et glisse tout le contenu du dossier `deco-auto` (les fichiers, pas le dossier lui-meme). Valide avec **Commit changes**.
4. Verifie que le fichier `.github/workflows/build.yml` est bien present. Si le dossier `.github` n'est pas passe : onglet **Actions**, **set up a workflow yourself**, colle le contenu de `build.yml`, puis **Commit changes**.
5. Onglet **Actions** : la compilation demarre seule (environ 5 a 10 minutes). Quand la pastille est verte, ouvre le run et telecharge **deco-auto-windows** en bas de la page.
6. Dezippe : tu obtiens `ozyx.deco-auto.geode`. C'est le fichier a envoyer a ton frere.

Si la pastille est rouge, ouvre le run, copie le message d'erreur et renvoie-le pour correction.

## 2. Installer chez ton frere (PC Windows)

1. Installer Geode si ce n'est pas deja fait : geode-sdk.org, bouton Download, puis l'installateur pointe sur le dossier de Geometry Dash (Steam).
2. Mettre `ozyx.deco-auto.geode` dans le dossier `Geometry Dash/geode/mods`.
   Pour trouver le dossier sur Steam : clic droit sur Geometry Dash > Gerer > Parcourir les fichiers locaux.
3. Lancer le jeu. Si Geode signale que **Node IDs** manque, l'installer depuis le menu Geode (bouton Geode sur l'ecran d'accueil). C'est un mod officiel de Geode.

## 3. Utiliser le mod

1. Dans l'editeur, selectionne la partie de gameplay a decorer (blocs, pics...).
2. Clique sur le bouton vert **Deco** en haut a gauche (a cote d'Annuler / Refaire).
3. Choisis un style : **Neon**, **Sombre**, **Pastel** ou **Demon** (plus dense).
4. Regle le **BPM** de ta musique et la **vitesse** de cette partie (0.5x a 4x) pour que les effets tombent en rythme.
5. Active ou coupe les couches : Glow, Suspensions, Particules, Formes de fond, Effets musique, Degrades.
6. Clique sur **Generer**. La deco creee reste selectionnee : Suppr ou Ctrl+Z pour l'enlever. Chaque generation pioche d'autres objets.

La premiere ouverture de la fenetre peut prendre une seconde : le mod fait la liste des objets de deco du jeu.

### Ce que le mod cree

- Uniquement des objets que le jeu classe en **Decoration** : pas de hitbox, ils ne peuvent pas tuer le joueur.
- Des triggers au-dessus de la section : pulses sur chaque temps, particules qui flottent, formes qui tournent, couleurs qui changent en degrade (deco, fond et sol).
- Les couleurs de depart des canaux 50 a 53 sont reglees automatiquement selon le style. Ctrl+Z ne les remet pas a zero : modifie-les dans le menu Color si besoin.

### Reglages du mod

Menu Geode > Deco Auto > reglages : premier canal de couleur (si 50 a 53 sont deja utilises), BPM par defaut, limite d'objets.

## A savoir

- Toute la deco est **non touchable** : elle ne modifie jamais la hitbox ni le gameplay.
- Le mod a ete ecrit avec l'aide d'une IA. Il peut etre utilise librement en local, mais il ne peut pas etre publie sur le Geode Index (regle de Geode pour les mods ecrits principalement par IA).
