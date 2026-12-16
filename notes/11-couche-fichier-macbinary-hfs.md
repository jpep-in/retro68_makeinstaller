# 11 · Couche fichier : MacBinary II et volumes HFS

[English](en/11-macbinary-hfs.md) · [Index des notes](README.md)

Hôte : macOS, Apple clang 17.0.0, CMake 4.3.3, libhfs de la toolchain Retro68 construite depuis la révision `83b9c8d2c5`. Statut : compilé et exécuté sur l'hôte ; rien n'a été essayé sous émulation ni sur matériel. Date : 31 octobre 2026. Étape A3 de [ROADMAP.md](../ROADMAP.md).

## Objet

Première couche des outils en C++17 : lire un fichier MacBinary II en refusant ce qui n'en est pas un, le copier sur un volume HFS par libhfs sans rien perdre (deux forks, type, creator, drapeaux du Finder, position de l'icône, verrouillage, dates brutes), et le relire.

## Code

| Fichier | Rôle |
| --- | --- |
| [common/macbinary.h](../common/macbinary.h), [.cpp](../common/macbinary.cpp) | `MacFile` ; lecture MacBinary II ou III (octets nuls, longueur du nom, CRC de l'en-tête, forks dans les limites du fichier) ; écriture MacBinary II |
| [common/macroman.h](../common/macroman.h), [.cpp](../common/macroman.cpp) | UTF-8 ↔ MacRoman ; contrôle des noms HFS (1 à 31 octets, 27 pour un volume, sans deux-points) |
| [common/hfsvolume.h](../common/hfsvolume.h), [.cpp](../common/hfsvolume.cpp) | formatage d'une image, écriture et lecture d'un fichier à la racine du volume |
| [tests/unit-tests.cpp](../tests/unit-tests.cpp) | test de la couche, lancé par CTest |
| [tests/hfs-roundtrip.cpp](../tests/hfs-roundtrip.cpp) | outil de vérification : `write`, `check`, `same` |
| [tests/crosscheck-hfsutils.py](../tests/crosscheck-hfsutils.py) | contre-épreuve avec hfsutils |

Choix :

- **Dates brutes.** libhfs convertit les dates HFS en heure Unix en retranchant le décalage du fuseau de l'hôte, calculé avec l'état de l'heure d'été du jour pour toutes les dates (`calctzdiff`, `data.c`). Le processus passe en `TZ=UTC0` avant tout appel à libhfs : le décalage devient nul et la valeur HFS passe telle quelle.
- **Type et creator** sont posés par `hfs_setattr` après l'écriture des forks, avec les dates et le verrouillage : `hfs_create` les prend comme des chaînes C qu'un octet nul couperait, et la fermeture du fichier remet la date de modification à l'heure courante.
- **Échec en cours d'écriture** (volume plein, nom pris) : le fichier partiel est supprimé.
- **Noms** : la comparaison des noms est celle du catalogue de libhfs (casse ignorée) ; aucune comparaison d'octets n'est faite à côté. Un nom en Unicode décomposé est refusé (`shortcut:` dans le code).

## Construction et test

```bash
cmake -S . -B build -DRETRO68_TOOLCHAIN=<toolchain Retro68>
cmake --build build && ctest --test-dir build --output-on-failure
```

Compilation sans avertissement (`-Wall -Wextra -Wpedantic`) ; `ctest` : 1 test sur 1 réussi.

Le test vérifie :

- MacRoman : conversion de « Système », aller-retour des 255 octets non nuls, refus d'un caractère hors MacRoman, d'une séquence UTF-8 cassée, d'un nom de 32 caractères ou contenant un deux-points ;
- MacBinary : aller-retour pour des forks de 0, 1, 127, 128, 129 et 100 000 octets ; refus d'un CRC faux, d'un octet 74 non nul, d'un fichier tronqué ;
- volume de 800 Ko : cinq fichiers (forks vides, fork de données seul, fork de ressources seul de 513 octets, deux forks de 100 000 et 511 octets, nom accentué de 31 caractères), dates 0, `$FFFFFFFF`, d'hiver et d'été, drapeaux `$FFFF`, position négative, type à zéro, fichier verrouillé ; écriture, démontage, relecture en lecture seule, égalité de chaque champ ; refus de « EMPTY » à côté de « Empty » ; refus d'un fichier plus grand que le volume, sans fichier partiel laissé ;
- dates brutes dans l'image même : `$A5A5A5A5` et `$5A5A5A5A` doivent se trouver dans le catalogue.

Ce dernier point a été ajouté après une contre-épreuve. Sans le passage en UTC, sous `TZ=Europe/Paris`, le test passait encore : l'écriture et la relecture par libhfs se compensent, alors que la date écrite sur le disque est décalée. Avec la recherche des octets bruts, le même essai échoue sur les deux dates ; le code rétabli, il réussit.

## Contre-épreuve avec hfsutils

hfsutils (`hformat`, `hcopy -m`) lit et écrit le MacBinary avec son propre code, sur la même libhfs. Les 19 fichiers MacBinary du corpus de l'utilisateur (huit Installer, huit scripts, trois fichiers System et Compléments système, jusqu'à 1,1 Mo de fork de ressources) passent dans les deux sens :

```bash
python3 -I tests/crosscheck-hfsutils.py <toolchain Retro68> build <dossier vide> <corpus>/*/*.bin
```

| Sens | Résultat |
| --- | --- |
| `hfs-roundtrip write`, relecture par nous | 19 fichiers identiques |
| `hfs-roundtrip write`, extraction par `hcopy -m` | 19 fichiers identiques, champ par champ |
| `hformat` et `hcopy -m`, lecture par `hfs-roundtrip check` | 19 fichiers identiques, `hasBeenInited` mis à part |

Six paires de volumes : les fichiers de même nom Macintosh (six « Installation », deux « System »…) vont sur des volumes séparés. Code de sortie : 0.

En copiant vers le volume, `hcopy -m` efface le drapeau `hasBeenInited` (`$0100`), comme MacBinary II le recommande pour que le Finder replace l'icône ; c'était le cas de quatre fichiers (Installer de DaynaPORT et de NSI, deux scripts). Notre copie garde tous les drapeaux ; le choix des drapeaux à effacer appartient à MakeInstaller (étape A5). Le script compare donc ce sens-là à la source moins ce drapeau.

## Enseignements

- **Exécuté sur l'hôte.** Les forks et les informations de catalogue d'un fichier MacBinary II passent sur un volume HFS et en reviennent sans perte, vérifié octet par octet et par un lecteur indépendant.
- **Exécuté sur l'hôte.** libhfs déplace les dates selon le fuseau de l'hôte, d'une façon qu'un aller-retour par libhfs ne montre pas ; le passage en UTC l'annule, et seul un contrôle des octets du disque ou un autre outil le prouve.
- **Exécuté sur l'hôte.** hfsutils efface `hasBeenInited` en copiant.

## Limites

- Fichiers à la racine seulement : les dossiers viendront avec MakeInstaller (A5), comme l'image partitionnée et le choix des drapeaux à effacer.
- MacBinary I refusé (pas de CRC) ; le commentaire Get Info du MacBinary n'est pas copié.
- Volume d'au moins 800 Ko : libhfs refuse de formater plus petit.
- Les dates de création et de sauvegarde du volume sont celles du moment.
- Aucun volume produit ici n'a encore été monté par un Macintosh émulé.

## Révisions

| Date | Révision |
| --- | --- |
| 31 octobre 2026 | Rédaction. |
