# 27 · Dossier rempli depuis une image disque, add_installer() facultatif, schéma en version 1, clés renommées

[English](en/27-folders-from-images.md) · [Index des notes](README.md)

Hôte : macOS 27.2, Apple clang 17.0.0, CMake 4.3.3, toolchain Retro68 locale (Rez, libhfs, hfsutils). Statut : exécuté sur l'hôte (`ctest`, 5 tests sur 5) ; disque de Mamba construit par CMake et comparé fichier par fichier au disque validé sous émulation ([NT-06 de Mamba](https://github.com/jpep-in/mamba/blob/main/docs/fr/notes/nt-06-installing-the-network-stack.md)) ; le nouveau disque n'a pas été essayé sous émulation ni sur matériel. Date : 4 novembre 2026.

## Besoin

Le disque de l'installeur de Mamba contient, à côté de son propre Installer, les deux disquettes de Network Software Installer d'Apple, chacune dans un dossier. MakeInstaller ne savait créer que des dossiers vides : deux scripts de Mamba, `make-installer.sh` et `add-nsi-folder.py`, remplissaient ces dossiers après coup avec les hfsutils, puis retouchaient le catalogue pour la disposition des icônes. Mamba n'employait donc pas `add_installer()`, pour trois raisons :

- MakeInstaller ne copiait pas le contenu d'une image disque dans un dossier, et une retouche du disque après MakeInstaller ne s'exprime pas en règle CMake, puisque deux règles ne peuvent pas écrire le même fichier ;
- `add_installer()` arrêtait la configuration lorsque InstallerScript ou MakeInstaller manquait, alors que la plupart de ceux qui construisent Mamba n'ont ni les outils ni les composants de l'installeur ;
- le module se trouvait dans une copie des sources de ce dépôt, que le projet devait désigner en plus des outils.

## Syntaxe

La syntaxe a été décidée avec l'utilisateur le 4 novembre 2026. Dans le kit, `source` désigne toujours un fichier de la machine de construction, cherché dans les dossiers `--sources` ; les autres clés de `disk` décrivent le disque de distribution. La clé `folder`, qui désignait le dossier des fichiers des paquets, prêtait à confusion avec `folders` ; elle devient `packages-folder`. Chaque entrée de `folders` devient un objet :

```yaml
disk:
  packages-folder: Installer Files
  folders:
    - name: NSI 1.4.5 for System 6
      source: Network Software Installer 1.4.5.img
    - name: NSI 1.5.1 for System 7
      source: Network Software Installer 1.5.1.img
      renamed-files:
        - { from: Network Software Installer, name: NSI 1.5.1 Script }
    - name: Extras
```

Un dossier sans `source` reste vide. L'ancienne forme, une liste de noms, est refusée par le schéma : seul le kit de Mamba l'employait, et rien n'était publié.

## Lecture de l'image

MakeInstaller reconnaît le format au contenu du fichier, dans cet ordre :

| Format | Reconnu par | Volume lu |
| --- | --- | --- |
| MacBinary | en-tête valide, CRC compris | le fork de données, examiné à son tour |
| Disk Copy 4.2 | mot `$0100` à l'octet 82, et 84 octets d'en-tête plus les tailles des données (octet 64) et des étiquettes (octet 68) égaux à la taille du fichier | les octets de données |
| Image partitionnée | Driver Descriptor Map `ER` à l'octet 0 | la première partition `Apple_HFS` |
| Image HFS brute | signature `BD` à l'octet 1024 | le fichier entier |

Le volume est écrit dans un fichier temporaire, monté en lecture seule par libhfs, puis supprimé : le fichier de l'utilisateur n'est jamais ouvert en écriture. Tout autre fichier est refusé par le message « not an HFS disk image (raw, Disk Copy 4.2, partitioned, or one of these in MacBinary); an archive must be expanded first ». Le projet ne décode ni StuffIt, ni DiskDoubler, ni les images de Disk Copy 6.

## Copie

Les scripts des disquettes d'Apple désignent leurs sources par le nom de leur volume, par exemple « Network Software Installer:AppleTalk Files:AppleTalk ». Hors de la disquette, l'Installer les cherche dans un dossier de ce nom placé à côté de lui ([note 02](02-historique-versions-installer.md)). MakeInstaller copie donc :

- les fichiers de la racine du volume dans le dossier, sauf les fichiers Desktop du Finder (« Desktop », « Desktop DB », « Desktop DF ») ;
- les dossiers de la racine du volume, et tout ce qu'ils contiennent, dans un sous-dossier qui porte le nom du volume.

