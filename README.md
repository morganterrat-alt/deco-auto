# Deco Auto : mod Geometry Dash (Windows)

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

1. Dans l'editeur, selectionne la partie de gameplay a decorer (blocs, pics, orbes...).
2. Clique sur le bouton vert **Deco** en haut a gauche (a cote d'Annuler / Refaire).
3. Choisis un style :
   - **Neon** : halo lumineux + particules
   - **Structure** : halo + piliers sous les plateformes au-dessus du vide
   - **Abstrait** : grandes formes de fond + particules
   - **Demon** : tout, en dense
4. Ajuste les cases et la densite si besoin, lis le conseil affiche, puis **Generer**.
5. La deco creee reste selectionnee : Suppr pour l'effacer, ou Ctrl+Z. Regenerer donne une nouvelle variante (placement aleatoire).

### Les couleurs

La deco utilise 4 canaux de couleur (bouton couleurs de l'editeur) :

| Canal | Utilise pour | Conseil |
|---|---|---|
| 50 | Halo | couleur vive, cocher Blending |
| 51 | Particules | blanc ou couleur claire |
| 52 | Piliers | sombre, proche du fond |
| 53 | Formes de fond | opacite 20 a 40 % |

### Reglages du mod

Menu Geode > Deco Auto > reglages : premier canal de couleur, groupe a ajouter a toute la deco (pratique pour l'animer avec un trigger), ID des objets utilises pour les particules, piliers et formes, limite d'objets.

Astuce : pour un style plus perso, remplace l'ID des particules par un objet de deco que tu aimes (bouton Info sur un objet dans l'editeur pour voir son ID).

## A savoir

- Toute la deco est **non touchable** : elle ne modifie jamais la hitbox ni le gameplay.
- Le mod a ete ecrit avec l'aide d'une IA. Il peut etre utilise librement en local, mais il ne peut pas etre publie sur le Geode Index (regle de Geode pour les mods ecrits principalement par IA).
