# Plan de développement de MakeInstaller

Plan en vigueur, révisé le 16 décembre 2026. Les décisions prises sont signalées ; le reste est proposé et sera tranché par les essais indiqués.

## 1. Objet et périmètre

### 1.1 Objectif

Un projet Retro68 écrit dans son `CMakeLists.txt` ([§ 9](#9-fonction-cmake-add_installer), exemple complet dans [examples/hello](examples/hello/)) :

```cmake
include(add_installer)
add_application(MonApplication main.c CREATOR Mapp)
add_installer(MonKit KIT kit.yaml DEPENDS MonApplication_APPL)
```

où `kit.yaml` décrit ce qu'on installe, avec la complétion de l'éditeur grâce au schéma du projet ([§ 7.1](#71-entrées)) :

```yaml
# yaml-language-server: $schema=schema/v1/macinstaller.schema.json
name: Mon Kit
packages:
  - name: Mon Application
    files:
      - { name: Mon Application, source: MonApplication.bin, folder: target-disk, subfolder: Mon Application }
```

et obtient, avec l'Installer d'Apple donné une fois pour toutes à la configuration (`APPLE_INSTALLER`), un volume HFS de distribution contenant l'Installer, le script et les fichiers. On l'ouvre depuis un Macintosh qui a déjà un System, on lance l'Installer : il évalue les règles, propose une installation standard ou personnalisée et installe sans jamais remplacer une version plus récente.

### 1.2 Livrables visés

| Livrable | Contenu | Usage |
| --- | --- | --- |
| Volume HFS brut (`.dsk`) | Installer, script, fichiers | émulateurs, conversion vers d'autres supports |
| Image SCSI partitionnée (`.hda`) | le volume dans une carte de partitions avec driver | Snow, BlueSCSI ; le driver vient d'une image de l'utilisateur, jamais du dépôt |
| Disquette 800 Ko | le volume, si le contenu tient en 819 200 octets ; sinon erreur, jamais de changement de support implicite | Macintosh Plus réel |

Aucun livrable n'est un disque de démarrage : l'Installer s'ouvre depuis un System existant.

### 1.3 Profils

| Profil | Contenu | Statut |
| --- | --- | --- |
| **P1 · fichiers** | `infs`, `intf` (4.x), `infa`, `inpk`, `icmt`, `inrl`, `infr`, politique `invs` ; copie de fichiers à la racine, dans des dossiers ou des dossiers spéciaux, protection par version | premier objectif |
| **P2 · ressources du System** | `inra` format 1 avec ressources possédées, `invc` (code 68000 construit par Retro68) pour la version des ressources, suppression par nom, `forceRestart`, `typeCrNeedNotMatch` et `tgtRequired` | écrit et essayé sous Snow sur des ressources de test ([note 16](notes/16-ressources-du-system.md)) |
| **P3 · kit réseau** | pile réseau d'un Macintosh classique (driver Ethernet, EtherTalk, MacTCP), construite avec P1 et P2 ; premier cas réel : l'installeur complet de Mamba, produit qualifié à part | après P2 |
| Profil de compatibilité **3.4** | même sous-ensemble en format 3.4 (`bbkr`) pour l'Installer 3.4.3, avec ses limites de protection | conservé, non prioritaire |

Hors périmètre : polices (`inff`), boot blocks (`inbb`), action atoms (`inaa`) et user functions (`infn`) autres que les `invc` du profil P2, compression, tomes, installations sur plusieurs disquettes. Ce qui n'est pas qualifié est refusé par un message « hors profil », pas accepté en silence.

## 2. Termes

| Terme | Sens |
| --- | --- |
| **Installer** | Application d'Apple (type `APPL`, creator `bbkr` en 3.3/3.4, `kajr` en 4.x) qui exécute un script d'installation. Générique : la même application sert à tous les produits. |
| **Script d'installation** | Document (type et creator `bbkr` en 3.3/3.4, `kajr` en 4.x) dont le fork de ressources décrit l'installation. Il ne contient pas les fichiers à installer, seulement leurs descriptions. |
| **Easy Install / installation standard** | Mode où les règles du script choisissent les paquets et rédigent le texte affiché. |
| **Custom Install / installation personnalisée** | Mode où l'utilisateur choisit les paquets dans une liste (Maj-clic en 3.x, cases à cocher en 4.x). |
| **Paquet** (`inpk`) | Unité proposée à l'utilisateur : nom, taille, commentaire, liste de parties (sous-paquets et atomes). |
| **Atome** | Action élémentaire, invisible de l'utilisateur : fichier (`infa`), ressource (`inra`), famille de polices (`inff`), action (`inaa`), audit (`inat`), boot blocks (`inbb`). |
| **Spécification de fichier** (`infs`) | Type, creator, date et chemin d'un fichier source ou cible. Une source commence par le nom du disque ; une cible est relative au disque cible ou à un dossier spécial. |
| **Dossier spécial** | `special-macs` (System Folder), `special-extn`, `special-ctrl`, `special-pref`, `special-amnu`, `special-strt`, `special-prnt`, `special-font`. L'Installer 4.0.3 les trouve dans le System de la cible, sous les noms de sa ressource `fld#`, et les crée au besoin ; il les ramène tous au System Folder quand la cible porte System 6 ([note 17](notes/17-dossiers-speciaux-et-system-7.md)). |
| **Règle** (`inrl`) | Suite de clauses évaluées dans l'ordre ; la première fausse arrête la règle. Clauses `check…` (Gestalt, mémoire, fichier, ressource, version, volume), `add…` (paquets, texte, assertions), `report…`. |
| **Rule framework** (`infr`) | Ordre d'évaluation des règles, en ensembles `pickFirst` (s'arrête à la première règle vraie) ou `pickAll`. |
| **Assertion** | Fait nommé posé par une règle (`addAssertion`) et testé par d'autres (`checkAnyAssertion`…). |
| **Commentaire** (`icmt`) | Date, version, icône et texte affichés pour un paquet dans l'installation personnalisée. |
| **`indo`, `invs`** | Ordre des disques ; version minimale de l'Installer requise. |
| **Ressource `vers`** | Version d'un fichier : majeure (BCD), mineure et correctif (BCD), étape (`$20` développement, `$40` alpha, `$60` bêta, `$80` finale), numéro non final. Lue par `checkFileVersion`. |
| **ScriptCheck** | Outil MPW d'Apple qui contrôlait un script et remplissait ses tailles. |
| **MacBinary** | Conteneur d'un fichier Macintosh (deux forks, type, creator, drapeaux) en un seul fichier hôte. |
| **Fork** | Le fork de données et le fork de ressources d'un fichier Macintosh. |
| **Rez, RezLib** | Compilateur de ressources de Retro68 et la bibliothèque qui le contient. |
| **ResourceFiles** | Bibliothèque de Retro68 qui lit et écrit les conteneurs (MacBinary, AppleSingle, AppleDouble, fichiers natifs, `.dsk`). |
| **libhfs, hfsutils** | Bibliothèque et outils de manipulation de volumes HFS, livrés avec Retro68. |
| **Ressource compressée** | Ressource commençant par `A8 9F 65 72`, décompressée par un `dcmp` du System 7. |
| **Tome** | Archive de fichiers compressés de l'Installer 4 (type `idcp`, creator `kakc`). |
| **Snow** | Émulateur de Macintosh 68k employé pour les essais, piloté par `snow-runner`. |
| **InstallerScript, MakeInstaller, add_installer()** | Les trois composants de ce projet ([§ 6](#6-architecture)). |
| **Format 3.x / 4.x** | Scripts de type et creator `bbkr` (Installer 3.3, 3.4.x) et `kajr` (Installer 4.0.x). L'Installer 4.0.x ouvre aussi la plupart des scripts 3.1 à 3.4.x. |
| **`infa`/`inra` format 1** | Atomes du format 4 : champs de taille, liste de sources, numéro de version de la source, identifiant d'un `invc`, identifiant d'un atom extender. |
| **`useSrcCrDateToCompare` / `useVersProcToCompare`** | Choix du critère « plus récent » d'un `infa` format 1 : date de création (méthode 3.x) ou version. Avec `useVersProcToCompare` et un `invc` à 0, la version comparée est celle de la ressource `vers` 1 de la cible ; sans `vers` 1, la cible vaut 0. |
| **`invc`** | Version Compare : ressource de script qui désigne un code 68000 renvoyant la version d'un fichier ou d'une ressource cible. Seul moyen de comparer la version d'une ressource (`inra`). |
| **`intf`** | Spécification de fichier cible du format 4 (format 0 ou 1) ; le format 1 fixe les drapeaux du Finder et les dates du fichier créé. Les sources restent des `infs`. |
| **Frameworks 765 et 766** | `infr` 765 : framework global, évalué avant les autres. `infr` 766 : framework de l'installation personnalisée ; ses règles appellent `AddCustomItem` pour chaque paquet affiché. Tout autre ID : framework de l'installation standard. |
| **`leaveAloneIfNewer`** | Si la cible est plus récente : en Easy Install, rien n'est copié et l'utilisateur n'est pas prévenu ; en Custom Install, dialogue « Newer, Older or Cancel ». |
| **Volume de distribution** | Volume HFS qui porte l'Installer, le script et les fichiers ; son nom est celui que portent les chemins sources des `infs`. |
| **Constantes des sources** | `#define` en tête du `.r` écrit par InstallerScript : tailles des forks, date de création et version (`vers` 1) de chaque fichier source. |

## 3. Contrat de protection

Le contrat se formule séparément pour chaque cas. L'étape A2 l'a vérifié pour les fichiers ([note 08](notes/08-format-4-et-comparaison-par-version.md), [note 09](notes/09-paquets-dialogue-et-invc.md)) et l'a révisé sur trois points : chemins de l'installation personnalisée, suppressions, version illisible. Les deux cas restés ouverts ont été tranchés par l'utilisateur le 31 octobre 2026 (étape A0) : un composant de même version est proposé pour réparation en installation personnalisée ; un fichier présent sans ressource `vers` n'est pas touché.

| Situation | Installation standard | Installation personnalisée |
| --- | --- | --- |
| Composant absent | installé | proposé, coché selon le script |
| Composant installé plus ancien | remplacé | proposé |
| Composant installé de même version | non réinstallé : l'atome remplacerait le fichier (note 08, cas v4), une règle `checkFileVersion` « déjà à jour » retire donc le paquet | **proposé pour réparation** (décision A0) : seul un composant strictement plus récent est masqué, par `checkFileVersion` sur la version source augmentée de un (`$02008001` pour `$02008000`) |
| Composant installé plus récent | conservé, sans message (note 08, cas v2 ; note 09, y compris par un paquet parent ou un atome partagé) | **non proposé** (framework 766, note 08, cas c2). Atteint par un autre chemin, il déclenche avant toute écriture le dialogue « Plus récent, Plus ancien, Annuler », « Annuler » par défaut ; « Plus ancien » le rétrograde (note 09). Les règles de profil ci-dessous excluent ces chemins. |
| Fichier présent sans ressource `vers` | l'atome le compte comme version 0 et le remplacerait (cas v5) : une règle le détecte avant (fichier présent par `checkFileDataForkExists` ou `checkFileRsrcForkExists`, sans `checkFileContainsRsrcByID` sur `'vers'` 1, cette clause précédée de `checkFileRsrcForkExists`, règle 5) ; **paquet non ajouté, message à l'écran** (décision A0, vérifiée par la [note 10](notes/10-contrat-a0-meme-version-et-sans-vers.md)) | **non proposé** (décision A0) ; un `invc` dédié seulement pour un composant dont la version est rangée ailleurs que dans `vers` 1 |
| Ressource du System (P2) | tableau suivant | tableau suivant |
| Version illisible (erreur de lecture) | conservé : l'`invc` renvoie `$FFFFFFFF` ; une fonction de règle retire le paquet et le dit dans l'écran de l'installation standard (note 09, cas i3 à i5) | non proposé, par la même fonction de règle dans le framework 766 (à vérifier) |
| Suppression liée à la mise à jour d'un composant | exécutée seulement si le composant est remplacé : sinon l'Installer l'exécute quand même (note 09), d'où la règle de profil 3 | même règle : le paquet n'est proposé que si le composant est périmé |

Absence de `vers` et erreur de lecture sont deux cas distincts. Le guide demande à un `invc` de renvoyer 0 en cas d'erreur (Technical Guide 4.0.3, ligne 1604), ce qui ferait juger la cible ancienne et la remplacerait. Nos `invc` renvoient `$FFFFFFFF` en cas d'erreur, et une fonction de règle (`checkRuleFunction`) détecte le même cas pour retirer le paquet et le signaler. Vérifié en A2 (note 09) : l'Installer 4.0.3 compare les versions sans signe et conserve alors la cible, sur Plus en System 6.0.8 et sur SE/30 en System 7.0.1 ; la fonction de règle protège même quand l'atome aurait remplacé la cible.

Pour une ressource du System (profil P2), le contrat a été tranché par l'utilisateur le 1er novembre 2026, sur le modèle des décisions A0, puis vérifié sous Snow sur des ressources de test, en System 6.0.8, cible inactive et disque de démarrage. La version est celle que lit l'`invc` de l'atome ; la fonction de règle `checkResource` la lit de même, et dit aussi si l'ID de la ressource est pris par une ressource d'un autre nom ([note 16](notes/16-ressources-du-system.md)).

| Situation | Installation standard | Installation personnalisée |
| --- | --- | --- |
| Ressource absente | installée | proposée |
| Ressource plus ancienne | remplacée | proposée |
| Ressource de même version | non réinstallée, « à jour » | proposée pour réparation |
| Ressource plus récente | conservée : l'atome la garde, sans dialogue ; un paquet entièrement à jour ou plus récent se dit « à jour », comme pour les fichiers ; remplacée par nom, son paquet n'est pas ajouté, la suppression par nom l'emporterait sinon | non proposée |
| Ressource présente, version illisible | conservée, message à l'écran | non proposée |
| ID pris par une ressource d'un autre nom | rien n'est installé, message à l'écran | non proposée |

Un accessoire de bureau suit le même contrat, demandé par l'utilisateur le 2 novembre 2026 : version lue dans l'une des ressources que possède son `DRVR`, où qu'il soit, dans le System avant System 7 ou dans sa valise ensuite ; version illisible ou introuvable, conservé avec un message et non proposé. L'Installer lui donne un ID libre, il n'y a donc pas d'ID pris ([note 23](notes/23-accessoires-de-bureau.md)).

Masquer un paquet ne protège pas un composant atteint par un autre chemin. Constaté en A2 : un sous-paquet `showsOnCustom` apparaît sous son parent malgré la règle qui le juge à jour (Technical Guide, ligne 1671), et un atome partagé est atteint par l'autre paquet ; l'Installer exécute aussi les suppressions d'un paquet dont il conserve le composant. Règles du profil P1, que InstallerScript vérifie sur le graphe et dont il refuse toute violation :

1. La liste de l'installation personnalisée est plate : chaque paquet visible y est ajouté au premier niveau par `addCustomItems`, sous sa propre règle ; ses sous-paquets éventuels sont `doesntShowOnCustom`.
2. Un atome protégé par version n'est atteint que depuis un seul paquet visible. Des sous-paquets invisibles partagés, comme ceux du script de System 7.5, restent permis à l'intérieur d'un même paquet visible. Révisée le 2 novembre 2026 pour les ensembles ([note 24](notes/24-ensembles-de-paquets.md)) : l'atome peut appartenir à plusieurs paquets visibles si l'un d'eux, le sien, n'est masqué en installation personnalisée que par des assertions qui masquent aussi chacun des autres, et si l'installation standard n'ajoute aucun de ces autres.
3. Une suppression liée à la mise à jour d'un composant appartient au paquet de ce composant. Une suppression de nettoyage, indépendante de toute version, va dans un paquet à part, nommé comme tel.
4. La règle qui ajoute un paquet lit la même version que ses atomes : `checkFileVersion` pour `vers` 1, une fonction de règle qui fait la même lecture que l'`invc`. Lire la version d'un fichier qu'aucun atome ne touche (System de la cible, fichier exigé) reste permis : il ne protège rien ([note 25](notes/25-conditions-sur-la-cible.md)).
5. Dans une règle, toute clause qui lit le fork de ressources d'un fichier cible (`checkFileVersion`, `checkFileContainsRsrcByID`, et par prudence les autres) est précédée de `checkFileRsrcForkExists` : sans cela, l'Installer crée un fork de ressources vide sur un fichier qui n'en a pas et change sa date de modification, dès l'évaluation des règles ([note 10](notes/10-contrat-a0-meme-version-et-sans-vers.md)).

Moyens par format :

| Moyen | Format 3.x | Format 4.x |
| --- | --- | --- |
| Règle « déjà à jour » (`checkFileVersion`) | oui, installation standard seulement | oui, standard et personnalisée |
| Protection propre à l'atome de fichier | date de création (`leaveAloneIfNewer`) | ressource `vers` 1 (`useVersProcToCompare`) ou date |
| Protection d'une ressource | aucune | `invc` |
| Retrait d'un paquet par du code | `checkUserFunction` (non essayé) | `checkRuleFunction` (note 09) |
| Choix des paquets affichés en personnalisé | non | framework 766 |

Le profil de compatibilité 3.4 ne peut donc pas tenir ce contrat en installation personnalisée ni pour les ressources : il l'annonce dans ses limites.

## 4. Décisions

| Sujet | Décision | Statut |
| --- | --- | --- |
| Format du profil principal | 4.x, `infa` format 1 avec `useVersProcToCompare`, frameworks 765/766 | pris ([note 08](notes/08-format-4-et-comparaison-par-version.md)) |
| Moteur | Installer 4.0.3, fourni par l'utilisateur | pris : essayé sur Plus en System 6.0.7 et 6.0.8, sur SE/30 en System 6.0.8, 7.0.1 et 7.5.3, sur Quadra 800 (QEMU) en Mac OS 8.1 ([note 09](notes/09-paquets-dialogue-et-invc.md), [note 17](notes/17-dossiers-speciaux-et-system-7.md)) |
| Dates des `infs` sources | date réelle du fichier, valeur HFS brute identique dans l'en-tête généré et sur le volume ; normalisation en secondes paires (recommandation historique pour certains serveurs, PT520) seulement en option, appliquée alors aux deux | pris |
| Description d'un kit | YAML validé par un JSON Schema ([schema/v1/macinstaller.schema.json](schema/v1/macinstaller.schema.json)) : le même schéma donne la complétion dans l'éditeur et la validation dans InstallerScript ; le `.r` est produit par l'outil, plus écrit à la main | pris le 31 octobre 2026, après essai dans CLion |
| Dépendances | toolchain Retro68 installée : `Rez`, `libhfs.a`, `hfs.h`, fichier de toolchain ; aucune modification de Retro68 ; yaml-cpp pour lire les kits et valijson pour les valider, par Homebrew ([note 12](notes/12-kit-yaml-et-schema.md)) | pris |
| Langage | prototypes en Python jusqu'à A2 ; outils en C++17 et CMake ensuite | pris |
| Images de l'écran d'accueil | fichiers PICT ; un PNG se convertit par ImageMagick, InstallerScript ne convertit pas d'image | pris le 1er novembre 2026 par l'utilisateur ([note 19](notes/19-ecran-d-accueil.md)) |
| Kit de Mamba | dans le dépôt Mamba : le kit et ce qui sert à le construire, sans aucun fichier de Dayna, de Wi-Fi DA ni d'Apple dans Git ; l'utilisateur fournit ces composants à la construction, comme l'Installer. La première version de Mamba publie deux images disque, Mamba seul et l'installeur complet avec ses composants | pris le 1er novembre 2026 par l'utilisateur |
| Noms | `InstallerScript`, `MakeInstaller`, `add_installer()`, `InstallerScriptTypes.r`, `RetroInstaller` | pris |
| Binaires et composants d'Apple | hors dépôt ; corpus local facultatif, identifié par empreinte | pris |
| Licence du projet | GPL-3.0-or-later, compatible avec libhfs (GPL-2.0-or-later) | proposé, à confirmer en A8 |

## 5. Relation avec Retro68

Constaté le 31 octobre 2026 ([note 06](notes/06-retro68-outils-et-nommage.md), sources de la branche `master`) :

| Élément | Usage ici | Raison |
| --- | --- | --- |
| `Rez` (exécutable) | oui | compile les scripts ; essai réussi avec les deux Installer |
| `libhfs.a`, `hfs.h` | oui | installés dans la toolchain ; base de MakeInstaller |
| Fichier de toolchain, modèle `add_application()` | oui | `add_installer()` suit le même modèle |
| `RezLib`, `ResourceFiles` | non | non exportés ; `ResourceFiles` perd les métadonnées et réécrit le fork de ressources |
| Écriture des `.dsk` de Rez | non | un seul fichier, pas de lecture |

Retro68 est actif : commits du 15 au 28 octobre 2026, demandes de fusion extérieures acceptées en quelques jours (#321, #324, #325). Le clone local date de novembre 2025 et doit être mis à jour avant de construire dessus.

Le projet reste indépendant. Contributions générales proposées séparément à Retro68, utiles à tous ses utilisateurs :

| Code | Contribution | Constat |
| --- | --- | --- |
| C1 | `writeMacBinary()` : utiliser la date calculée depuis `SOURCE_DATE_EPOCH` | la variable est calculée puis ignorée (`ResourceFile.cc`, toujours présent en amont) |
| C2 | Rez : avertir sur une ressource déclarée deux fois | la seconde remplace la première sans message (`RezWorld.cc`, toujours présent en amont) |
| C3 | `ResourceFiles` : conserver nom, dates et drapeaux du Finder | facultatif, plus lourd |
| C4 | Rez : compter un tableau vide imbriqué dans un tableau | `$$countof` d'un tableau vide rend le compte du dernier tableau de même nom dans la ressource (`ResourceCompiler.cc`, [note 13](notes/13-generation-du-script.md)) |

L'intégration de MakeInstaller dans Retro68 ne sera proposée qu'après la qualification d'un exemple, par une discussion préalable avec le mainteneur.

## 6. Architecture

### 6.1 Chaîne

```text
kit.yaml + schéma ──► InstallerScript : validation, lecture des fichiers, règles du contrat
                           │
                           ▼
            kit.r (constantes en tête) + InstallerScriptTypes.r ──► Rez ──► script (kajr)
                           │                                                  │
                           └────────── contrôles du script compilé ◄──────────┘
Installer d'Apple, script, fichiers ──► MakeInstaller ──► volume, image
```

### 6.2 Composants

| Composant | Rôle | Construit sur |
| --- | --- | --- |
| `InstallerScriptTypes.r` | définitions Rez de nos profils. Écrites : `infs`, `intf` 0/1, `infa` 0/1, `inra` 1, `inpk`, `icmt`, `inrl` (les 27 clauses), `infr`, `invc`, `inrf`, drapeaux en valeurs nommées. À venir avec A1 : `indo`, `invs` | rédigées d'après le codec et les guides, vérifiées sur les octets des scripts d'Apple ([note 13](notes/13-generation-du-script.md), [note 16](notes/16-ressources-du-system.md)) |
| `InstallerScript` | lit le kit et ses fichiers sources ; écrit le `.r` du script (constantes des sources, ressources, règles du contrat, chaînes en MacRoman échappé) ; appelle Rez ; relit le script compilé et le contrôle avant de le publier | C++17 |
| `MakeInstaller` | lit les fichiers d'entrée (MacBinary II validé), formate le volume, crée l'arborescence, copie les forks bruts et les métadonnées, place l'Installer et le script, relit le volume, enveloppe éventuellement en image partitionnée | libhfs |
| Fonctions `infn` ([functions](functions/)) | deux fonctions de version (`invc`), qui lisent la version d'une ressource cible après le nom d'un driver ou à l'octet 8 d'un en-tête de code ; une fonction de règle (`inrf`), `checkResource`, qui lit la même version dans le System de la cible et dit si l'ID est pris, la version illisible, plus récente ou à jour ; `$FFFFFFFF` pour une version illisible ([note 16](notes/16-ressources-du-system.md)) | code 68000 compilé par Retro68 en ressource plate (`--mac-flat`, `-mpcrel`) à la construction du projet, intégré à InstallerScript ; une copie de `checkResource` par ressource, son bloc de paramètres rempli par InstallerScript |
| `add_installer()` | fonction CMake : script, puis disques, reconstruits selon le fichier de dépendances qu'écrit InstallerScript ([note 15](notes/15-add-installer-et-exemple.md)) | `add_custom_command` avec `DEPFILE`, `add_custom_target` |
| Exemple | une application Retro68 propre et son kit, sans composant d'Apple ([examples/hello](examples/hello/)) | `add_application()`, `add_installer()` |

### 6.3 Arborescence du projet

```text
retro68_makeinstaller/
  PLAN.md, PROVENANCE.md, README.md, README.fr.md, LICENSE
  notes/, prototypes/
  RIncludes/InstallerScriptTypes.r
  common/            couche commune : MacBinary, MacRoman, volumes HFS
  InstallerScript/   MakeInstaller/   functions/
  cmake/add_installer.cmake
  examples/hello/    examples/sample/
  tests/             test de la couche commune, hfs-roundtrip, contre-épreuve hfsutils
```

## 7. Spécification d'InstallerScript

### 7.1 Entrées

- Le kit, en YAML, validé contre [schema/v1/macinstaller.schema.json](schema/v1/macinstaller.schema.json) : nom, System minimal (vérifié sur le System de la cible, [note 21](notes/21-version-minimale-du-system.md)), paquets, fichiers avec leur source MacBinary et leur dossier, suppressions, ressources du System (type, ID, nom, source, place de la version, remplacement par nom). Noms et textes en UTF-8, convertis en MacRoman ; une erreur donne le fichier, la ligne et la colonne. Un écran d'accueil facultatif, en fichiers PICT ([note 19](notes/19-ecran-d-accueil.md)) ; une fiche par paquet, texte, version, date, mémoire et icône ([note 20](notes/20-fiche-d-un-paquet.md)) ; des ensembles de paquets nommés, et celui que l'installation standard installe ([note 24](notes/24-ensembles-de-paquets.md)) ; des fichiers exigés sur la cible (`requires`) et des fichiers qui écartent un paquet (`unless-present`) ([note 25](notes/25-conditions-sur-la-cible.md)).
- Les fichiers MacBinary qu'il désigne, lus par la couche commune (note 11). Une source relative est cherchée dans les dossiers que donne `--sources`, dans l'ordre, ou à côté du kit sans cette option ([note 15](notes/15-add-installer-et-exemple.md)).
- Le `.r` n'est plus écrit à la main : InstallerScript le produit, lisible, pour qu'on puisse le relire ; il inclut `InstallerScriptTypes.r` et commence par les constantes des sources. Le profil de compatibilité 3.4 n'est pas exposé par le kit pour l'instant.

### 7.2 Script produit

Le `.r` commence par les constantes de chaque fichier source : taille du fork de données, taille du fork de ressources, date de création (valeur HFS brute), version lue dans `vers` 1 (0 sans `vers`, avec un avertissement) :

```c
#define kMyExtensionDataSize 0
#define kMyExtensionRsrcSize 48212
#define kMyExtensionCreated 0xDA4B2C00
#define kMyExtensionVersion 0x00708000
```

Les tailles des atomes et des paquets s'écrivent à partir de ces constantes ; aucune valeur sentinelle n'est cherchée après compilation. Viennent ensuite, pour chaque paquet, ses `intf`, ses atomes et son `inpk`, puis les règles du contrat : faits sur chaque fichier copié (framework 765, avec la garde de la règle 5), installation standard (framework 1, un ensemble `pickFirst` par paquet), installation personnalisée (framework 766). Les fichiers sources sont à la racine du disque de distribution, qui porte le nom du kit, sous le nom du fichier qu'ils installent. La forme exacte et ses essais sont dans la [note 13](notes/13-generation-du-script.md).

Pour une ressource du System (profil P2), le `.r` donne sa taille, celle des ressources qu'elle possède et sa version, lue dans la source où le kit la place. Le paquet porte un `inra` qui copie la ressource par ID et la compare par l'`invc` de sa place, précédé, pour un remplacement par nom, d'un `inra` qui supprime la ressource de ce nom ; il force le redémarrage. Le framework 765 pose quatre faits par ressource, par une copie de `checkResource` : ID pris, version illisible, plus récente, à jour. Les fichiers qui ne portent que des ressources gardent sur le disque de distribution le nom de leur en-tête MacBinary ([note 16](notes/16-ressources-du-system.md)).

Un fichier destiné à `apple-menu-items` dont la source contient un `DRVR` d'accessoire de bureau (nom commençant par un octet nul) est seul dans son paquet, écrit deux fois : un `inpk` pour System 7, avec l'`infa` de la valise ; un `inpk` pour System 6, avec un `inra` qui copie le `DRVR` par nom, ID cible 0, après suppression de l'accessoire de même nom. Les deux atomes comparent la version par une copie de `deskAccessoryVersion` ; une copie de `checkDeskAccessory` pose trois faits ; le fait `kTargetSystem7` choisit le paquet en installation standard et personnalisée. Le `.r` donne, par accessoire, la taille du `DRVR`, celle de ses ressources possédées et sa version ([note 23](notes/23-accessoires-de-bureau.md)).

### 7.3 Contrôles du script compilé

InstallerScript relit le script compilé et ne le publie que s'il passe ces contrôles ; `--check` contrôle un script existant. Les contrôles lisent les octets, indépendamment du générateur ([note 13](notes/13-generation-du-script.md)) :

- chaque ressource que le `.r` déclare est dans le script, une seule fois : Rez garde sans message la dernière de deux ressources de même ID (C2). Le `.r` étant écrit par l'outil, avec des IDs littéraux, la grammaire limitée et le prétraitement prévus pour un `.r` écrit à la main n'ont plus d'objet ;
- types, formats et clauses hors profil refusés, sauf les deux PICT de l'écran d'accueil et les fiches des paquets (`inpc`, `TEXT`, icônes d'ID 1024 ou plus, références résolues) ; ressource lue jusqu'à son dernier octet ;
- références résolues (cibles et sources des atomes, parties et `icmt` des paquets, fichiers et paquets des règles, règles des frameworks) ; frameworks 1 et 766 présents ; pas de cycle de paquets ;
- règles de profil 1, 2, 4 et 5 ([§ 3](#3-contrat-de-protection)). La règle 3 ne se lit pas dans les octets : le générateur place chaque suppression dans le paquet où le kit la déclare ;
- profil P2 : un `inra` qui copie compare la version par `leaveAloneIfNewer` et un `invc` dont le code est l'une des fonctions de version de l'outil, octet pour octet ; chaque `inrf` appelle une copie de `checkResource`, identique hors de son bloc de paramètres, et pose une question connue ; règle 4 : le bloc lit la ressource, la place et la version qu'un `inra` copie et compare ;
- règle 2 révisée pour les ensembles : un atome partagé par plusieurs paquets visibles a un paquet dont les assertions masquantes, dans le framework 766, sont contenues dans celles de chacun des autres, et l'installation standard n'ajoute aucun de ces autres ;
- accessoires de bureau : un `invc` d'`infa` est une copie de `deskAccessoryVersion` ; chaque `inrf` d'accessoire appelle une copie de `checkDeskAccessory`, identique hors de son bloc, avec une question de 1 à 3 ; règle 4 : son bloc est celui de l'`invc` d'un atome qui copie, à la même version ;
- avertissements : paquet qu'aucune règle n'ajoute, atome sans paquet, source inutilisée, règle hors de tout framework.

Les chaînes sont vérifiées à la génération (MacRoman, longueur). La concordance des `infs` avec les fichiers du disque de distribution (date, type, creator) revient à MakeInstaller, qui place ces fichiers.

### 7.4 Interface

```text
InstallerScript kit.yaml -o "Mon Kit Script.bin" [--rez build/kit.r] [--sources <dossier>]... [--depfile build/kit.d]
InstallerScript --check "Mon Kit Script.bin"
```

Le schéma est intégré à l'outil. Le `.r` est écrit à côté du script, sauf si `--rez` donne un autre chemin. `--depfile` écrit la règle Make des fichiers dont le script est fait : kit, `InstallerScriptTypes.r`, sources. Codes de retour : 0 succès, 1 erreur de compilation, 2 erreur de contrôle, 3 entrée invalide.

## 8. Spécification de MakeInstaller

### 8.1 Entrées

Le kit, l'Installer (type `APPL`, creator `kajr`) et le script qu'InstallerScript a écrit pour ce kit. Fichiers en MacBinary II : signature et CRC vérifiés, longueurs bornées, sections sans recouvrement, nom MacRoman. AppleSingle, AppleDouble et fichiers natifs viendront ensuite, chacun avec ses tests.

```text
MakeInstaller kit.yaml --installer Installer.bin --script "Mon Kit Script.bin" -o "Mon Kit.dsk" [--size 800K] [--sources <dossier>]...
MakeInstaller ... -o "Mon Kit.hda" --driver-from <image partitionnée de l'utilisateur>
```

Les sources sont cherchées comme par InstallerScript.

Codes de retour : 0 succès, 2 script qui ne correspond pas au kit, 3 entrée invalide.

### 8.2 Opérations

Faites et essayées ([note 14](notes/14-disque-de-distribution.md)) :

1. Vérifier le script : contrôles d'InstallerScript, puis un `infs` par source, de même chemin, type, creator et date de création que le fichier placé ; sinon demander de réécrire le script.
2. Refuser deux fichiers du même nom à la racine (Installer, script, sources).
3. Taille : fixe (`--size`, 800 Ko au moins), erreur si les fichiers n'y tiennent pas, jamais de changement de taille implicite ; automatique, à partir de la somme des forks, agrandie d'un quart tant que libhfs signale un volume plein.
4. Formater le volume au nom du kit, sur une image provisoire ; copier chaque fichier par la couche commune : forks bruts, type, creator, dates brutes, verrouillage ; drapeaux du Finder `hasBeenInited` et `isOnDesk` effacés, les autres gardés.
5. Démonter, remonter, relire chaque fichier et le comparer à ce qui a été écrit.
6. Pour un `.hda` : Driver Descriptor Map, carte et driver repris de l'image de l'utilisateur, volume à la place de sa partition `Apple_HFS`, partition relue par libhfs.
7. Publier par renommage, jamais avant la vérification.

Les sources sont à la racine : MakeInstaller ne crée pas de dossier tant que le kit n'en demande pas.

### 8.3 Points à mesurer

- ~~Conversion des dates par libhfs (fuseau horaire, heure d'été)~~ : valeur HFS brute conservée par le passage en UTC ([note 11](notes/11-couche-fichier-macbinary-hfs.md)).
- ~~Comparaison des noms HFS~~ : libhfs refuse lui-même deux noms égaux selon sa collation ; MakeInstaller le signale avant, à la casse ASCII près ([note 14](notes/14-disque-de-distribution.md)).

## 9. Fonction CMake `add_installer()`

Faite et essayée ([note 15](notes/15-add-installer-et-exemple.md)) :

```cmake
add_installer(<nom> KIT <kit.yaml> [SCRIPT <nom de fichier>] [SIZE <taille>] [SOURCES <dossier>...] [DEPENDS <cible>...])
```

- Cible `<nom>_INSTALLER` : le script par InstallerScript, puis `<nom>.dsk` et, avec l'image du driver, `<nom>.hda` par MakeInstaller, dans le dossier binaire courant.
- Dépendances : le script dépend du kit, de l'outil et du fichier de dépendances qu'écrit InstallerScript (kit, `InstallerScriptTypes.r`, sources) ; les disques dépendent du script, de l'Installer, de l'outil et de l'image du driver. `DEPENDS` donne les cibles qui construisent les sources, comme `<application>_APPL`. Sources cherchées dans le dossier binaire courant, puis à côté du kit, sauf si `SOURCES` en donne d'autres.
- Fichiers de la machine, dans le cache : `APPLE_INSTALLER`, `MAKEINSTALLER_DRIVER_FROM`, `MAKEINSTALLER_TOOLS`. Outils de l'hôte trouvés par `find_program`, jamais compilés pour la cible 68000.
- Sans `APPLE_INSTALLER` : script seul, avec un message ; `MAKEINSTALLER_STRICT` en fait une erreur (intégration continue). Installer absent ou d'un autre type et creator, image sans Driver Descriptor Map, argument inconnu : erreur de configuration.
- CMake 3.20 au moins, pour `DEPFILE` avec les générateurs Makefile.

## 10. Tests

| Niveau | Contenu | Données |
| --- | --- | --- |
| Gabarits | chaque ressource compilée avec `InstallerScriptTypes.r` est identique aux octets correspondants des scripts d'Apple | corpus local facultatif ; vecteurs synthétiques publics |
| Vecteurs | flags isolés, chaînes paires et impaires, limites de longueur, BCD, IDs signés, doublons | publics |
| Graphe | références valides, facultatives, manquantes, cycles, atomes partagés | publics |
| Entrées | MacBinary valides et malformés, forks vides, data seul | publics |
| Volume | relecture des forks et métadonnées ; volume plein ; noms français, collisions | publics |
| CMake | construction propre, seconde construction sans action, modification d'un fichier, du kit, de chaque outil ; chemins avec espaces ; deux kits en parallèle ; Make et Ninja ([note 15](notes/15-add-installer-et-exemple.md)) | publics |
| Émulation | matrices de la section 11 sous Snow, avec captures et état final du disque, échecs et délais consignés | Installer et Systems de l'utilisateur |
| Matériel | Plus et SE/30, BlueSCSI | de l'utilisateur |
| Oracle historique (facultatif) | MPW Rez et ScriptCheck 3.4b2 / 4.0.3 sous émulation sur un jeu réduit | de l'utilisateur |

## 11. Roadmap

Chaque étape a un critère de sortie ; une case n'est cochée qu'avec un lien vers sa preuve.

### Étude (faite)

- [x] Format 3.x relu à l'octet près sur huit scripts ([note 03](notes/03-format-scripts-3x-codec.md))
- [x] Versions de l'Installer ([note 02](notes/02-historique-versions-installer.md)) ; Installer 4.x ouvert sous System 6.0.8 ([note 02](notes/02-historique-versions-installer.md))
- [x] Recherche des fichiers, dossiers spéciaux, dates ([note 04](notes/04-script-sources-et-versions.md))
- [x] Retro68 ([note 06](notes/06-retro68-outils-et-nommage.md))

### A0 · Contrat

- [x] Contrat de protection de la [section 3](#3-contrat-de-protection), cases « à décider » tranchées par l'utilisateur le 31 octobre 2026 et vérifiées sous Snow ([note 10](notes/10-contrat-a0-meme-version-et-sans-vers.md))
- [x] Registre de provenance : pour chaque fichier du projet, sources consultées, éléments de format repris, licence ([PROVENANCE.md](PROVENANCE.md))
- Sortie : contrat écrit et approuvé. Atteinte le 31 octobre 2026.

### A1 · Preuve avec l'Installer d'Apple

- [x] Script 3.4 neuf (codec et Rez) installé par les Installer 3.4.3 et 4.0.3 sous System 6.0.8 ; installation personnalisée à cases à cocher sous 4.0.3 ([note 07](notes/07-premieres-installations-et-dates.md))
- [x] **A1-4x** : codec étendu au format 4, relu sur les scripts 4.0 et 4.0.3 du corpus ; script 4.x neuf installé par l'Installer 4.0.3 ; décision par la ressource `vers` ; framework 766 qui masque un paquet à jour ([note 08](notes/08-format-4-et-comparaison-par-version.md))
- [x] Scripts du format 4 sans `invs`, sous l'Installer 4.0 et la 4.0.3 : mêmes résultats, sauf les dates des fichiers installés ([note 22](notes/22-installer-4-0-memoire-et-disque-sans-system.md)) ; la 3.4 et la 3.4.3 ne sont pas essayées, le Finder ne leur ouvrant pas nos scripts (creator `kajr`, le leur est `bbkr`).
- Sortie : installation réelle d'un script 4.x neuf, cible relue.

### A2 · Sémantique

- [x] Matrice : version cible absente, plus ancienne, égale, plus récente, sans `vers`, illisible ; Easy et Custom ; `useVersProcToCompare` ; framework 766 qui masque un paquet ([note 08](notes/08-format-4-et-comparaison-par-version.md), [note 09](notes/09-paquets-dialogue-et-invc.md))
- [ ] Comparaison par date réelle (`useSrcCrDateToCompare`) au format 4, seulement si A0 la retient en repli pour les fichiers sans `vers`.
- [x] Paquet parent contenant un composant ancien et un composant récent ; atome partagé par deux paquets ; suppressions associées ; dialogue « Newer, Older or Cancel » déclenché et ses trois réponses ([note 09](notes/09-paquets-dialogue-et-invc.md))
- [x] `invc` qui échoue : version maximale renvoyée, cible conservée, paquet retiré par la règle ; `invc` et fonction de règle liés par Retro68 ([note 09](notes/09-paquets-dialogue-et-invc.md))
- [x] Réinstallation, cible sans System, `infs` en cible, System 6.0.7 et 6.0.8 sur Plus, 6.0.8 et 7.0.1 sur SE/30 ([note 09](notes/09-paquets-dialogue-et-invc.md))
- [x] System 7.0.1 complet, 7.5.3 et Mac OS 8.1 sur un banc allégé, dossiers spéciaux, redémarrage après une installation dans le System actif ([note 16](notes/16-ressources-du-system.md), [note 17](notes/17-dossiers-speciaux-et-system-7.md)) ; System 7.1 écarté par l'utilisateur.
- [x] Reste d'« Installer Temp » sous 6.0.7 vérifié depuis le vrai Finder : aucun ([note 22](notes/22-installer-4-0-memoire-et-disque-sans-system.md)).
- Sortie : résultats conformes au contrat A0, ou contrat révisé. Contrat révisé le 31 octobre 2026 ([§ 3](#3-contrat-de-protection)).

### A3 · Couche fichier

- [x] Lecteur MacBinary II validé, copie des forks bruts et métadonnées par libhfs, dates brutes, noms MacRoman et collation HFS ([note 11](notes/11-couche-fichier-macbinary-hfs.md))
- Sortie : aucune perte sur les fichiers copiés, vérifiée par relecture octet par octet et par hfsutils. Atteinte le 31 octobre 2026 ; dossiers et image partitionnée reportés en A5.

### A4 · InstallerScript

- [x] Kit en YAML : lecture par yaml-cpp, validation contre le schéma, erreurs avec ligne et colonne ([note 12](notes/12-kit-yaml-et-schema.md))
- [x] Traduction en `.r` : IDs, règles du contrat (frameworks 765, standard et 766, garde `checkFileRsrcForkExists`), constantes des sources ; `InstallerScriptTypes.r` pour P1, comme moteur interne ; types identiques aux octets de 5 355 ressources d'Apple, cas du contrat A0 rejoués sous Snow depuis un kit en YAML ([note 13](notes/13-generation-du-script.md))
- [x] Contrôles du script compilé : ressources gardées par Rez, références, règles du profil lisibles dans les octets ; option `--check` ([note 13](notes/13-generation-du-script.md))
- [x] Écran d'accueil facultatif, noir et blanc et couleur, essayé de System 6.0.8 à Mac OS 8.1 ([note 19](notes/19-ecran-d-accueil.md))
- [x] Fiche d'un paquet en installation personnalisée, `inpc`, essayée sur Plus en 6.0.8 et SE/30 en 7.0.1 ([note 20](notes/20-fiche-d-un-paquet.md))
- [x] `min-system` vérifié sur le System de la cible ; `insz` étudié, non écrit faute de formule ([note 21](notes/21-version-minimale-du-system.md))
- [x] Ensembles de paquets nommés en tête de l'installation personnalisée, ensemble de l'installation standard ; règle 2 révisée ; essayés sur Plus en 6.0.8 et SE/30 en 7.0.1 ([note 24](notes/24-ensembles-de-paquets.md))
- [x] Fichier exigé avant toute installation, paquet écarté par la présence d'un fichier ; règle 4 assouplie ([note 25](notes/25-conditions-sur-la-cible.md))
- [x] Messages d'exclusion groupés après les lignes de l'installation standard, étiquette d'un fichier, description vide, version de la fiche reprise du composant ([note 26](notes/26-disque-range-et-messages.md))
- Sortie : gabarits identiques aux octets d'Apple ; le kit de A1-4x, décrit en YAML, produit un script qui s'installe sous Snow avec le même résultat. Atteinte le 31 octobre 2026, avec les cas du contrat A0 à la place de ceux de A1-4x, qu'ils remplacent (note 13).

### A5 · MakeInstaller

- [x] Volume et image partitionnée ; tailles fixes et automatiques ; relecture et publication atomique ; concordance du script et des sources ([note 14](notes/14-disque-de-distribution.md))
- [x] Disque rangé : dossier des sources, documents, dossiers vides, rangées d'icônes, fenêtres ouvertes par icône, `hasBundle` des fichiers placés ([note 26](notes/26-disque-range-et-messages.md))
- [x] Dossier rempli depuis une image disque (brute, Disk Copy 4.2, partitionnée ou en MacBinary), renommage, disposition du premier niveau, fichier de dépendances ([note 27](notes/27-dossier-rempli-depuis-une-image.md))
- Sortie : le volume de A1-4x reproduit par l'outil et installé sous Snow. Atteinte le 31 octobre 2026 avec les cas du contrat A0 : disque écrit par MakeInstaller, Installer lancé depuis le vrai Finder (note 14).

### A6 · CMake et exemple

- [x] `add_installer()`, mode strict, exemple avec une application propre ([note 15](notes/15-add-installer-et-exemple.md))
- [x] Outils facultatifs, choix des disques (`DISKS`), module copié à côté des outils, disques réécrits d'après leur fichier de dépendances ; installeur de Mamba construit par CMake ([note 27](notes/27-dossier-rempli-depuis-une-image.md))
- Sortie : construction propre puis incrémentale correcte, sans corpus d'Apple. Atteinte le 1er novembre 2026 : script construit et reconstruit sans fichier d'Apple, disques avec un faux Installer, sous Make et Ninja ; avec l'Installer du corpus, l'exemple s'installe et se lance sous Snow (note 15).

### A7 · Ressources du System et kit Mamba

- [x] P2 : `inra` format 1, `invc` 68000, suppression par nom, `forceRestart`, ressources possédées ; matrice cible inactive puis disque de démarrage, System absent, disque plein ([note 16](notes/16-ressources-du-system.md))
- [x] P3, kit de Mamba : driver DaynaPORT (`DRVR` 62, suppression de `.ENET0` par nom puis copie par ID, procédure reprise de Dayna), shell Ethernet, EtherTalk Phase 2, MacTCP, Wi-Fi DA 1.4 et Mamba ; Wi-Fi DA dans le System sous System 6 et dans le menu Pomme sous System 7 ([note 23](notes/23-accessoires-de-bureau.md)). Décidé le 2 novembre 2026 : AppleTalk et Network restent aux Network Software Installer d'Apple (1.4.5 pour System 6, 1.5.1 pour System 7), livrés tels quels, car leur mise à jour retouche les `ROv#` par du code d'Apple ; le kit de Mamba les exige sous System 6 et s'écarte d'Open Transport ([note 25](notes/25-conditions-sur-la-cible.md), [note 26](notes/26-disque-range-et-messages.md)).
- [x] Installeur complet publié le 14 décembre 2026 avec [Mamba v0.7.0](https://github.com/jpep-in/mamba/releases/tag/v0.7.0). CMake construit `MambaInstaller.hda` à partir du [kit de Mamba](https://github.com/jpep-in/mamba/blob/v0.7.0/installer/kit.yaml). Le 16 décembre, la lecture de [l’archive publiée](https://github.com/jpep-in/mamba/releases/download/v0.7.0/mamba-0.7.0-installer-and-binaries.zip) a confirmé la présence de cette image (4 243 456 octets), de `Mamba.bin`, de `LICENSE.txt` et de `README.txt`. Les CRC des quatre fichiers sont valides.
- [ ] P3, reste : manifeste des composants (empreinte, type, creator, emplacement de la version, Systems admis, dépendances, redémarrage) ; noms localisés (le tableau de bord Network porte 22 noms dans NSI).
- [x] Banc réseau de Mamba après installation, sous émulation, sur Plus en 6.0.8 et SE/30 en 7.0.1 ([note 25](notes/25-conditions-sur-la-cible.md)).
- [ ] Installation sur un Plus et une SE/30 réels, avec BlueSCSI.
- Sortie : réseau fonctionnel après installation, aucun composant plus récent remplacé.

### A8 · Publication

- [ ] Licence, notices, revue des archives (aucun fichier d'Apple), documentation.
- [ ] Installation des outils et de `add_installer.cmake` dans la toolchain Retro68, pour qu'un projet n'ait plus à donner `CMAKE_MODULE_PATH` ni `MAKEINSTALLER_TOOLS`.
- [x] Schéma des kits versionné : `schema/v1/`, version dans son `$id` et son `$comment`, affichée par InstallerScript ; version mineure pour une clé facultative ajoutée, majeure pour un motif resserré, une clé retirée, renommée ou rendue obligatoire ; pas de clé de version dans le kit tant qu'InstallerScript ne lit qu'un format ([note 27](notes/27-dossier-rempli-depuis-une-image.md)).
- [ ] Schéma installé avec les outils, pour que l'éditeur et InstallerScript valident pareil hors connexion : avec l'installation des outils dans la toolchain.
- [ ] Contributions C1 et C2 à Retro68 ; discussion avec le mainteneur sur une intégration.
- Sortie : dépôt public avec exemple propre, preuves reproductibles, limites affichées.

## 12. Risques

| Risque | Effet | Réduction |
| --- | --- | --- |
| Comportement de l'Installer 4.0.3 différent de la documentation | protection incomplète | matrice A2 avant tout composant système |
| Différences entre moteurs (dates après remplacement, recherche des sources) | cible dans un état différent selon le moteur | un moteur de référence par profil ; essais comparés |
| Installer 4.0.3 avec peu de mémoire | refus ou lenteur | installe sur un Plus de 1 et 2 Mo en 6.0.8, sous Snow (note 22) ; à confirmer sur matériel |
| `invc` en 68000 mal écrit | version fausse, ressource remplacée à tort | code minimal sans globale ni littéral, désassemblé, testé sous Snow sur 68000 et 68030 (note 09) |
| Fichiers remplacés laissés dans « Installer Temp » si l'Installer ne quitte pas normalement, ou après une installation dans le System actif | anciens fichiers et dossier « Dossier Système » sur la cible ; après une installation dans le System actif, « Installer Cleanup » les retire au redémarrage, de 6.0.8 à Mac OS 8.1 (note 17) | à vérifier après une sortie anormale et sur matériel ; le signaler dans la documentation du kit |
| Place libre sur le disque de démarrage | une installation dans le System actif demande la place d'un System entier (599 Ko pour 575 Ko, note 16), et l'Installer refuse sans elle | le dire dans la documentation du kit ; installer sur une cible inactive quand c'est possible |
| Destination par défaut : le disque de démarrage, sous System 7 et sous System 6.0.8 lancé depuis le Finder | installation sur le mauvais disque, ou refus si la source y est | contrôle de conflit de l'Installer (note 09) ; préférence `inpr` à étudier ; le dire dans la documentation du kit |
| Noms localisés des fichiers installés | composant non reconnu, doublon | règles par nom localisé, comme NSI |
| Droits sur l'Installer et les composants | distribution impossible | séparation outil/contenu, décision de l'utilisateur, revue A8 |
| Provenance des gabarits Rez | refus en amont | registre de provenance A0 |
| Clics à instants fixes sous Snow | faux résultats | vérifier écran atteint et état final du disque |
| Écritures restées dans le cache du volume à la fin d'un essai | modification de la cible non vue | relire la cible seulement après la sortie de l'Installer (note 10) |

## 13. Questions ouvertes

1. ~~Comment l'Installer lancé seul choisit-il son script parmi plusieurs documents ?~~ Avec un seul, il l'ouvre (note 14) ; avec deux, une alerte propose « Choisir », qui ouvre le dialogue d'ouverture standard (note 22).
2. ~~Versions égales : l'Installer 4.0.3 remplace-t-il le fichier ?~~ Oui (note 08, cas v4).
3. ~~L'Installer 4.0.3 accepte-t-il des `infs` en cible ?~~ Oui, avec la même comparaison de version qu'un `intf` (note 09, cas q3).
4. ~~Quelle politique pour `invs` ?~~ Aucun `invs` proposé : l'Installer 4.0 donne les mêmes résultats que la 4.0.3 sur toute la matrice, seules les dates des fichiers installés diffèrent (note 22).
5. ~~Le framework 766 suffit-il à empêcher toute rétrogradation en installation personnalisée ?~~ Non : un sous-paquet visible ou un atome partagé mène encore à l'atome, et seul `leaveAloneIfNewer` le protège alors, par un dialogue dont une réponse rétrograde (note 09). Il faut les deux, et les règles de profil du [§ 3](#3-contrat-de-protection).
6. ~~L'Installer 4.0.3 sur un Plus de 1 ou 2 Mo ?~~ Il installe, en System 6.0.8, même le script P2 de 24,9 Ko ; essayé sous Snow, avec l'option `--ram` de `snow-runner` (note 22).
7. ~~Le dossier « Installer Temp » reste-t-il sous System 6.0.7 quand l'Installer est lancé depuis le vrai Finder ?~~ Non : relu après l'extinction, la cible n'en a pas ; le constat de la note 09 venait du banc (note 22).
8. ~~Comment faire installer au bon endroit ?~~ L'Installer propose le disque de démarrage, attendu pour le kit de Mamba. Le script laisse de côté, avec un message, tout paquet qui installe dans le System Folder d'un disque qui n'a pas de System ; pas de clé `destination`, par décision de l'utilisateur (note 22). Une `inpr` 300 et sa fonction d'initialisation pourraient recommander un autre disque, si un kit le demande un jour.
9. ~~Comment exiger `min-system` ?~~ Par `checkFileVersion` sur le System de la cible (`special-macs:System`) et `reportVolError`, qui grise « Installer » ; une cible sans System reste acceptée (note 21).
10. ~~Que fait « Installer Cleanup » (type `INIT`, creator `kajr`) que l'Installer laisse avec « Installer Temp » dans le System actif ?~~ Il retire « Installer Temp », puis lui-même, au démarrage qui suit l'installation, de 6.0.8 à Mac OS 8.1 ; la note 16 ne le voyait pas, faute de démonter le disque avant de le relire (note 17).

## 14. Sources

Liens et provenance dans la [note 01](notes/01-references.md). Principales :

- Apple, « Installer 3.4 Scripting Guide », 17 septembre 1992 ; « ScriptCheck 3.4b2 Guide » ; `InstallerTypes.r` 3.3 et notes de version de la 3.4.
- Apple, « Installer 4.0.3 Technical Guide » : comparaison par version des File et Resource Atoms, `invc`, frameworks 765 et 766, `intf` et `infs`, installation sur le volume de l'Installer ; « ScriptCheck 4.0.3 Guide », guide des erreurs et aperçu du SDK 4.0.3.
- Exemples du SDK 4.0.3 « File Compare by Procedure » et « Install PowerMac » : ressources de code `infn`, convention d'appel des fonctions de version et de règle.
- Apple, Technical Notes PT11 (Multidisk Installer 3.2) et PT520 (Installer Q&As).
- Apple, Inside Macintosh, volumes IV et VI ; Inside Macintosh: Files ; Inside Macintosh: More Macintosh Toolbox.
- Apple, « Apple Directions », avril 1994, p. 17 : Installer 4.0, compatibilité avec la plupart des scripts 3.1 à 3.4.x (non relu).
- Retro68 ([autc04/Retro68](https://github.com/autc04/Retro68)), branche `master` au 31 octobre 2026 : `cmake/add_application.cmake`, `Rez/RezWorld.cc`, `ResourceFiles/ResourceFile.cc` ; historique des commits du 15 au 28 octobre 2026.
- Notes [09](notes/07-premieres-installations-et-dates.md) à [12](notes/10-contrat-a0-meme-version-et-sans-vers.md) : installations réelles, comparaison par version, paquets, dialogue, `invc`, fonctions de règle, contrat A0.

## Révisions

| Date | Révision |
| --- | --- |
| 30 octobre 2026 | Première version : format 3.4, composants InstallerScript, MakeInstaller et `add_installer()`. |
| 31 octobre 2026 | Refonte : format 4 pour le profil principal, contrat de protection, projet indépendant de Retro68, profils P1 à P3, roadmap A0 à A8. |
| 31 octobre 2026 | A1-4x fait (note 08). Relecture : erreur d'`invc` distinguée de l'absence de `vers`, chemins qui contournent un paquet masqué, grammaire limitée pour les IDs et doublons, dates brutes sans normalisation imposée, image `.hda` vérifiée avant publication. |
| 31 octobre 2026 | A2 fait en émulation, sauf redémarrage, System 7.1 et date réelle au format 4 (note 09). Contrat révisé : chemins de l'installation personnalisée, suppressions, version illisible ; quatre règles du profil P1. Fonctions `infn` liées par Retro68 ; questions 3 et 5 closes, 7 et 8 ouvertes ; deux risques ajoutés. |
| 31 octobre 2026 | A0 fait : décisions de l'utilisateur (même version proposée pour réparation, fichier sans `vers` laissé tel quel) inscrites au contrat et vérifiées (note 10) ; règle de profil 5 (`checkFileRsrcForkExists` avant toute lecture du fork de ressources) ; registre de provenance. |
| 31 octobre 2026 | A3 fait (note 11) : couche commune en C++17 sur libhfs, test unitaire, contre-épreuve hfsutils sur 19 fichiers. |
| 31 octobre 2026 | Kits décrits en YAML validé par un JSON Schema, au lieu d'un `.r` écrit à la main ; A4 redécoupée ; yaml-cpp ajouté aux dépendances. |
| 31 octobre 2026 | A4, première partie (note 12) : lecture et validation des kits par yaml-cpp et valijson. |
| 31 octobre 2026 | A4, deuxième partie (note 13) : `InstallerScriptTypes.r` vérifié sur les scripts d'Apple, script écrit et compilé par InstallerScript, cas du contrat A0 rejoués sous Snow ; constantes en tête du `.r` au lieu d'un en-tête séparé ; contribution C4 et question 9 ajoutées. |
| 31 octobre 2026 | A4 terminée : contrôles du script compilé et option `--check` (note 13) ; § 7.3 réécrit pour un `.r` généré, la concordance des sources passe à MakeInstaller. |
| 31 octobre 2026 | A5 faite (note 14) : MakeInstaller écrit, relit et publie le disque de distribution, `.dsk` ou `.hda` ; installation depuis le vrai Finder sous Snow ; § 8 réécrit ; question 1 en partie close ; destination par défaut sous System 6.0.8. |
| 1er novembre 2026 | A6 faite (note 15) : `add_installer()`, option `--sources` et fichier de dépendances des outils, exemple `examples/hello` installé et lancé sous Snow ; § 1.1 et § 9 réécrits ; installation dans la toolchain ajoutée à A8. |
| 1er novembre 2026 | A7, première partie (note 16) : profil P2 écrit et essayé sous Snow ; contrat des ressources du System tranché par l'utilisateur, ressources possédées gardées ; § 3, § 6.2 et § 7 complétés ; deux risques et la question 10 ajoutés. |
| 1er novembre 2026 | System 7 (note 17) : dossiers spéciaux trouvés et nommés par l'Installer d'après le System de la cible ; essais de A0 à A7 repassés sous 7.0.1, banc allégé sous 7.5.3 et Mac OS 8.1 ; System 7.1 écarté ; question 10 close, risque « Installer Temp » révisé, glossaire corrigé. |
| 1er novembre 2026 | Inventaire du format 4 (note 18) : ressources et clauses prises en charge ou non ; pistes ajoutées aux questions 8 et 9. |
| 1er novembre 2026 | Écran d'accueil (note 19) : clé `splash`, § 7.1 et § 7.3 complétés, case ajoutée à A4. |
| 1er novembre 2026 | Fiche d'un paquet (note 20) : clé `packages[].about`, § 7.1 et § 7.3 complétés, case ajoutée à A4. |
| 1er novembre 2026 | System minimal (note 21) : question 9 close, `min-system` vérifié ; `insz` non écrit ; case ajoutée à A4. |
| 1er novembre 2026 | A8 : versionnement du schéma des kits ajouté. |
| 1er novembre 2026 | Questions 1, 4, 6 et 7 closes, question 8 étudiée (note 22) ; deux cases d'A1 et d'A2 cochées ; risque mémoire révisé. |
| 1er novembre 2026 | Question 8 close : System Folder exigé par paquet, sans clé (note 22). |
| 1er novembre 2026 | Kit de Mamba : lieu et composants décidés par l'utilisateur, Wi-Fi DA ajouté à P3. |
| 2 novembre 2026 | Accessoires de bureau (note 23) : aiguillage selon le System de la cible et version lue dans une ressource possédée, à la demande de l'utilisateur ; § 3, § 7.2 et § 7.3 complétés, P3 mis à jour. |
| 2 novembre 2026 | Ensembles de paquets et installation standard choisie (note 24), à la demande de l'utilisateur pour le kit de Mamba ; règle 2 révisée ; § 7.1 et § 7.3 complétés, case ajoutée à A4. |
| 2 novembre 2026 | Conditions sur la cible (note 25) : `requires` et `unless-present`, règle 4 assouplie ; P3 : AppleTalk laissé aux Network Software Installer d'Apple. |
| 3 novembre 2026 | Disque rangé, messages groupés, version et icône de la fiche (note 26), à la demande de l'utilisateur pour le kit de Mamba ; guide du développeur dans le README. |
| 3 novembre 2026 | Revue de publication : profil P3 décrit sans le nommer d'après Mamba, exemple du § 7.2 neutre. |
| 4 novembre 2026 | Dossier rempli depuis une image, `add_installer()` facultatif, schéma en version 1 (note 27) ; installeur de Mamba construit par CMake. |
| 4 novembre 2026 | Avant la publication : `renamed-files`, huit clés renommées, `application` et `fonts` retirées de la v1 (note 27). |
| 16 décembre 2026 | A7 · Publication de l'installeur complet avec Mamba v0.7.0 le 14 décembre et vérification du contenu de l'archive. |
