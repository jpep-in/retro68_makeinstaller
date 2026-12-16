# 06 · Retro68 : outils, image disque et nommage

[English](en/06-retro68-tools.md) · [Index des notes](README.md)

Statut : constaté dans les sources de Retro68 (clone local, dernier commit `83b9c8d2c5` du 20 novembre 2025).

## Langages et outils de l'hôte

- Les outils de l'hôte propres à Retro68 sont en C++17 avec Boost, compilés pendant la phase native ; seuls les exécutables `Rez` et `ResInfo` sont installés, ni `RezLib` ni `ResourceFiles` ne sont exportés. `libhfs.a` et `hfs.h` sont installés dans la toolchain. Aucun outil Python propre à Retro68 (les 51 fichiers Python suivis sont dans `gcc/`) ; Bash pour construire la toolchain ; Ruby dans le sous-module Multiversal ; `hdisk.pl` vient de hfsutils.
- Outils installés (hors compilateurs et hfsutils) : `Rez`, `ResInfo`, `ConvertObj`, `Elf2Mac`, `MakePEF`, `MakeImport`, `ConvertDiskImage`, `LaunchAPPL`.
- Bibliothèques : `RezLib` (analyseur et compilateur de `.r`, Boost.Wave, Bison) ; `ResourceFiles` (lecture et écriture de MacBinary, AppleSingle, AppleDouble, fichiers natifs et Basilisk ; écriture seule des images `.dsk` par libhfs). Sa représentation ne garde que type, creator, ressources décodées et fork de données : nom, dates, drapeaux du Finder et octets d'origine du fork de ressources sont perdus à la réécriture ; l'écrivain MacBinary prend l'heure courante même quand `SOURCE_DATE_EPOCH` est défini (constaté dans `ResourceFile.cc`, lignes 78-97). Rez accepte deux déclarations du même type et du même ID sans message et ne garde que la seconde ; il recopie les octets UTF-8 des chaînes tels quels, mais accepte les échappements `\0x8E` et `\$8E` (exécuté sur l'hôte, 31 octobre 2026).
- Gabarits Rez : `libretro/Retro68APPL.r`, `RetroPPCAPPL.r`, `RetroCarbonAPPL.r`, `Retro68.r`.
- `ConvertDiskImage` convertit une image existante (Disk Copy, décompression ADC) en image brute ; il ne crée pas de volume.

## Écriture d'une image disque

`add_application()` ([cmake/add_application.cmake](https://github.com/autc04/Retro68/blob/master/cmake/add_application.cmake)) appelle Rez avec `-o nom.bin` et `--cc nom.dsk --cc nom.APPL --cc %nom.ad`, puis déclare la cible `nom_APPL`. `--cc` écrit d'autres représentations du même fichier, choisies par l'extension.

Pour `.dsk`, `ResourceFile::write()` ([ResourceFiles/ResourceFile.cc](https://github.com/autc04/Retro68/blob/master/ResourceFiles/ResourceFile.cc)) :

1. calcule la taille : les deux forks plus 20 Ko, arrondis au multiple de 800 Ko supérieur ;
2. formate le volume par `hfs_format`, nommé d'après le nom du fichier sans extension (27 caractères au plus) ;
3. crée un seul fichier à la racine par `hfs_create`, avec type et creator, et écrit les deux forks.

Ni dossiers, ni plusieurs fichiers, ni dates, ni drapeaux du Finder.

L'option `--copy` de Rez traite ses entrées avant les autres, ce qui peut retenir la mauvaise ressource `SIZE` ; un commentaire d'`add_application.cmake` le signale.

## Nommage

- Verbe suivi de l'objet, en CamelCase, pour les outils qui produisent : `MakePEF`, `MakeImport`, `ConvertObj`, `LaunchAPPL`.
- Nom court pour un outil emblématique : `Rez`, `ResInfo`, `Elf2Mac`.
- Préfixe `Retro`/`Retro68` pour ce qui est propre au projet.
- CMake : `add_<chose>()` dans `cmake/<nom>.cmake`.

Noms retenus pour ce projet : `InstallerScript` (générateur des ressources de script, à la manière de Rez), `MakeInstaller` (paquet complet), `add_installer()` (CMake), `InstallerScriptTypes.r` (définitions Rez), et `RetroInstaller` pour un éventuel assistant propre.

## Révisions

| Date | Révision |
| --- | --- |
| 30 octobre 2026 | Rédaction. |
| 31 octobre 2026 | Corrections après relecture : Python présent dans `gcc/`, lecture des `.dsk` absente, limites de `ResourceFiles` et de Rez. |
