# 18 · Inventaire des ressources de script du format 4

[English](en/18-format-4-inventory.md) · [Index des notes](README.md)

Sources : `InstallerTypes.r` 4.0.3 et « Installer 4.0.3 Technical Guide », du SDK 4.0.3 ([note 01](01-references.md)) ; scripts écrits par InstallerScript à la révision `0b780dd` pour trois kits d'essai (contrat A0, ressources du System, dossiers spéciaux). Banc pour l'écran d'accueil : Snow v1.5.0, SE/30, System 7.0.1, Installer 4.0.3 français, comme dans la [note 17](17-dossiers-speciaux-et-system-7.md). Statut : constaté dans les sources, exécuté sur l'hôte ; écran d'accueil observé en émulation. Date : 1er novembre 2026.

## Objet

Recenser tout ce qu'un script de l'Installer 4.0.3 peut contenir : les 25 types que décrit `InstallerTypes.r` 4.0.3, les ressources que le guide décrit sans gabarit (`incd`, PICT d'accueil et d'aide, code `infn`), et les 29 clauses de règle. Pour chacun : son rôle, ce qu'InstallerScript en écrit, et la clé YAML qui le produit. Le but est de choisir ce qu'il vaudrait la peine d'ajouter.

Les rôles sont résumés d'après le guide. Ce qu'InstallerScript écrit a été relevé dans les fichiers `.r` qu'il produit (option `--rez`) pour les trois kits d'essai : 10 types de ressources sur 25, et 11 clauses sur 29.

## Ce qu'écrit InstallerScript, clé par clé

