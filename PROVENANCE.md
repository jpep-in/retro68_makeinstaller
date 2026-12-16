# Registre de provenance

Le code et la documentation d’origine du projet sont sous [GNU GPL version 3 ou ultérieure](LICENSE) (`GPL-3.0-or-later`). Ce registre distingue les fichiers du dépôt, les éléments visibles dans les captures et les outils ou supports nécessaires pour reproduire les essais.

Les types Rez et le code du projet décrivent les faits nécessaires à l’interopérabilité avec l’Installer d’Apple. Ils reprennent les identifiants de ressources, la disposition des champs, les drapeaux, les clés des clauses et les valeurs observées dans les scripts. Les guides, gabarits et programmes d’Apple restent hors du dépôt. La note 01 recense les sources en [français](notes/01-references.md) et en [anglais](notes/en/01-references.md).

## Documentation et configuration

| Fichiers | Origine et contenu |
| --- | --- |
| [README.md](README.md) et [README.fr.md](README.fr.md) | Guide du projet en anglais et en français, illustré par les essais de Hello. |
| [PLAN.md](PLAN.md), [ROADMAP.md](ROADMAP.md) et ce registre | Décisions techniques, suivi des étapes et inventaire des sources par le projet. |
| [Notes en français](notes/README.md) | Études et comptes rendus du projet. Chaque note précise ses sources, ses mesures et ses limites. |
| [Notes en anglais](notes/en/README.md) | Traduction des 27 notes et adaptation de leur index par le projet, avec l’aide du modèle français-anglais d’Argos Translate exécuté localement. |
| [AGENTS.md](AGENTS.md), [CLAUDE.md](CLAUDE.md), [.gitignore](.gitignore) | Consignes et configuration du dépôt rédigées pour le projet. |
| [LICENSE](LICENSE) | Texte de la GNU GPL version 3 de la Free Software Foundation, Inc. |

## Captures d’écran

Les [captures](notes/captures/) documentent les essais du projet sous Snow et, pour Mac OS 8.1, sous QEMU `q800` ([note 17](notes/17-dossiers-speciaux-et-system-7.md)). Le numéro de chaque fichier renvoie à la note qui décrit l’essai. Les deux langues partagent les mêmes images.

Les README montrent le même kit Hello sous System 6.0.8, avec l’Installer 4.0.3 [français](notes/captures/15-hello-installer-fr.png) ou [américain](notes/captures/15-hello-installer-en.png). La note 15 décrit les deux exécutions en [français](notes/15-add-installer-et-exemple.md) et en [anglais](notes/en/15-add-installer.md).

Les captures sont conservées dans le dépôt pour illustrer les essais. Les interfaces représentées appartiennent à leurs éditeurs respectifs.

## Prototypes

