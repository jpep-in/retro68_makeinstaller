# 19 · Écran d'accueil

[English](en/19-splash-screen.md) · [Index des notes](README.md)

Hôte : macOS, toolchain Retro68 locale (Rez, libhfs, hfsutils), ImageMagick 7.1.2, QEMU 11.1.0. Bancs de la [note 17](17-dossiers-speciaux-et-system-7.md) : Snow v1.5.0, Macintosh Plus de 4 Mo en System 6.0.8 et SE/30 en System 7.0.1 ; QEMU `q800` en Mac OS 8.1 français, écran de 640 × 480 en 256 couleurs. Installer 4.0.3 français (System 7.5) du corpus de l'utilisateur. Révision du projet : `0b780dd` et les changements que décrit cette note. Statut : compilé et exécuté sur l'hôte ; écrans d'accueil exécutés en émulation ; rien n'a été essayé sur matériel. Date : 1er novembre 2026.

## Objet

Sans écran d'accueil, l'Installer s'ouvre directement sur l'installation standard ([note 18](18-inventaire-du-format-4.md)). Un kit peut maintenant en donner un, en noir et blanc, et en couleur s'il le souhaite.

## Ce que dit le guide

Constaté dans les sources : le « Installer 4.0.3 Technical Guide », section « Adding a Splash Screen », fait chercher dans le script une PICT nommée « Splash Screen », d'ID supérieur à 1024. L'Installer l'affiche dès son ouverture, avec un bouton pour la fermer. Une PICT nommée « Color Splash Screen » la remplace sur un écran de 16 couleurs ou niveaux de gris et plus. L'image fait au plus 433 pixels de large sur 220 de haut. Le guide conseille la palette système pour la couleur ; il conseille de dessiner en bitmap tout texte qui n'est pas en Geneva 9 ou 12, Chicago 12 ou Monaco 9, seules polices sûres d'être là.

Les écrans d'accueil des scripts du corpus :

| Script | Noir et blanc | Couleur |
| --- | --- | --- |
| System 6.0.7 français | 500, 417 × 214, PICT version 1 | — |
| System 7.0.1 et 7.1 français | 500, compressée | 501, compressée |
| System Update 3.0 français | 1025, 333 × 198, version 2 | 1024, 335 × 198, version 2 |
| System 7.5 français | 1500, 338 × 200, version 1 | 1501, 338 × 200, version 2 |
| NSI 1.4.5 | 1025, 358 × 215, version 1 | 1026, 358 × 215, version 2 |
| DaynaPORT 7.5.3 | 128, 374 × 220, version 2 | — |

Les ID d'Apple ne respectent pas tous la règle du guide ; c'est le nom que l'Installer cherche. Tous ont des attributs nuls. L'écran de DaynaPORT est une image bitmap : nom de l'installeur, liste des cartes, logo, copyright. Celui de NSI est un texte d'accueil, dessiné en polices système par les opcodes de texte de QuickDraw : il présente le logiciel, l'installation standard et personnalisée, avec des icônes ; sa version couleur ne diffère que par les icônes. Ni l'un ni l'autre n'est repris dans le dépôt.

## Kit

```yaml
splash:
  black-and-white: Splash.pict
  color: Splash color.pict    # facultative
```

Chaque valeur désigne un fichier PICT de l'hôte, avec son en-tête de 512 octets, tel que l'écrivent les logiciels de dessin et ImageMagick. Il est cherché comme une source : dans les dossiers de `--sources`, ou à côté du kit. `black-and-white` est obligatoire dès que `splash` est là. Le schéma refuse `color` seule : le guide associe toujours les deux images.

Le format PICT évite à InstallerScript de convertir des images. ImageMagick en écrit depuis un PNG :

```bash
magick Splash.png -monochrome Splash.pict
magick "Splash color.png" -colors 256 "Splash color.pict"
```

Il écrit des PICT version 2, dont l'image est un PixMap, même en noir et blanc. Exécuté en émulation : le QuickDraw du Plus en System 6.0.8 les dessine.

## Script

InstallerScript écrit le fichier, moins son en-tête, en PICT 1025 « Splash Screen » et 1026 « Color Splash Screen », attributs nuls. Il refuse, avec la ligne et la colonne du kit :

