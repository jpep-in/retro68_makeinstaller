# 15 · Fonction CMake `add_installer()` et exemple

[English](en/15-add-installer.md) · [Index des notes](README.md)

Hôte : macOS, Apple clang 17.0.0, CMake 4.3.3, GNU Make 3.81, Ninja 1.13.1, toolchain Retro68 locale (GCC 12.2.0 m68k, Rez, libhfs, hfsutils). Banc : Snow v1.5.0 par `snow-runner` du dépôt Mamba (révision `6c3ac65`), lancé par [snow-install.sh](../prototypes/install-test/snow-install.sh) ; Macintosh Plus de 4 Mo, ROM `4D1F8172`, System 6.0.8 en anglais avec son Finder ; Installer 4.0.3 français (System 7.5) du corpus de l'utilisateur. Révision du projet : `60b03af` et les changements que décrit cette note. Statut : compilé et exécuté sur l'hôte ; exemple installé et lancé en émulation ; rien n'a été essayé sur matériel. Date : 1er novembre 2026. Étape A6 de [ROADMAP.md](../ROADMAP.md).

## Objet

Relier InstallerScript et MakeInstaller à la construction d'un projet Retro68 : l'application, son script et ses disques de distribution se construisent par une seule commande, puis se reconstruisent quand l'un de leurs fichiers change, et seulement alors. Le montrer sur une application écrite pour le projet, sans composant d'Apple dans le dépôt.

## `add_installer()`

[cmake/add_installer.cmake](../cmake/add_installer.cmake) :

```cmake
include(add_installer)
add_installer(<nom>
    KIT <kit.yaml>
    [SCRIPT <nom de fichier>]   # "<nom> Script.bin" par défaut
    [SIZE <taille>]             # taille fixe du volume, par exemple 800K
    [SOURCES <dossier>...]      # dossier binaire courant, puis dossier du kit, par défaut
    [DEPENDS <cible>...])       # cibles qui construisent les sources, comme <application>_APPL
```

La cible `<nom>_INSTALLER` écrit dans le dossier binaire courant :

1. le script, par InstallerScript, avec son `.r` (`<nom>.r`) et un fichier de dépendances (`<nom>.d`) ;
2. `<nom>.dsk`, par MakeInstaller, si l'Installer est configuré ;
3. `<nom>.hda`, sur le même script, si l'image qui donne le driver est configurée aussi.

Les fichiers d'Apple et les images de l'utilisateur appartiennent à la machine qui construit, pas au projet : ce sont des variables du cache.

| Variable | Rôle |
| --- | --- |
| `APPLE_INSTALLER` | Installer 4.0.3 en MacBinary ; sans lui, le script seul est écrit, avec un message |
| `MAKEINSTALLER_DRIVER_FROM` | image partitionnée dont les `.hda` reprennent le driver ; sans elle, pas de `.hda` |
| `MAKEINSTALLER_TOOLS` | dossier d'InstallerScript et de MakeInstaller, c'est-à-dire le dossier de construction de ce projet ; les outils sont cherchés par `find_program`, d'abord là |
| `MAKEINSTALLER_STRICT` | refuse la configuration sans `APPLE_INSTALLER`, pour une intégration continue qui doit produire les disques |

Erreurs de configuration : argument inconnu ou vide, `KIT` absent, outils introuvables, `APPLE_INSTALLER` absent ou d'un autre type et creator que `APPL` et `kajr`, image du driver absente ou sans Driver Descriptor Map. La fonction demande CMake 3.20, première version qui accepte `DEPFILE` avec les générateurs Makefile.

## Sources et dépendances

Les sources d'un kit étaient cherchées à côté du kit. Celles d'un projet Retro68 sont produites dans le dossier binaire, alors que le kit reste dans les sources. Les deux outils acceptent donc `--sources <dossier>`, répété : une source relative est cherchée dans chacun de ces dossiers, dans l'ordre, et à côté du kit quand l'option manque. Une source introuvable donne `kit.yaml:9:9: Hello.bin: not found in <dossiers>`. La recherche est la même fonction pour les deux outils ([InstallerScript/sources.cpp](../InstallerScript/sources.cpp)) : le script et le disque désignent les mêmes fichiers.

