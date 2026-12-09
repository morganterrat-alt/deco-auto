# Deco Auto v3.1 : mod Geometry Dash (Windows)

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
2. Clique sur le bouton vert **Deco** en haut a gauche.
3. Choisis un style : **Neon**, **Sombre**, **Pastel** ou **Demon**.
4. Active ou coupe les couches de **Deco** (colonne de gauche) et les **Effets** (colonne de droite).
5. Regle la **densite**, la **vitesse** de la section et le **BPM** de la musique.
6. Clique sur **Generer**. Ctrl+Z enleve tout.

### Comment le mod place la deco

- Il lit les blocs colonne par colonne et calcule la zone que la camera montre a chaque endroit : la deco reste dans cette zone.
- Contours lumineux colles aux bords visibles des blocs.
- Structure : sous une plateforme au-dessus du vide, il prolonge vers le bas ; s'il y a du gameplay dessous, il met seulement une chaine ou une epine qui pend.
- Details (herbe, petits objets) poses sur le dessus des blocs.
- Particules dans l'air, jamais collees au gameplay, une seule par case.
- Fond anime sur 3 plans : formes proches, formes lointaines plus pales, objets qui flottent entre les deux.

### Effets

- Pulses sur chaque temps, particules qui flottent, formes qui tournent.
- Fond en profondeur : chaque plan du fond defile a sa propre vitesse.
- Le plan lointain tourne et respire (transparence), les objets du fond flottent, la ligne du sol pulse.
- Zoom camera : petit coup de zoom sur les temps forts.
- Flash du fond + tremblement de camera sur les temps forts.
- Apparition animee : la deco arrive en fondu en remontant quand le joueur approche.
- Degrades de couleurs sur la deco, le fond et le sol.

Les couleurs de depart des canaux 50 a 55 sont reglees selon le style (Ctrl+Z ne les annule pas : modifie-les dans le menu Color).

### Reglages du mod

Menu Geode > Deco Auto > reglages : premier canal de couleur (si 50 a 55 sont deja utilises), BPM par defaut, limite d'objets.

## A savoir

- Toute la deco est **non touchable** : elle ne modifie jamais la hitbox ni le gameplay.
- Le mod a ete ecrit avec l'aide d'une IA. Il peut etre utilise librement en local, mais il ne peut pas etre publie sur le Geode Index (regle de Geode pour les mods ecrits principalement par IA).