- un fichier sans image après l'en-tête (opcode de version 1 ou 2 absent) : `Text.pict: not a PICT file (a 512-byte header, then a picture)` ;
- une image plus grande que 433 × 220, mesurée sur son cadre : `Big.pict: the picture is 434 × 100 pixels; the Installer shows at most 433 × 220`.

Le fichier de dépendances (`--depfile`) cite les images, et `add_installer()` refait le script quand l'une change. Le contrôle du script compilé accepte une PICT nommée « Splash Screen » ou « Color Splash Screen », d'ID supérieur à 1024 ; il refuse toute autre PICT, comme tout autre type hors des profils. MakeInstaller, qui applique ce contrôle au script, l'accepte donc.

`tests/check-script.py` couvre ces cas : un kit avec les deux images (contenu, nom, ID et attributs relus dans le script, `--check` réussi) ; une image trop grande, un fichier qui n'est pas une PICT, une image absente, `color` seule ; trois scripts écrits à la main pour le contrôle (écran d'accueil accepté, autre PICT refusée, ID 128 refusé). `ctest` : 5 tests sur 5 réussis.

## Essais en émulation

Le kit des dossiers de la note 17, avec deux images de 433 × 220 faites par ImageMagick (`-monochrome`, puis `-colors 64`), passe par InstallerScript et MakeInstaller. L'Installer est lancé depuis le disque de distribution, comme dans la note 17.

| Machine, System | Écran | Après le bouton |
| --- | --- | --- |
| Plus, 6.0.8, écran noir et blanc | image noir et blanc à 95 s, 40 s après le double-clic, bouton « Continuer… » grisé et curseur en montre tant que l'Installer se charge ; bouton actif à 105 s (capture) | « Installation standard » |
| SE/30, 7.0.1, écran noir et blanc | image noir et blanc à 58 s, 18 s après le double-clic | « Installation standard » |
| Quadra 800 (QEMU), Mac OS 8.1, 256 couleurs | image couleur (capture) ; Entrée ferme l'écran | « Installation standard » |

Un second kit reprend les deux images de NSI, une PICT version 1 faite de texte et sa version couleur. InstallerScript les accepte, et l'Installer les affiche sur SE/30 en 7.0.1 et sous Mac OS 8.1.

Codes de sortie : 0 pour chaque `snow-runner`, par fin de délai ; 0 pour QEMU.

![Écran d'accueil noir et blanc, sur un Plus en System 6.0.8.](captures/19-accueil-noir-et-blanc.png)

*Écran d'accueil noir et blanc, sur un Plus en System 6.0.8.*

![Écran d'accueil couleur, sous Mac OS 8.1.](captures/19-accueil-couleur.png)

*Écran d'accueil couleur, sous Mac OS 8.1.*

## Enseignements

- **Exécuté en émulation.** Une PICT nommée « Splash Screen » fait afficher un écran d'accueil, avec un bouton « Continuer… », de System 6.0.8 à Mac OS 8.1 ; « Color Splash Screen » la remplace sur un écran en couleur. Sur un Plus, l'écran couvre le chargement de l'Installer : le bouton ne s'active qu'à la fin.
- **Exécuté en émulation.** Les PICT version 2 d'ImageMagick s'affichent aussi sur un Plus en System 6.0.8 : InstallerScript n'a pas besoin de convertir les images.
- **Constaté dans les sources.** Retro68 n'a pas d'outil qui convertisse une image en PICT, et son Rez refuse l'instruction `read` ; InstallerScript écrit donc les images en hexadécimal.

## Limites

- Images PICT seulement, par décision de l'utilisateur : un PNG passe par ImageMagick, avec les commandes ci-dessus, ou par un autre outil.
- Non essayés : `color` sans `black-and-white`, que le schéma refuse ; un écran de 16 couleurs ; System 6.0.7, 7.5.3 et le matériel.
- La taille est contrôlée sur le cadre de l'image : une image plus grande, réduite par son cadre, n'est pas refusée.
- Chaque cas a tourné une fois.

## Révisions

| Date | Révision |
| --- | --- |
| 1er novembre 2026 | Rédaction. |