| Clé du kit | Ressources écrites |
| --- | --- |
| `name` | nom du disque de distribution, où chaque `infs` désigne sa source (`<nom>:<fichier>`) ; le titre de la fenêtre de l'Installer est le nom du fichier du script, que donnent `-o` ou `SCRIPT` d'`add_installer()` |
| `packages[]` | un `inpk` par paquet ; ses règles dans `inrl` (`addPackages` pour l'installation standard, `addCustomItems` pour la personnalisée) |
| `bundles[]`, `easy-install` | un `inpk` visible par ensemble, avec les atomes de ses paquets, et sa fiche ; ses règles `addCustomItems` en tête ; l'installation standard réduite à un ensemble ([note 24](24-ensembles-de-paquets.md)) |
| `packages[].name` | nom de l'`inpk`, affiché dans la liste de l'installation personnalisée |
| `packages[].description` | clause `addUserDescription` : texte du cadre de l'installation standard ; à défaut, le nom du paquet |
| `packages[].restart` | drapeau de redémarrage de l'`inpk` ; posé aussi pour un paquet qui a des `resources` |
| `packages[].files[]` | un `infa` (copie, comparée par la ressource `vers` 1), un `intf` (cible) et un `infs` (source) ; clauses `checkFileVersion`, `checkFileRsrcForkExists`, `checkFileContainsRsrcByID`, `checkFileDataForkExists`. Pour un accessoire de bureau, deux paquets, un `infa` et un `inra` par nom comparés par un `invc`, une fonction de règle ([note 23](23-accessoires-de-bureau.md)) |
| `files[].folder`, `files[].path` | chemin de l'`intf` : `:` pour la racine, `special-xxxx` pour un dossier du System Folder, puis `path` |
| `packages[].remove[]` | un `infa` de suppression et son `intf` |
| `packages[].resources[]` | un `inra` format 1, son `infs` ; un `invc` et une fonction de règle `inrf` pour `checkRuleFunction`, avec leur code `infn` ([note 16](16-ressources-du-system.md)) |
| `min-system` | depuis la [note 21](21-version-minimale-du-system.md) : l'`intf` du System de la cible, deux faits du framework 765 (`checkFileVersion`) et `reportVolError` dans les installations standard et personnalisée |
| aucune | `infr` 765, 1 et 766 et toutes les `inrl` : les règles du contrat, déduites du kit |

## Inventaire par catégorie

Oui : InstallerScript l'écrit. Non : il ne l'écrit pas, et aucune clé du kit n'y mène.

### Présentation et dialogue

| Ressource | Rôle | InstallerScript |
| --- | --- | --- |
| PICT nommée « Splash Screen », ID supérieur à 1024 | écran d'accueil montré au lancement, avec un bouton OK ; 220 × 433 pixels au plus ; un texte doit être dessiné dans l'image | oui depuis la [note 19](19-ecran-d-accueil.md) : `splash.black-and-white` |
| PICT nommée « Color Splash Screen » | version en couleur de l'écran d'accueil, employée à partir de 16 couleurs ou niveaux de gris | oui depuis la note 19 : `splash.color` |
| `inpr` 300 | préférences : choix d'un disque (« Lecteur ») ou d'un dossier (« Choisir un dossier ») ; changement du disque système ; taille sélectionnée en installation personnalisée ; fonction d'initialisation qui recommande disque cible, dossier et disque système ; installation propre ; volumes AppleShare ; pages d'aide ; nom du dossier proposé | non : l'Installer prend sa propre `inpr` 305 |
| PICT des pages d'aide | pages du bouton « Aide » : une partie graphique et une partie texte, chacune en noir et blanc et en 8 bits, listées dans l'`inpr` | non : les deux pages de l'Installer |
| `icmt` | commentaire de paquet, ancien format : date, version, icône et texte, montrés pour l'élément choisi en installation personnalisée | non (le type est dans nos types Rez) ; l'`inpc` le remplace |
| `inpc` | commentaire de paquet, nouveau format : date, version, mémoire requise, icône, et une ressource `TEXT` de description | oui depuis la [note 20](20-fiche-d-un-paquet.md) : `packages[].about` |

L'`inpr` 305 de l'Installer 4.0.3 français, relue dans le fichier : choix d'un disque, changement du disque système permis, taille sélectionnée montrée, aucune fonction d'initialisation, deux pages d'aide (PICT 301 et 311, 302 et 312), dossier proposé « Applications ».

### Règles

| Ressource | Rôle | InstallerScript |
| --- | --- | --- |
| `infr` | framework : liste ordonnée de règles, évaluées toutes (`pickAll`) ou jusqu'à la première vraie (`pickFirst`) ; 765 global, 1 pour l'installation standard, 766 pour la personnalisée | oui, les trois |
| `inrl` | règle : une suite de clauses, conditions puis actions ; la règle s'arrête à la première clause fausse | oui, 11 clauses (tableau plus bas) |

### Paquets

| Ressource | Rôle | InstallerScript |
| --- | --- | --- |
| `inpk` | paquet : nom, présence dans la liste personnalisée, redémarrage, suppression possible, taille, commentaire (`icmt` ou `inpc`), liste d'atomes et de sous-paquets | oui, sans commentaire ni sous-paquet |

### Atomes : ce qui est copié ou supprimé

| Ressource | Rôle | InstallerScript |
| --- | --- | --- |
| `infa` | fichier : copie ou suppression ; comparaison par date, par `vers` ou par une fonction `invc` ; source répartie sur plusieurs disques ; décompression par une extension `inex` ; icône de dossier personnalisée | oui : copie comparée par `vers` 1, suppression |
| `inra` | ressource dans un fichier : copie ou suppression, par ID ou par nom ; comparaison par une fonction `invc` | oui, format 1 |
| `inr#` | liste compacte d'atomes de ressources de même type et ID dans la source et la cible, sans recherche par nom ni source répartie | non ; `resources[]` couvre le besoin |
| `inff` | police : copie de familles de polices (FOND et tailles), placées dans le System avant 7.1 et dans le dossier Polices ensuite | non ; `folder: fonts` est refusé |
| `inrm` | ResMerge : copie toutes les ressources d'un fichier dans un autre, sans comparaison | non |
| `infm` | dossier : copie un dossier entier, ou crée un dossier vide, sans comparaison de version | non ; `path` crée les dossiers intermédiaires |
| `inaa` | action : code appelé avant ou après une installation ou une suppression | non |
| `inat` | audit : écrit après l'installation un enregistrement (ressource `audt`) dans un fichier de la cible, qu'une installation suivante relit par les clauses d'audit | non |
| `inbb` | blocs d'amorce : écrit ceux d'un volume depuis une ressource `boot`, ou change l'un de leurs paramètres (noms du System et du Finder, tailles de tas…) | non |

### Spécifications de fichiers

| Ressource | Rôle | InstallerScript |
| --- | --- | --- |
| `intf` | fichier cible : chemin depuis la racine, ou `special-xxxx`, ou `folder-user` (dossier choisi par l'utilisateur) ; drapeaux du Finder et dates à poser ; procédure de recherche `insp` | oui : racine et `special-xxxx` |
| `infs` | fichier source : `<disque>:<fichier>`, type, creator, date de création ; disques sources multiples | oui |

### Code fourni par le script

| Ressource | Rôle | InstallerScript |
| --- | --- | --- |
| `infn` (ou un autre type, au choix du script) | ressource de code que désignent les ressources ci-dessous | oui, les fonctions de [functions](../functions/) |
| `invc` | fonction de comparaison de version d'un atome `infa` ou `inra` | oui, pour `inra`, et pour l'`infa` d'un accessoire de bureau |
| `inrf` | fonction de règle, appelée par la clause `checkRuleFunction` avec un `refCon` | oui, `checkResource` et `checkDeskAccessory` |
| `insp` | procédure de recherche du fichier cible, où qu'il soit sur le disque | non |
| `inex` | extension d'atome : remplace ou complète la copie, surtout pour décompresser | non |
| `inah` | gestionnaire d'actions : code appelé par la version de débogage de l'Installer (fichiers remplacés, résultat des règles, échec) | non |
| fonction d'initialisation, désignée par l'`inpr` | recommande le disque cible, le dossier et le disque système, avant les règles | non |

### Ressources du script lui-même

| Ressource | Rôle | InstallerScript |
| --- | --- | --- |
| `invs` | version de l'Installer exigée : sinon une alerte demande la bonne version ; l'Installer 4.0.3 ouvre un script de version inférieure, après un avertissement | non |
| `insz` (ID 1) | taille du sous-tas où l'Installer charge le script ; recommandée au-delà de 10 Ko ; ScriptCheck la calcule | non : formule de ScriptCheck non retrouvée ([note 21](21-version-minimale-du-system.md)) |
| `incd` | date de création du script, pour retrouver les sources quand le disque a été copié sur un serveur AppleShare ; ScriptCheck l'ajoute | non |
| `indo` | ordre dans lequel les disques sources sont demandés | non ; un kit tient sur un disque |

Les scripts produits pour les essais pèsent 1 726 octets (contrat A0, deux fichiers), 4 962 octets (huit fichiers) et 24 864 octets (ressources du System, six paquets et 146 règles) : le dernier dépasse le seuil d'`insz`.

## Clauses de règle

Une clause « condition » rend vrai ou faux ; une clause « action » rend toujours vrai et agit sur l'écran ou les listes.

| N° | Clause | Rôle | InstallerScript |
| --- | --- | --- | --- |
| -2 | `alwaysFalse` | condition toujours fausse | non |
| -1 | `alwaysTrue` | condition toujours vraie | non |
| 1 | `checkGestalt` | valeur d'un sélecteur Gestalt : version du System actif, machine, processeur… | non |
| 2 | `checkMinMemory` | mémoire physique minimale, en Mo | non |
| 3 | `checkFileDataForkExists` | le fichier a un fork de données | oui |
| 4 | `checkFileRsrcForkExists` | le fichier a un fork de ressources ; garde contre la création d'un fork vide ([note 10](10-contrat-a0-meme-version-et-sans-vers.md)) | oui |
| 5 | `checkFileContainsRsrcByID` | le fichier contient une ressource, par type et ID | oui |
| 6 | `checkFileContainsRsrcByName` | le fichier contient une ressource, par type et nom | non |
| 7 | `checkFileVersion` | version du fichier, lue dans sa `vers` 1 | oui |
| 8 | `checkFileCountryCode` | code de région de la `vers` d'un fichier : distingue les versions localisées | non |
| 9 | `checkTgtVolSize` | taille du volume cible : disquette, disquette HD, disque dur | non |
| 10 | `checkUserFunction` | fonction de règle de l'ancien format | non |
| 11 | `checkAllAssertions` | toutes les assertions de la liste sont posées | non |
| 12 | `checkAnyAssertion` | au moins une est posée | oui |
| 13 | `checkMoreThanOneAssertion` | plus d'une est posée | non |
| 14 | `addUserDescription` | ajoute un texte au cadre de l'installation standard | oui |
| 15 | `addPackages` | ajoute des paquets à l'installation standard | oui |
| 16 | `addAssertion` | pose des assertions | oui |
| 17 | `reportVolError` | message d'erreur sur le volume cible (pas de System, disque trop petit…) : icône d'avertissement, bouton « Installer » grisé, « Lecteur » reste possible | oui, pour `min-system` |
| 18 | `reportSysError` | message d'erreur sur la machine ou le System actif : matériel non pris en charge, erreur fatale | non |
| 19 | `addAuditRec` | ajoute un enregistrement d'audit à écrire | non |
| 20 | `checkAuditRec` | un enregistrement d'audit a une valeur donnée | non |
| 21 | `checkAnyAuditRec` | sa valeur est dans une liste | non |
| 22 | `addCustomItems` | ajoute des paquets à la liste de l'installation personnalisée | oui |
| 23 | `checkAllNonAssertions` | aucune assertion de la liste n'est posée | non |
| 24 | `checkAnyNonAssertion` | au moins une n'est pas posée | oui |
| 25 | `clearAssertions` | retire des assertions | non |
| 26 | `checkRuleFunction` | appelle une fonction de règle `inrf` | oui |
| 27 | `checkGestaltAttributes` | bits d'un sélecteur Gestalt | non |

## Écran d'accueil

Révisé : un kit peut maintenant en donner un ([note 19](19-ecran-d-accueil.md)). Sans lui, il n'y en a pas : l'Installer français ne porte aucune PICT nommée « Splash Screen », et InstallerScript n'en écrit pas. Exécuté en émulation : lancé d'un double-clic depuis le disque du kit (SE/30, System 7.0.1, une capture par seconde), l'Installer passe du Finder, à 54 s, à la fenêtre « Installation standard », à 55 s, sans écran intermédiaire. Un écran d'accueil attend le clic sur OK ; il ne pouvait donc pas échapper aux captures.

Pour en avoir un, il suffit de mettre dans le script une PICT nommée « Splash Screen » d'ID supérieur à 1024, et au besoin sa version couleur. L'Installer l'affiche avec son bouton OK, puis appelle la fonction d'initialisation, s'il y en a une, et évalue les règles. Le guide ne prévoit pas de texte à part : tout texte doit être dessiné dans l'image, de préférence en bitmap, car seules les polices Geneva 9 et 12, Chicago 12 et Monaco 9 sont sûres d'être présentes.

Les textes qu'un kit règle déjà sont ceux du cadre de l'installation standard (`description`, par `addUserDescription`) et les noms de la liste personnalisée. Les autres textes visibles sont :
- les messages d'InstallerScript (« … is up to date. », version illisible, ID pris), qu'il écrit par la même clause ;
- les pages d'aide (PICT listées par l'`inpr`) ;
- les commentaires de paquet (`icmt`, `inpc`).

## Pistes

Proposé, rien n'est décidé :

| Besoin | Ressources | Clé possible du kit |
| --- | --- | --- |
| ~~écran d'accueil~~ | PICT « Splash Screen » et « Color Splash Screen » | fait : `splash` ([note 19](19-ecran-d-accueil.md)) |
| ~~fiche d'un paquet en installation personnalisée~~ | `inpc` et sa `TEXT` | fait : `packages[].about` ([note 20](20-fiche-d-un-paquet.md)) |
| ~~version minimale du System~~ (question 9 de [PLAN.md](../PLAN.md)) | `checkGestalt` sur `sysv` et `reportSysError` pour le System actif, ou `checkFileVersion` sur `special-macs:System` et `reportVolError` pour la cible | fait : `min-system`, sur le System de la cible ([note 21](21-version-minimale-du-system.md)) |
| mémoire minimale | `checkMinMemory` et `reportSysError` | `min-memory` |
| destination recommandée (question 8 de [PLAN.md](../PLAN.md)) | `inpr` 300 et fonction d'initialisation | à étudier |
| application dans un dossier choisi par l'utilisateur | `inpr` 300 en mode dossier, `intf` en `folder-user` | `folder: application`, déjà dans le schéma |
| polices | `inff`, `special-font` | `folder: fonts`, déjà dans le schéma |
| pages d'aide propres | PICT et `inpr` 300 | `help` |
| scripts de plus de 10 Ko | `insz` | aucune ; formule non retrouvée ([note 21](21-version-minimale-du-system.md)) |
| contrôle de la version de l'Installer | `invs` | aucune |

## Limites

- Les rôles viennent du guide ; seuls ceux qu'InstallerScript écrit ont été essayés (notes 08 à 17). L'écran d'accueil, l'`inpr`, les commentaires de paquet et les clauses non employées n'ont pas été essayés.
- L'inventaire suit `InstallerTypes.r` 4.0.3 et le guide 4.0.3 ; les ressources propres aux scripts d'Apple que le guide ne décrit pas (`CCRD`, `SGBL`… [note 03](03-format-scripts-3x-codec.md)) n'y figurent pas.
- La part écrite par InstallerScript est relevée sur trois kits d'essai, qui emploient toutes ses clés sauf `restart`, `remove` et `min-system` ; pour celles-là, le tableau suit le code d'InstallerScript.

## Révisions

| Date | Révision |
| --- | --- |
| 1er novembre 2026 | Rédaction. |
| 1er novembre 2026 | Écran d'accueil pris en charge (note 19). |
| 1er novembre 2026 | Fiche d'un paquet prise en charge par l'`inpc` (note 20). |
| 1er novembre 2026 | `min-system` vérifié par `checkFileVersion` et `reportVolError` ; `insz` étudié, non écrit (note 21). |
| 2 novembre 2026 | Accessoires de bureau : `invc` d'un `infa`, `inra` par nom, `checkDeskAccessory` (note 23). |
| 2 novembre 2026 | Ensembles de paquets (note 24). |
| 2 novembre 2026 | Fichier exigé et fichier qui écarte un paquet (note 25). |