InstallerScript écrit aussi, avec `--depfile`, la règle Make des fichiers dont le script est fait : le kit, `InstallerScriptTypes.r` et chaque source. CMake la transmet à Make et à Ninja. Le kit reste la seule liste des sources, et `add_installer()` n'a pas à la répéter. Celui de l'exemple, dans un dossier dont le nom a une espace :

```make
<build>/hello\ build/Hello\ Kit\ Script.bin: \
  <dépôt>/examples/hello/kit.yaml \
  <dépôt>/RIncludes/InstallerScriptTypes.r \
  <build>/hello\ build/Hello.bin
```

Les disques dépendent du script, de l'Installer, de MakeInstaller et de l'image du driver. Une source modifiée réécrit le script, et le script réécrit les disques.

## Exemple

[examples/hello](../examples/hello/) est une application écrite pour le projet, `Hello`. Elle ouvre une fenêtre qui dit d'où elle vient, puis se ferme sur un clic ou une touche. Sa ressource `vers` 1 porte la version 1.0, et son creator est `MIex`. Son kit l'installe dans un dossier « Hello Folder » à la racine du disque cible :

```cmake
add_application(Hello hello.c hello.r CREATOR MIex)
add_installer(HelloKit KIT kit.yaml SCRIPT "Hello Kit Script.bin" DEPENDS Hello_APPL)
```

```bash
cmake -S examples/hello -B build-hello \
    -DCMAKE_TOOLCHAIN_FILE=<toolchain Retro68>/m68k-apple-macos/cmake/retro68.toolchain.cmake \
    -DMAKEINSTALLER_TOOLS=build [-DAPPLE_INSTALLER=<Installer 4.0.3.bin>] [-DMAKEINSTALLER_DRIVER_FROM=<image partitionnée>]
cmake --build build-hello
```

## Tests sur l'hôte

[tests/check-cmake.py](../tests/check-cmake.py) copie le module et l'exemple sous un dossier dont le nom contient une espace, ainsi que les deux outils, pour pouvoir les modifier. Un faux Installer de type `APPL` et de creator `kajr` remplace celui d'Apple, et une image synthétique donne le driver. Le test vérifie :

- **refus à la configuration :** mode strict sans Installer, Installer d'un autre type, Installer absent, image sans Driver Descriptor Map, argument inconnu ;
- **sans Installer :** la configuration réussit avec un message, et la construction écrit le script, pas de disque ;
- **deux kits** d'un même projet construits en parallèle (`-j 4`) ;
- **constructions de l'exemple,** avec Make, puis avec Ninja :

| Construction | Fichiers réécrits, attendus et observés |
| --- | --- |
| propre | `Hello.bin`, `Hello Kit Script.bin`, `HelloKit.dsk` (819 200 octets), `HelloKit.hda` |
| seconde, sans changement | aucun |
| `hello.c` modifié | les quatre |
| `kit.yaml` modifié | le script et les deux disques |
| MakeInstaller modifié | les deux disques |
| InstallerScript modifié | le script et les deux disques |

`ctest` : 5 tests sur 5 réussis, depuis un dossier de construction neuf, sans avertissement de compilation ; le test `cmake` dure 16 s.

Contre-épreuves : le test échoue avec les deux générateurs quand `DEPFILE` est retiré du module (une application modifiée ne réécrit plus le script) et quand InstallerScript sort des dépendances du script.

**Défaut trouvé.** Le premier contrôle de l'Installer lisait le type et le creator par `file(READ … OFFSET 65 LIMIT 8)`. CMake lit alors le fichier par lignes, et ajoute un saut de ligne aux huit octets quand un octet `$0A` suit dans le fichier. Le faux Installer du test n'en contenait pas, et passait. L'Installer d'Apple en contient, et était refusé. Le module lit maintenant ces octets en hexadécimal. Le faux Installer porte désormais un saut de ligne dans son fork de données, et l'ancienne lecture fait échouer le test.

## Essai sous Snow

L'exemple est construit avec l'Installer du corpus et le driver de l'image du System 6.0.8 ; la cible est un volume vide « Cible » de 800 Ko, partitionné par `mkkit-a2.py` :