| Fichier | Sources consultées | Repris | Licence |
| --- | --- | --- | --- |
| [prototypes/installer-script.py](prototypes/installer-script.py) | « Installer 3.4 Scripting Guide », `InstallerTypes.r` 3.3 et 4.0.3, « Installer 4.0.3 Technical Guide » ; octets des scripts du corpus | faits du format : disposition de chaque ressource, noms et bits des drapeaux, clés et noms des clauses 1 à 27 ; aucune ligne des gabarits Rez | GPL-3.0-or-later |
| [prototypes/macbinary.py](prototypes/macbinary.py) | spécification MacBinary II (1987, publique) | disposition de l'en-tête, CRC CCITT | GPL-3.0-or-later |
| [prototypes/dcmp2.py](prototypes/dcmp2.py) | observation des ressources compressées du corpus (aucune source d'Apple, [note 05](notes/05-ressources-compressees-et-tomes.md)) | aucune donnée d'Apple stockée : la table par défaut est lue dans le System de l'utilisateur | GPL-3.0-or-later |
| [prototypes/dcmp3-qemu.py](prototypes/dcmp3-qemu.py) | désassemblage du `dcmp` 3 de System 7.5 | convention d'appel déduite ; le code d'Apple est lu dans le fichier de l'utilisateur et exécuté tel quel, jamais stocké | GPL-3.0-or-later |
| [prototypes/discmaster-fetch.py](prototypes/discmaster-fetch.py) | pages de discmaster.textfiles.com | — | GPL-3.0-or-later |
| [prototypes/install-test/mkkit.py](prototypes/install-test/mkkit.py), [mkkit4.py](prototypes/install-test/mkkit4.py), [mkkit-a2.py](prototypes/install-test/mkkit-a2.py), [mkkit-yaml.py](prototypes/install-test/mkkit-yaml.py) | le codec ; script de System 7.5 du corpus | combinaisons de drapeaux observées chez Apple (`$E093`, `$C003`) ; type de code `infn` des exemples du SDK 4.0.3 | GPL-3.0-or-later |
| [prototypes/install-test/version-functions.c](prototypes/install-test/version-functions.c) | « Installer 4.0.3 Technical Guide » (interfaces des fonctions de version et de règle) ; exemples « File Compare by Procedure » et « Install PowerMac » du SDK, lus seulement | convention d'appel C, disposition du bloc de paramètres d'une fonction de règle, redéclarée sous des noms propres ; aucune ligne des en-têtes ni des exemples | GPL-3.0-or-later |
| [prototypes/install-test/snow-install.sh](prototypes/install-test/snow-install.sh), [run-cases.sh](prototypes/install-test/run-cases.sh), [readtarget.py](prototypes/install-test/readtarget.py) | options de `snow-runner` ; Inside Macintosh (carte du fork de ressources) | — | GPL-3.0-or-later |
| [prototypes/install-test/mkkit-p2.py](prototypes/install-test/mkkit-p2.py) | Inside Macintosh I-109 (IDs des ressources possédées) ; carte du fork de ressources ; positions de version observées dans les ressources d'AppleTalk 58 et de Dayna ([note 16](notes/16-ressources-du-system.md)) | ressources de test écrites pour le projet ; le System et le Finder des cibles sont copiés de l'image de l'utilisateur à chaque construction, jamais stockés | GPL-3.0-or-later |
| [prototypes/install-test/mkkit-folders.py](prototypes/install-test/mkkit-folders.py) | « Installer 4.0.3 Technical Guide » (dossiers spéciaux, ordre de recherche des `fld#`) ; disposition de la ressource `fld#` observée dans les System de l'utilisateur ([note 17](notes/17-dossiers-speciaux-et-system-7.md)) | fichiers de test écrits pour le projet ; le System et le Finder des cibles sont copiés de l'image de l'utilisateur à chaque construction, jamais stockés | GPL-3.0-or-later |
| [prototypes/install-test/finder-install.sh](prototypes/install-test/finder-install.sh), [qemu-q800.py](prototypes/install-test/qemu-q800.py) | options de `snow-runner` ; protocole QMP et machine `q800` de QEMU | positions des boutons et des menus relevées sur les captures des essais | GPL-3.0-or-later |

## Outils, exemples et tests du projet

| Fichier | Sources consultées | Repris | Licence |
| --- | --- | --- | --- |
| [CMakeLists.txt](CMakeLists.txt), [common/error.h](common/error.h) | — | — | GPL-3.0-or-later |
| [common/macbinary.cpp](common/macbinary.cpp) et son en-tête | spécification MacBinary II (1987, publique) | disposition de l'en-tête, CRC | GPL-3.0-or-later |
| [common/macroman.cpp](common/macroman.cpp) et son en-tête | table de correspondance MacRoman–Unicode, tirée du codec `mac_roman` de Python | les 128 points de code de la moitié haute | GPL-3.0-or-later |
| [common/hfsvolume.cpp](common/hfsvolume.cpp) et son en-tête | interface `hfs.h` de libhfs, installée avec Retro68 ; `data.c` de libhfs, lu pour la conversion des dates | appels de l'interface publique ; aucune ligne de libhfs | GPL-3.0-or-later, lié à libhfs (GPL-2.0-or-later) |
| [tests/unit-tests.cpp](tests/unit-tests.cpp), [hfs-roundtrip.cpp](tests/hfs-roundtrip.cpp), [crosscheck-hfsutils.py](tests/crosscheck-hfsutils.py) | — | — | GPL-3.0-or-later |
| [schema/v1/macinstaller.schema.json](schema/v1/macinstaller.schema.json), [examples/sample/kit.yaml](examples/sample/kit.yaml) | JSON Schema draft-07 ; noms des dossiers spéciaux de l'Installer (Technical Guide 4.0.3) | faits du format seulement | GPL-3.0-or-later |
| [InstallerScript/kit.cpp](InstallerScript/kit.cpp), [kit.h](InstallerScript/kit.h), [main.cpp](InstallerScript/main.cpp), [kit-schema.cpp.in](InstallerScript/kit-schema.cpp.in) | documentation de yaml-cpp et de valijson | appels de leurs interfaces publiques | GPL-3.0-or-later, avec yaml-cpp (MIT) et valijson (BSD-2-Clause) |
| [RIncludes/InstallerScriptTypes.r](RIncludes/InstallerScriptTypes.r) | le codec ([prototypes/installer-script.py](prototypes/installer-script.py)), « Installer 3.4 Scripting Guide », « Installer 4.0.3 Technical Guide » ; grammaire du Rez de Retro68 | faits du format : disposition des ressources (dont `inra` format 1, `invc`, `inrf`), noms et bits des drapeaux, clés et noms des clauses ; écrit sans ouvrir les `InstallerTypes.r` d'Apple, aucune ligne de leurs gabarits | GPL-3.0-or-later |
| [InstallerScript/script.cpp](InstallerScript/script.cpp), [script.h](InstallerScript/script.h), [check.cpp](InstallerScript/check.cpp), [check.h](InstallerScript/check.h) | contrat de protection ([PLAN.md](PLAN.md), § 3) ; notes 08 à 10 et 16 ; préfixes `special-xxxx`, noms des PICT d'accueil (« Adding a Splash Screen ») commentaires de paquet `inpc` (ID des icônes, `TEXT`) et clause `reportVolError` du Technical Guide 4.0.3 ; disposition d'un fichier PICT (en-tête de 512 octets, cadre, opcode de version) ; Inside Macintosh I-109 | combinaisons de drapeaux observées chez Apple (`$E093`, `$C003` ; suppression d'une ressource par son nom avec une pièce source vide, scripts de System 7.5 et de Dayna) ; types des dossiers spéciaux ; formule des IDs des ressources possédées | GPL-3.0-or-later |
| [functions/resource-version.h](functions/resource-version.h), [resource-functions.c](functions/resource-functions.c) | « Installer 4.0.3 Technical Guide » (fonctions de version et de règle, `ReadTargetData`, fichier de ressources courant à l'appel d'un `invc`, « Installing Desk Accessories ») ; disposition de la `fld#` observée ([note 17](notes/17-dossiers-speciaux-et-system-7.md)) ; disposition d'une ressource `vers` (Inside Macintosh: Macintosh Toolbox Essentials) ; Inside Macintosh: Files (`PBGetFCBInfo`, `PBGetCatInfo`) ; en-têtes et glue de rappel du SDK 4.0.3 et exemple « Rsrc Compare by Procedure », lus seulement ; Inside Macintosh: Files (`PBHGetVInfo`, `PBHOpenRF`) et More Macintosh Toolbox (carte du fork) ; positions de version observées dans les ressources d'AppleTalk 58 et de Dayna ([note 16](notes/16-ressources-du-system.md)) | convention d'appel C ; sélecteurs 23, 25 et 34 du rappel de l'Installer ; disposition de son bloc (sélecteur, résultat, douze paramètres) et des blocs des fonctions de version et de règle, redéclarés sous des noms propres ; aucune ligne des en-têtes, de la glue ni des exemples | GPL-3.0-or-later |
| [InstallerScript/functions.cpp](InstallerScript/functions.cpp), [functions.h](InstallerScript/functions.h), [embed-code.cmake](InstallerScript/embed-code.cmake) | — | — | GPL-3.0-or-later |
| [common/resourcefork.cpp](common/resourcefork.cpp) et son en-tête | Inside Macintosh: More Macintosh Toolbox (carte du fork de ressources) | disposition de l'en-tête et de la carte | GPL-3.0-or-later |
| [tests/check-templates.py](tests/check-templates.py), [check-script.py](tests/check-script.py) | le codec | — | GPL-3.0-or-later |
| [InstallerScript/sources.cpp](InstallerScript/sources.cpp) et son en-tête | — | — | GPL-3.0-or-later |
| [MakeInstaller/main.cpp](MakeInstaller/main.cpp) | Inside Macintosh: Devices (Driver Descriptor Map, carte des partitions) ; `scripts/partition-image.py` et `installer/add-nsi-folder.py` du dépôt Mamba, du même auteur, pour la méthode ; drapeaux du Finder d'Inside Macintosh: Macintosh Toolbox Essentials ; Apple II File Type Note $E0/$0005 (image de Disk Copy 4.2) | disposition des blocs 0 et 1 et des champs de taille de la carte ; positions de l'en-tête de Disk Copy 4.2 (tailles aux octets 64 et 68, mot $0100 à l'octet 82, données à l'octet 84) ; aucun driver : il vient de l'image de l'utilisateur | GPL-3.0-or-later |
| [tests/check-disk.py](tests/check-disk.py) | spécification MacBinary II ; carte des partitions | — | GPL-3.0-or-later |
| [cmake/add_installer.cmake](cmake/add_installer.cmake), [tests/check-cmake.py](tests/check-cmake.py) | documentation de CMake ; `add_application.cmake` de Retro68, lu pour la forme d'une fonction de toolchain | — | GPL-3.0-or-later |
| [examples/hello](examples/hello/) | Inside Macintosh: Macintosh Toolbox Essentials (initialisation de la Toolbox, fenêtres, événements) ; `Multiverse.r` de Retro68 pour le type `vers` | — | GPL-3.0-or-later |

## Outils et données employés, non inclus

| Élément | Origine | Licence | Emploi |
| --- | --- | --- | --- |
| Retro68, dont `Rez`, GCC 12.2.0 m68k et les en-têtes | Toolchain construite localement | GPL-3.0-or-later pour le code propre à Retro68, licences par composant selon son README | Compilation des scripts, des applications et du code 68000 |
| hfsutils et `libhfs` | Distribution de Retro68 | GPL-2.0-or-later | Création et vérification des volumes HFS |
| `snow-runner` et `scripts/partition-image.py` | Dépôt Mamba du même auteur | GPL-3.0-or-later | Pilotage des essais et préparation des images |
| Snow 1.5.0 et 1.6.0 | Émulateur intégré à `snow-runner` | MIT | Émulation du Macintosh |
| QEMU (`qemu-system-m68k`) | Installation locale | GNU GPL v2 pour l’émulateur | Étude de `dcmp` 3 et essais sous Mac OS 8.1 |
| yaml-cpp 0.9.0 et valijson 1.1.3 | Homebrew | MIT pour yaml-cpp, BSD-2-Clause pour valijson | Lecture et validation des kits |
| Installer, scripts, Systems, pilotes et ROM | Supports fournis localement par l’utilisateur | Licences de leurs titulaires respectifs | Études et essais sur des copies locales |

## Révisions

| Date | Révision |
| --- | --- |
| 31 octobre 2026 | Rédaction (étape A0). En-têtes SPDX ajoutés à `mkkit.py`, `readtarget.py` et `run-cases.sh`. |
| 31 octobre 2026 | Documents d'étude retirés du dépôt ; sources et liens dans la note 01 ; plan unique. |
| 31 octobre 2026 | Outils C++ de l'étape A3, consignes des agents. |
| 31 octobre 2026 | Schéma des kits, lecture et validation (A4, première partie). |
| 31 octobre 2026 | Types Rez, génération du script, lecteur de fork de ressources et leurs tests (A4, deuxième partie). |
| 31 octobre 2026 | Contrôles du script compilé (A4, troisième partie). |
| 31 octobre 2026 | MakeInstaller, liste partagée des sources et leur test (A5). |
| 1er novembre 2026 | Fonction CMake, exemple `hello` et leur test (A6). |
| 1er novembre 2026 | Profil P2 : fonctions 68000, ressources du kit, types `inra`, `invc` et `inrf`, constructeur des cas sous Snow (A7, première partie). |
| 1er novembre 2026 | Essais sous System 7 et Mac OS 8.1 : constructeur des cas de dossiers spéciaux, lanceur depuis le Finder de System 7, pilote de QEMU `q800` (note 17). |
| 1er novembre 2026 | Écran d'accueil : lecture des fichiers PICT et contrôle des PICT d'accueil (note 19). |
| 1er novembre 2026 | Fiche d'un paquet : type `inpc` dans les types Rez, écriture et contrôle de l'`inpc`, de sa `TEXT` et des icônes (note 20). |
| 1er novembre 2026 | System minimal : règles de `min-system`, chemin des `intf` lu par le contrôle (note 21). |
| 2 novembre 2026 | Accessoires de bureau : fonctions `deskAccessoryVersion` et `checkDeskAccessory`, lecture d'une version en texte, deux paquets par accessoire et leur contrôle (note 23). |
| 2 novembre 2026 | Ensembles de paquets : clés `bundles` et `easy-install`, règle 2 révisée dans le contrôle (note 24). |
| 2 novembre 2026 | Conditions sur la cible : clés `requires` et `unless-present`, règle 4 assouplie (note 25). |
| 4 novembre 2026 | Dossier rempli depuis une image disque, `--depfile` de MakeInstaller, `add_installer()` facultatif, schéma dans `schema/v1/` (note 27). |
| 16 décembre 2026 | Traduction anglaise des notes et liens entre les deux langues. |
| 17 décembre 2026 | Inventaire des documents, licences des outils externes et provenance des captures de Hello. |
