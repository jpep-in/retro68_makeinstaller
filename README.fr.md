# retro68_makeinstaller

[English](README.md)

[Retro68](https://github.com/autc04/Retro68) permet de construire des applications pour Macintosh classique. Avec ce projet, vous décrivez leur installation dans un kit YAML pour System 6, System 7 et les versions ultérieures.

`InstallerScript` génère le script de l’Installer d’Apple. `MakeInstaller` assemble l’Installer, le script et les fichiers dans une image disque. La fonction CMake `add_installer()` intègre ces deux étapes à la construction du projet.

![Installation standard de Hello 1.0 avec l’Installer français sur un Macintosh Plus](notes/captures/15-hello-installer-fr.png)

[L’exemple Hello](examples/hello/) dans l’Installer 4.0.3 français sous System 6.0.8, en émulation avec Snow. [Déroulement de l’essai](notes/15-add-installer-et-exemple.md).

[Guide du développeur](#guide-du-développeur) · [Notes techniques](notes/README.md) · [Feuille de route](ROADMAP.md) · [Plan technique](PLAN.md)

## Contenu du dépôt

| Dossier | Contenu |
| --- | --- |
| [notes](notes/README.md) | études et essais déjà menés, avec leur méthode et leurs limites ; sources et liens dans la [note 01](notes/01-references.md) |
| [common](common/), [tests](tests/) | couche commune des outils en C++17 (MacBinary II, MacRoman, volumes HFS par libhfs) et ses tests |
| [InstallerScript](InstallerScript/), [schema](schema/) | kits en YAML : lecture, validation par leur JSON Schema, script de l'Installer écrit en Rez puis compilé |
| [RIncludes](RIncludes/) | types Rez des ressources de script, vérifiés sur les octets des scripts d'Apple |
| [functions](functions/) | code 68000 des scripts, compilé par Retro68 à la construction et intégré à InstallerScript : lecture de la version d'une ressource du System ou d'un accessoire de bureau |
| [MakeInstaller](MakeInstaller/) | disque de distribution d'un kit : Installer, script et fichiers sur un volume HFS, en `.dsk` ou en image partitionnée `.hda` |
| [cmake](cmake/), [examples](examples/) | fonction CMake `add_installer()` pour les projets Retro68 ; `hello`, une application et son kit, de la construction à l'installation ; `sample`, un kit qui montre les clés du schéma |
| [prototypes](prototypes/) | outils Python d'étude : codec des scripts, MacBinary, décompression `dcmp` 2 et 3, téléchargement depuis discmaster, banc d'installation sous Snow (`install-test/`, avec des fonctions `invc` et de règle en C pour Retro68) |

## Guide du développeur

Ce guide décrit la production d'un installeur pour les fichiers d'un projet Retro68. Chaque section renvoie à la note qui établit le comportement décrit.

### Prérequis

La construction des outils demande une toolchain Retro68 installée, qui fournit `Rez`, `libhfs` et le compilateur `m68k-apple-macos-gcc` des fonctions 68000 des scripts. Elle demande aussi les bibliothèques yaml-cpp et valijson, qui lisent et valident les kits, et Python 3 pour les tests. Le dépôt ne contient pas l'Installer d'Apple : le développeur fournit l'Installer 4.0.3 en MacBinary. Une image `.hda`, pour un BlueSCSI ou pour Snow, demande en outre une image partitionnée dont MakeInstaller reprend le driver SCSI.

```bash
brew install yaml-cpp valijson
cmake -S . -B build -DRETRO68_TOOLCHAIN=<toolchain Retro68>
cmake --build build && ctest --test-dir build --output-on-failure
```

La construction place `InstallerScript` et `MakeInstaller` dans le dossier `build`.

### Description du kit

Un kit est un fichier YAML que valide le JSON Schema [schema/v1/macinstaller.schema.json](schema/v1/macinstaller.schema.json). InstallerScript valide chaque kit contre ce schéma avant d'écrire le script, et signale chaque erreur avec sa ligne et sa colonne. Le même schéma sert à l'éditeur : avec la ligne `# yaml-language-server: $schema=…` en tête du kit, CLion et Visual Studio Code (avec l'extension YAML de Red Hat) complètent les clés, affichent leur description au survol et soulignent les valeurs invalides pendant la saisie ([note 12](notes/12-kit-yaml-et-schema.md)).

Le schéma est versionné, et les outils indiquent la version qu'ils suivent (`InstallerScript` sans argument). Le dossier `schema/v1/` contient la version 1.x. Une version mineure ajoute une clé facultative, et tout kit écrit pour la version 1 reste valide ; une version majeure, qui resserre un motif ou retire, renomme ou rend obligatoire une clé, va dans `schema/v2/`, à côté de `v1`. Un kit hors de ce dépôt désigne le schéma par son adresse :

```yaml
# yaml-language-server: $schema=https://raw.githubusercontent.com/jpep-in/retro68_makeinstaller/main/schema/v1/macinstaller.schema.json
```

Le kit de [examples/hello](examples/hello/kit.yaml) installe une application dans un dossier à la racine du disque cible :

```yaml
# yaml-language-server: $schema=../../schema/v1/macinstaller.schema.json
name: Hello Kit
packages:
  - name: Hello
    easy-install-text: Hello 1.0, an application built with Retro68.
    files:
      - { name: Hello, source: Hello.bin, folder: target-disk, subfolder: Hello Folder }
```

La clé `name` donne le nom du disque de distribution, sur lequel le script cherche ses sources. Le kit [examples/sample](examples/sample/kit.yaml) montre l'ensemble des clés.

### Paquets et fichiers

Chaque paquet correspond à une case de l'installation personnalisée. Il porte un nom, la ligne qu'il affiche dans l'installation standard, la liste des fichiers qu'il copie et, s'il y a lieu, des ressources à placer dans le System, des fichiers à supprimer et une fiche. Un fichier est décrit par son nom sur la cible, sa source en MacBinary, son dossier de destination et, au besoin, des sous-dossiers de ce dossier, séparés par des deux-points :

```yaml
packages:
  - name: Tools
    easy-install-text: My Tools 1.2
    restart: true                       # redémarrage demandé après l'installation
    files:
      - { name: My Tools, source: MyTools.bin, folder: control-panels }
      - { name: Tools Help, source: Help.bin, folder: target-disk, subfolder: My Tools:Help }
    remove:                             # supprimés quand le paquet s'installe
      - { name: My Tools (old), folder: control-panels }
```

Les dossiers de destination sont `target-disk`, la racine de la cible, `system-folder`, `extensions`, `control-panels`, `preferences`, `apple-menu-items` et `startup-items`. L'Installer range chaque fichier dans le dossier spécial du System de la cible, sous le nom que lui donne la langue de ce System. Sous System 6, tous ces dossiers désignent le System Folder ([note 17](notes/17-dossiers-speciaux-et-system-7.md)). Dans toutes les clés du kit, `folder` désigne un dossier du disque cible ; `subfolder` lui est toujours relatif.

La clé `remove` supprime des fichiers lorsque le paquet s'installe, par exemple une ancienne version enregistrée sous un autre nom. La clé `restart` demande un redémarrage après l'installation, lorsque le paquet modifie le System Folder actif.

### Ressources du System

Un paquet peut placer des ressources dans le System de la cible. Chaque ressource est décrite par son type, son ID, son nom, sa source et l'emplacement de sa version :

```yaml
packages:
  - name: My Driver
    resources:
      - type: DRVR
        id: 62
        name: .ENET0
        source: MyDriver.bin
        version-at: after-driver-name   # la version suit le nom du driver
        replace-by-name: true           # remplace le .ENET0 installé, quel que soit son ID
```

La clé `version-at` indique où la ressource porte sa version : `after-driver-name` la lit après le nom d'un `DRVR`, `in-header` dans l'en-tête d'une ressource de code au format d'AppleTalk. Avec `replace-by-name`, l'installation remplace la ressource de même nom, quel que soit son ID ([note 16](notes/16-ressources-du-system.md)).

### Accessoires de bureau

InstallerScript reconnaît un accessoire de bureau dans un fichier destiné à `apple-menu-items` qui contient un `DRVR` dont le nom commence par un octet nul :

```yaml
packages:
  - name: Clock DA
    files:
      - { name: Clock, source: Clock DA.bin, folder: apple-menu-items }
```

L'Installer place alors l'accessoire dans le System avant System 7, avec les ressources qu'il possède, et dans le dossier Apple Menu Items à partir de System 7. Un accessoire doit être seul dans son paquet ([note 23](notes/23-accessoires-de-bureau.md)).

### Protection des composants existants

L'installeur ne remplace jamais un composant plus récent que celui du kit. Cette règle est le contrat de la section 3 de [PLAN.md](PLAN.md), vérifié dans la [note 10](notes/10-contrat-a0-meme-version-et-sans-vers.md). Un fichier déjà présent sur la cible n'est remplacé que si sa ressource `vers` 1 est plus ancienne que celle de la source ; un fichier plus récent, ou dépourvu de `vers`, reste en place. La même règle s'applique aux ressources du System, sur la version lue à l'emplacement que donne la clé `version-at`. Une source dépourvue de `vers` 1 ne s'installe que là où elle manque, et InstallerScript le signale par un avertissement. Chaque fichier livré doit donc porter une ressource `vers` 1, et sa version doit avancer à chaque publication.

### Installation standard et installation personnalisée

L'installation standard affiche une ligne par paquet installé : son `easy-install-text`, ou son nom si le kit n'en donne pas. Un texte vide n'ajoute aucune ligne ; il convient à un paquet que la ligne d'un autre paquet couvre déjà. La fenêtre affiche environ six lignes ; au-delà, l'Installer termine la liste par « and other software. ». Les ensembles (`bundles`) regroupent des paquets sous un nom et apparaissent en tête de l'installation personnalisée, et la clé `easy-install-bundle` désigne l'ensemble que l'installation standard installe ; l'`easy-install-text` d'un ensemble ouvre la fenêtre :

```yaml
easy-install-bundle: Everything
packages:
  - { name: My App, easy-install-text: "• My App version 1.0", files: [...] }
  - { name: My Driver, easy-install-text: "• My Driver version 2.1", resources: [...] }
  - { name: Driver Shell, easy-install-text: "", resources: [...] }    # aucune ligne
bundles:
  - name: Everything
    easy-install-text: Click Install to place  # ouvre la liste de l'installation standard
    packages: [My App, My Driver, Driver Shell]
```

Les scripts d'Apple ouvrent la liste par la phrase « Click Install to place », suivie d'une puce par élément ; l'exemple reprend cette présentation ([note 24](notes/24-ensembles-de-paquets.md)).

### Fiche d'un paquet

La clé `about` crée la fiche que le bouton « i » ouvre dans l'installation personnalisée :

```yaml
packages:
  - name: My App
    about:
      text: |
        My App shows the time. Open it from the Apple menu.
      version: "1.0"             # sinon, la version du premier fichier installé
      date: 2026-11-01
      memory-kb: 64
      icon: { source: MyApp.bin, id: 128 }   # l'icône du fichier, en couleur s'il en a une
```

La fiche affiche le texte du kit, ainsi que la version, la date, la mémoire et l'icône si le kit les donne. Sans version dans le kit, elle affiche celle du premier fichier que le paquet installe. La clé `icon` reprend l'`ICN#`, l'`icl4` et l'`icl8` du fichier source ([note 20](notes/20-fiche-d-un-paquet.md), [note 26](notes/26-disque-range-et-messages.md)).

### Conditions sur le disque cible

La clé `min-system` fixe la version la plus ancienne du System acceptée. Sur une cible plus ancienne, l'Installer affiche un message et grise le bouton Install ([note 21](notes/21-version-minimale-du-system.md)) :

```yaml
min-system: "6.0.7"
```

La clé `requires` exige la présence d'un fichier, à la version `min-version` ou plus récente, avant toute installation. Son `message` indique à l'utilisateur le composant à installer d'abord, et la clé `when-system-before` limite l'exigence aux Systems antérieurs à une version. Dans ce message, l'Installer remplace `^0` par le nom du disque cible ; il ne le fait pas dans les lignes de l'installation standard :

```yaml
requires:
  - name: AppleTalk
    folder: system-folder
    min-version: "58.0"
    when-system-before: "7.0"           # vérifié seulement sous System 6
    message: "The selected disk named '^0' needs AppleTalk 58 first."
```

La clé `unless-present` écarte un paquet lorsqu'un fichier est présent sur la cible, par exemple un composant qu'un autre composant remplace. La clé `label` donne le nom sous lequel le message désigne ce fichier ([note 25](notes/25-conditions-sur-la-cible.md)) :

```yaml
packages:
  - name: MacTCP
    unless-present:
      - { name: Open Transport Library, folder: extensions, label: Open Transport }
```

InstallerScript n'écrit qu'un message par motif d'exclusion, après les lignes des paquets, et il écarte sans message un paquet déjà installé.

### Écran d'accueil

La clé `splash` déclare l'écran que l'Installer affiche à son ouverture :

```yaml
splash:
  black-and-white: Splash.pict          # au plus 433 × 220 pixels
  color: Splash colour.pict             # sur les écrans de 16 couleurs ou plus
```

L'image noir et blanc est une PICT précédée de l'en-tête de 512 octets qu'écrivent les logiciels de dessin et ImageMagick. L'image en couleur, facultative, la remplace sur les écrans de 16 couleurs ou plus ; les couleurs de la palette système y donnent le meilleur résultat. Tout texte doit être dessiné dans l'image ([note 19](notes/19-ecran-d-accueil.md)).

### Disque de distribution

MakeInstaller écrit un volume HFS qui porte le nom du kit et contient l'Installer, le script et les sources. Il produit une image `.dsk`, ou une image `.hda` partitionnée lorsque l'option `--driver-from` lui fournit un driver, puis il relit le volume avant de le publier ([note 14](notes/14-disque-de-distribution.md)). La clé `disk` organise ce volume ([note 26](notes/26-disque-range-et-messages.md), [note 27](notes/27-dossier-rempli-depuis-une-image.md)) :

```yaml
disk:
  packages-folder: Installer Files           # dossier des fichiers des paquets
  documents: [{ name: Read Me, source: Read Me.txt }]
  folders:
    - name: Extras                            # un dossier vide
    - name: NSI 1.4.5 for System 6            # rempli depuis une image disque
      source: Network Software Installer 1.4.5.img
    - name: NSI 1.5.1 for System 7
      source: Network Software Installer 1.5.1.img
      renamed-files:
        - { from: Network Software Installer, name: NSI 1.5.1 Script }
  icons:                                      # rangées d'icônes de la fenêtre du disque
    - [Installer, Hello Kit Script, Read Me]
    - [NSI 1.4.5 for System 6, NSI 1.5.1 for System 7, Installer Files]
    - [Extras]
```

Dans le kit, `source` désigne toujours un fichier de la machine de construction, cherché dans les dossiers `--sources` ; les autres clés de `disk` décrivent le disque de distribution, sur lequel l'Installer trouve ses fichiers au moment de l'installation. La clé `packages-folder` place les fichiers des paquets dans un dossier de la racine, où le script les cherche. Un document `.txt` en UTF-8 devient un document TeachText en MacRoman ; un autre document est lu en MacBinary.

Un dossier de la clé `folders` est vide, ou contient le volume d'une image disque : image HFS brute (`.img`, `.dsk`), image Disk Copy 4.2, image partitionnée (`.hda`, sa première partition HFS), ou l'une d'elles en MacBinary. MakeInstaller reconnaît le format au contenu du fichier, non à son extension, et refuse une archive, qu'il faut d'abord décompresser. Les fichiers de la racine du volume vont dans le dossier, sans les fichiers Desktop du Finder, et les dossiers du volume vont dans un sous-dossier qui porte le nom du volume. Un autre installeur fonctionne ainsi depuis le dossier : l'Installer d'Apple cherche ses sources sur un disque de ce nom, ou dans un dossier de ce nom à côté de lui. Un fichier qui porte le nom du volume, comme le script de Network Software Installer 1.5.1, prendrait le nom de ce sous-dossier. La clé `renamed-files` donne un autre nom à un fichier de la racine du volume : `from` est son nom sur le volume, `name` son nom dans le dossier, comme `name` désigne partout dans le kit le nom sur le disque. Seuls ces fichiers peuvent être renommés : ce qui se trouve dans le sous-dossier est cherché par son chemin, par le script copié avec lui. Les fichiers copiés gardent leurs dates et leurs informations du Finder, que vérifie un script.

La clé `icons` range les icônes de la racine, de haut en bas et de gauche à droite, et chaque élément de la racine doit y figurer. Ces noms sont ceux du disque : l'Installer garde le nom de son en-tête MacBinary, « Installer » pour celui d'Apple, quel que soit le nom du fichier passé à `--installer`, et le script prend le nom de son fichier sans l'extension `.bin`. Les fenêtres s'ouvrent par icône, à la taille de leurs rangées. Les fichiers des paquets sont rangés par trois dans leur dossier ; dans un dossier rempli depuis une image, l'Installer, le script et le Read Me viennent en premier, et le sous-dossier des sources en dernier.

### Construction en ligne de commande

```bash
build/InstallerScript kit.yaml -o "Hello Kit Script.bin" --sources <dossier des sources>
build/InstallerScript --check "Hello Kit Script.bin"
build/MakeInstaller kit.yaml --installer "Installer 4.0.3.bin" --script "Hello Kit Script.bin" \
    -o "Hello Kit.dsk" --sources <dossier des sources> [--size 800K] [--depfile <fichier>]
build/MakeInstaller ... -o "Hello Kit.hda" --driver-from <image partitionnée>
```

Les deux outils cherchent les sources relatives dans chaque dossier `--sources`, dans l'ordre, et à défaut à côté du kit. InstallerScript écrit le source Rez du script à côté du script, ou à l'emplacement que donne `--rez`. L'option `--check` contrôle un script existant selon les règles de la [note 13](notes/13-generation-du-script.md). Sans `--size`, MakeInstaller donne au volume la plus petite taille qui contient les fichiers, avec un minimum de 800 Ko.

InstallerScript se termine avec le code 0 en cas de succès, 1 si Rez échoue, 2 si le script ne respecte pas ses règles et 3 si une entrée est invalide. MakeInstaller se termine avec le code 0 en cas de succès, 2 si le script ne correspond plus au kit ou à ses sources et 3 si une entrée est invalide.

### Intégration à CMake

La fonction `add_installer()` relie InstallerScript et MakeInstaller à la construction d'un projet Retro68 :

```cmake
list(APPEND CMAKE_MODULE_PATH <retro68_makeinstaller>/cmake)
include(add_installer)
add_application(Hello hello.c hello.r CREATOR MIex)
add_installer(HelloKit KIT kit.yaml SCRIPT "Hello Kit Script.bin" DEPENDS Hello_APPL)
```

Le chemin de l'Installer d'Apple, comme celui des outils, est une variable du cache de CMake, propre au poste et jamais au projet. La configuration suivante construit l'exemple Hello avec les deux disques :

```bash
cmake -S examples/hello -B build-hello \
    -DCMAKE_TOOLCHAIN_FILE=<toolchain Retro68>/m68k-apple-macos/cmake/retro68.toolchain.cmake \
    -DMAKEINSTALLER_TOOLS=$PWD/build \
    -DAPPLE_INSTALLER="$HOME/Mac/Installer 4.0.3.bin" \
    -DMAKEINSTALLER_DRIVER_FROM="$HOME/Mac/boot608.hda"
cmake --build build-hello
```

La cible `HelloKit_INSTALLER` écrit alors le script, puis `HelloKit.dsk` et `HelloKit.hda`, dans le dossier de construction. L'argument `DISKS` choisit les disques, par exemple `DISKS hda` pour la seule image partitionnée. Chaque produit est réécrit quand change un fichier dont il est issu : le kit, une source, un document ou une image du disque, l'Installer ou un outil. Sans `APPLE_INSTALLER`, la cible n'écrit que le script ; sans InstallerScript ni MakeInstaller, il n'y a pas de cible, et la configuration continue. L'option `MAKEINSTALLER_STRICT` fait de ces deux cas des erreurs de configuration ([note 15](notes/15-add-installer-et-exemple.md), [note 27](notes/27-dossier-rempli-depuis-une-image.md)).

Le dossier de construction des outils contient une copie du module. Un projet dont l'installeur est facultatif, parce que la plupart de ceux qui le construisent n'ont ni les outils ni les fichiers qu'il installe, l'inclut depuis ce dossier :

```cmake
list(APPEND CMAKE_MODULE_PATH "${MAKEINSTALLER_TOOLS}")
include(add_installer OPTIONAL RESULT_VARIABLE have_add_installer)
if(have_add_installer)
    add_installer(MyKit KIT installer/kit.yaml SIZE 4M DISKS hda DEPENDS MyApp_APPL)
endif()
```

### Vérification

Un installeur se vérifie en lançant l'Installer depuis le Finder, avec le disque de distribution attaché à côté du disque cible. Le banc de [prototypes/install-test](prototypes/install-test/) automatise cet essai sous Snow ; sa méthode est décrite dans les notes 07 à 10. Le disque cible ne doit être relu qu'après son démontage ou l'extinction du Macintosh, car ses dernières écritures peuvent rester dans le cache du volume. Lorsqu'un paquet dépend de la présence d'Open Transport, l'essai porte aussi sur une cible qui en est munie.

## Licence

Le code et la documentation du projet sont publiés sous [GNU GPL version 3 ou ultérieure](LICENSE) (`GPL-3.0-or-later`).

Vous fournissez l’Installer d’Apple. Le [registre de provenance](PROVENANCE.md) précise l’origine des fichiers et des captures.