Un fichier de la racine qui porte le nom du volume, comme le script de NSI 1.5.1, prendrait le nom de ce sous-dossier : MakeInstaller le refuse avec le message « bears the volume's name, which the folder of its sources takes: give it another name with rename ». La clé `renamed-files` renomme un fichier de la racine : `from` est son nom sur le volume, `name` son nom dans le dossier, comme `name` désigne partout dans le kit le nom sur le disque. Seuls les fichiers de la racine peuvent être renommés : ce qui se trouve dans le sous-dossier est cherché par son chemin, par le script copié avec lui, et l'Installer trouve un script posé à côté de lui par son type, non par son nom. Sont refusés un `from` qu'aucun fichier de la racine ne porte (« names no file at the root of … »), un `from` qui désigne un dossier (« is a folder of …: what it holds is looked for by its path, by the script copied with it ») et un même `from` deux fois (« is renamed twice »). Deux noms identiques dans le dossier sont refusés comme deux fichiers de même nom sur le disque.

Les fichiers copiés gardent leurs forks, leur type, leur créateur, leurs dates et leurs informations du Finder, sauf `isOnDesk`. Les dossiers copiés gardent la position de leur icône et leur fenêtre. libhfs ne conserve pas la vue d'un dossier : chaque dossier s'ouvre par icône, comme les autres dossiers du disque.

## Disposition

Avec la clé `icons`, le premier niveau d'un dossier rempli depuis une image est rangé par trois : l'Installer, puis le script (type `kajr` ou `bbkr`), puis le Read Me, puis les autres fichiers dans l'ordre des noms, et le sous-dossier des sources en dernier. Le dossier s'ouvre dans une fenêtre à la taille de ses rangées ; le sous-dossier des sources s'ouvre comme s'ouvrait la racine du volume. Toute fenêtre que MakeInstaller dimensionne est remontée au besoin pour finir avant la ligne 338, dans les 342 lignes de l'écran d'un Macintosh Plus, sans dépasser la ligne 40 vers le haut. Les fenêtres reprises d'une disquette restent telles qu'Apple les a laissées, même plus hautes que cet écran.

Avec ces fichiers en plus, le catalogue peut dépasser son premier extent. La pose de la vue par icône suit maintenant les trois extents que donne le master directory block (Inside Macintosh: Files, 2-61 à 2-75).

## Fichier de dépendances et add_installer()

MakeInstaller reçoit l'option `--depfile`, comme InstallerScript : il y écrit le kit, l'Installer, le script, le driver d'un `.hda`, les sources, les documents et les images. `add_installer()` donne ce fichier à CMake pour chaque disque, qui est donc réécrit quand change un document ou une image ; avant, seul le changement du script, de l'Installer ou d'un outil le réécrivait.

`add_installer()` change sur trois points :

- sans InstallerScript ni MakeInstaller, il annonce « not found, no installer », ne crée pas de cible, et la configuration continue ; `MAKEINSTALLER_STRICT` en fait une erreur, comme pour l'absence d'`APPLE_INSTALLER` ;
- l'argument `DISKS` choisit les disques (`dsk`, `hda` ou les deux) ; sans lui, le `.dsk`, et le `.hda` avec `MAKEINSTALLER_DRIVER_FROM` ; `DISKS hda` sans image de driver est refusé ;
- la construction des outils copie le module à côté d'eux : un projet ajoute `MAKEINSTALLER_TOOLS` à `CMAKE_MODULE_PATH` et inclut `add_installer` avec `OPTIONAL`.

## Version du schéma

Le schéma passe dans `schema/v1/`, avec `$id` à son adresse brute sur GitHub et la version 1.0 dans son `$comment`, ce qu'avait prévu la case d'A8. Une version mineure ajoute une clé facultative ; une version majeure, qui resserre un motif ou retire, renomme ou rend obligatoire une clé, irait dans `schema/v2/`. CMake lit la version dans le schéma, et InstallerScript l'affiche dans son message d'usage : « Kits follow version 1.0 of the kit schema. »

## Clés renommées

Avant la publication, le schéma a été relu pour ses ambiguïtés, et l'utilisateur a retenu le 4 novembre 2026 les huit renommages suivants, avec `renamed-files`. Ils entrent dans la version 1.0 ; les notes antérieures gardent les noms de leurs essais.

| Ancienne clé | Clé | Raison |
| --- | --- | --- |
| `resources[].version` | `version-at` | la valeur est l'endroit où se lit la version, alors que `version` est ailleurs un numéro |
| `packages[].description`, `bundles[].description` | `easy-install-text` | c'est la ligne de l'installation standard ; `about.text` décrit le paquet |
| `easy-install` | `easy-install-bundle` | la valeur est le nom d'un ensemble |
| `requires[].version` | `min-version` | une version minimale, comme `min-system` |
| `requires[].before-system` | `when-system-before` | une condition sur le System de la cible, non un ordre d'installation |
| `path` (fichiers, exigences, exclusions, suppressions) | `subfolder` | des dossiers relatifs au `folder` de l'entrée, non un chemin complet |
| `resources[].by-name` | `replace-by-name` | dit ce que fait le nom |
| `about.memory` | `memory-kb` | l'unité dans le nom |
| `folder: application`, `folder: fonts` | retirées | valeurs acceptées par le schéma et refusées par InstallerScript ; elles reviendront en version mineure |