```bash
cmake -S examples/hello -B <build> -DCMAKE_TOOLCHAIN_FILE=<toolchain Retro68>/m68k-apple-macos/cmake/retro68.toolchain.cmake \
    -DMAKEINSTALLER_TOOLS=build -DAPPLE_INSTALLER="<Installer 4.0.3.bin>" -DMAKEINSTALLER_DRIVER_FROM=<image du System 6.0.8>
cmake --build <build>
python3 -I -c 'import importlib.util as u
s = u.spec_from_file_location("a2", "prototypes/install-test/mkkit-a2.py"); a2 = u.module_from_spec(s); s.loader.exec_module(a2)
a2.write_target("<dossier>", [])'
DIST=<build>/HelloKit.hda SECONDS_RUN=95 bash prototypes/install-test/snow-install.sh <dossier> "<Installer 4.0.3.bin>" d \
    --double-click 471,180,42000 --double-click 258,148,55000 --screenshot-at 100000 --click 245,285,105000 \
    --screenshot-at 112000 --click 406,290,115000 --screenshot-at 130000 --click 377,252,140000 \
    --double-click 471,120,150000 --double-click 110,110,165000 --screenshot-at 178000 \
    --double-click 120,128,190000 --screenshot-at 205000
```

Code de sortie de `snow-runner` : 0. Déroulé, en temps émulé :

| Instant | Action | Constat |
| --- | --- | --- |
| 42 s | double-clic sur le disque « Hello Kit » | fenêtre : Hello, Hello Kit Script, Installation |
| 55 s | double-clic sur « Installation » | à 100 s, installation standard : « Hello 1.0, an application built with Retro68. », destination « System 6.0.8 » |
| 105 s | clic sur « Lecteur » | destination Cible |
| 115 s | clic sur « Installer » | à 130 s, « L'installation a réussi » |
| 140 s | clic sur « Quitter » | retour au Finder |
| 150 s, 165 s | double-clic sur Cible, puis sur « Hello Folder » | à 178 s, le dossier contient Hello |
| 190 s | double-clic sur Hello | à 205 s, la fenêtre de Hello |

La cible relue après l'essai contient le fichier « Desktop » du Finder et le dossier « Hello Folder », où se trouve Hello (`APPL`/`MIex`, fork de ressources de 12 586 octets, fork de données vide). Il n'y a pas de dossier « Installer Temp ». Les dates de création et de modification sont celles de la source. Le fork de ressources est identique à celui de `Hello.bin`, sauf 30 octets entre les positions 48 et 125. Ces octets se trouvent dans la zone de l'en-tête réservée au système (octets 16 à 127), où l'on lit après l'installation le nom, le type et le creator du fichier. L'auteur de cette écriture, l'Installer ou le Resource Manager, n'est pas établi.

Trois passages préalables ont servi à placer les clics. Au premier, le double-clic à la position de l'Installer de la note 14 a ouvert Hello depuis le disque de distribution. Le Finder range en effet les icônes neuves dans l'ordre alphabétique de leurs noms, et Hello vient avant Installation. Hello a donc aussi tourné depuis ce disque.