Le kit de Mamba, écrit dans l'ancienne syntaxe et dans la nouvelle, donne un script identique à l'octet près : InstallerScript de la révision `71070f8` sur l'ancien kit, InstallerScript de cette révision sur le nouveau. Leurs sources Rez ne diffèrent que par le chemin du kit et par le commentaire d'en-tête, qui nomme `easy-install-bundle` et `easy-install-text`.

## Essais

Les commandes sont `cmake --build build` puis `ctest --test-dir build --output-on-failure`, dans ce dépôt ; résultat : 5 tests sur 5.

- `tests/check-disk.py` écrit avec MakeInstaller le disque d'un autre installeur, « Other Installer », dont le script porte le nom du volume, puis y ajoute un fichier Desktop. Ce volume, en image brute, en Disk Copy 4.2, en MacBinary et en image partitionnée, remplit un dossier « Copy » renommant le script. Pour les quatre formats : les fichiers de la racine sont dans le dossier, le script renommé, le fichier Desktop absent, les dossiers sous « Copy:Other Installer » ; l'Installer, le script et le Read Me occupent la première rangée et le sous-dossier la deuxième ; un fichier plus profond garde son drapeau `hasBeenInited` et sa position ; la fenêtre du dossier tient en deux rangées ; tout dossier s'ouvre par icône ; le fichier de dépendances nomme l'image, l'Installer et la source. Sont refusés : le script laissé sous le nom du volume, un `renamed-files` sans fichier, un `renamed-files` qui désigne un dossier, un même fichier renommé deux fois, un fichier MacBinary qui n'est pas une image.
- `tests/check-cmake.py` vérifie `DISKS hda` refusé sans image de driver puis accepté avec elle, le seul `.hda` écrit, les deux disques sans `DISKS`, le fichier de dépendances d'un disque, la configuration sans les outils (aucune cible, rien d'écrit), son échec en mode strict, et le module inclus depuis le dossier des outils.
- Le test des disques comparait octet par octet le volume d'un `.hda` et celui d'un `.dsk` écrits l'un après l'autre. Il échouait quand les deux écritures tombaient dans deux secondes différentes, à cause des dates du volume. Il compare maintenant la carte, la signature et la taille, et la relecture des fichiers par hfsutils.

**Kit de Mamba.** Le kit de Mamba prend la nouvelle syntaxe, et son `CMakeLists.txt` appelle `add_installer(MambaInstaller … SIZE 4M DISKS hda …)` à la place des deux scripts. `cmake --build build/retro68` écrit `MambaInstaller.hda` : « "Mamba Installer", 243 files, 4096K volume ». Comparé au disque que `make-installer.sh` avait écrit le 3 novembre 2026, essayé sous Snow et vérifié par l'utilisateur :

| Point | Résultat |
| --- | --- |
| Chemins des fichiers et dossiers | identiques, 243 fichiers |
| Forks, type, créateur, tailles et dates (copies MacBinary par hfsutils) | identiques, sauf Mamba et le script, reconstruits depuis une révision plus récente |
| Positions, drapeaux et fenêtres au premier niveau de chaque dossier, fenêtre de la racine | identiques |
| Fichiers et dossiers plus profonds des disquettes | positions et fenêtres d'Apple gardées ; les hfsutils les perdaient |

Ce disque n'a pas été relancé sous émulation : l'Installer d'Apple lit les chemins, les forks, les types, les créateurs et les dates, qui n'ont pas changé.

**Construction sur l'hôte.** Le 3 novembre 2026 au soir, une mise à jour des Command Line Tools a fait pointer `MacOSX.sdk` sur le SDK 27.2. Le `c++` de Xcode ne lit pas ses fichiers `.tbd` et, faute de SDK reconnu, compile pour une version de macOS antérieure à 26.0, où valijson ne trouve pas `std::from_chars` pour les nombres réels. Le dossier de construction a été reconfiguré avec `-DCMAKE_OSX_SYSROOT=/Library/Developer/CommandLineTools/SDKs/MacOSX26.5.sdk -DCMAKE_OSX_DEPLOYMENT_TARGET=26.0` ; le projet n'a pas changé.

## Limites

- Les archives (`.sit`, `.sea`, `.dmg`) ne sont pas décompressées.
- La vue d'un dossier copié est remplacée par la vue par icône, faute d'accès au champ `frView` par libhfs avant l'écriture.
- Un dossier rempli depuis une image ne peut pas recevoir en plus des documents ; la clé pourra s'ajouter en version mineure.
- Le disque de Mamba écrit par CMake n'a été vérifié que par comparaison avec le disque essayé sous Snow.

## Révisions

| Date | Révision |
| --- | --- |
| 4 novembre 2026 | Rédaction. |
| 4 novembre 2026 | Clé `renamed-files` à la place de `rename` ; huit clés renommées et deux valeurs de `folder` retirées avant la publication. |