![Le dossier créé par l'Installer sur Cible, avec Hello.](captures/15-dossier-installe.png)

*Le dossier « Hello Folder » créé par l'Installer sur Cible, avec Hello.*

![Hello, lancé depuis Cible après l'installation.](captures/15-hello-installe.png)

*Hello, lancé depuis Cible après l'installation.*

## Enseignements

- **Exécuté sur l'hôte.** Une construction propre de l'exemple produit l'application, le script et les deux disques. Une seconde construction ne réécrit rien, et chaque changement réécrit ce qui en dépend, avec Make comme avec Ninja. Le script se construit et se contrôle sans aucun fichier d'Apple.
- **Exécuté en émulation.** Le disque construit par `add_installer()` installe une application construite par Retro68, et cette application tourne depuis la cible. L'Installer crée le dossier que donne `path`, qui n'avait pas encore été essayé.
- **Exécuté en émulation.** Après l'installation, la zone réservée au système de l'en-tête du fork de ressources diffère de la source. Les ressources, les forks et les dates sont conservés.
- **Exécuté sur l'hôte.** Un contrôle écrit en CMake doit lire les octets binaires en hexadécimal.

## Limites

- Les outils ne s'installent pas encore. Un projet trouve le module par `CMAKE_MODULE_PATH`, comme l'exemple, et les outils par `MAKEINSTALLER_TOOLS`. L'installation dans la toolchain est rattachée à l'étape A8.
- Le fichier de dépendances n'échappe que les espaces et `#` : un chemin qui contient `$` ou `\` n'est pas pris en charge.
- Le nom des disques est `<nom>.dsk` et `<nom>.hda`, sans option pour le changer.
- Chaque reconstruction de l'application lui donne une nouvelle date de création, que Rez lui attribue. Le script et les disques sont donc réécrits à chaque fois.
- Générateurs Make et Ninja seulement ; Xcode n'a pas été essayé.
- Un seul cas sous Snow, une installation sur une cible vide. Les cas de version, plus ancienne ou plus récente sur la cible, reposent sur les mêmes règles et ont été essayés dans les notes 10, 13 et 14.
- Plus en System 6.0.8 seulement ; clics à des instants fixes, vérifiés par les captures et la relecture de la cible.

## Hello dans les deux éditions de l’Installer, 17 décembre 2026

L’objectif était de montrer le même kit Hello avant installation dans les éditions française et américaine de l’Installer 4.0.3. Le texte du kit reste en anglais. L’hôte utilisait macOS, Retro68 (GCC 12.2.0 m68k) et la révision `d40d56b` du projet. Le programme `snow-runner` de Mamba a lancé Snow 1.6.0 (`85608d8`) avec un Macintosh Plus de 4 Mo, la ROM `4D1F8172` et System 6.0.8 en anglais.

Exécuter deux fois ces commandes depuis la racine du dépôt, avec les outils de l’hôte construits dans `build`. Pour chaque essai, affecter à `I` le chemin absolu du fichier MacBinary correspondant. Utiliser `TAG=fr` pour l’Installer français de System 7.5 et `TAG=us` pour l’Installer américain du kit Mamba.

```bash
set -e
D=$(mktemp -d /private/tmp/"hello-$TAG.XXXXXX")
cmake -S examples/hello -B "$D/hello" \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/../Retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake" \
    -DMAKEINSTALLER_TOOLS="$PWD/build" \
    -DAPPLE_INSTALLER="$I" \
    -DMAKEINSTALLER_DRIVER_FROM="/Applications/Mini vMac/boot608.hda" \
    -DMAKEINSTALLER_STRICT=ON
cmake --build "$D/hello"
python3 -I -c 'import importlib.util as u, sys
s = u.spec_from_file_location("a2", "prototypes/install-test/mkkit-a2.py"); a2 = u.module_from_spec(s); s.loader.exec_module(a2)
a2.write_target(sys.argv[1], [])' "$D"
env DIST="$D/hello/HelloKit.hda" SECONDS_RUN=65 bash prototypes/install-test/snow-install.sh "$D" "$I" "$TAG" \
    --double-click 471,180,42000 --double-click 258,148,55000 \
    --screenshot-at 100000 --click 245,285,105000 --screenshot-at 112000
```

Les deux constructions, la préparation des cibles et les deux exécutions en émulation ont rendu le code 0. À 100 secondes de temps émulé, [l’édition française](captures/15-hello-installer-fr.png) affiche « Installation standard » et [l’édition américaine](captures/15-hello-installer-en.png) affiche « Easy Install », comme attendu. Ces deux captures illustrent les README.

Au démarrage des deux essais, Snow a signalé `Illegal instruction at PC $00400594`. La cause n’a pas été étudiée. Les essais se sont arrêtés avant tout clic sur Installer, sans relecture des cibles ni essai sur matériel.

## Révisions

| Date | Révision |
| --- | --- |
| 1er novembre 2026 | Rédaction. |
| 17 décembre 2026 | Captures de Hello avec les éditions française et américaine de l’Installer 4.0.3. |
