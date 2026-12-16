# 16 · Ressources du System (profil P2)

[English](en/16-system-resources.md) · [Index des notes](README.md)

Hôte : macOS, Apple clang 17.0.0, CMake 4.3.3, toolchain Retro68 locale (GCC 12.2.0 m68k, Rez, libhfs, hfsutils). Banc : Snow v1.5.0 par `snow-runner` du dépôt Mamba (révision `6c3ac65`), lancé par [snow-install.sh](../prototypes/install-test/snow-install.sh) ; Macintosh Plus de 4 Mo, ROM `4D1F8172`, System 6.0.8 en anglais avec son Finder ; Installer 4.0.3 français (System 7.5) du corpus de l'utilisateur. Révision du projet : `086aba8` et les changements que décrit cette note. Statut : compilé et exécuté sur l'hôte ; scripts exécutés en émulation ; rien n'a été essayé sur matériel. Date : 1er novembre 2026. Étape A7, première partie, de [ROADMAP.md](../ROADMAP.md).

## Objet

Installer des ressources dans le fichier System de la cible sans jamais remplacer une ressource plus récente : le profil P2 du plan. Le besoin vient du kit réseau de Mamba : un driver Ethernet et les ressources d'AppleTalk vont dans le System. Le profil est écrit et essayé ici sur des ressources de test, écrites pour le projet ; le kit de Mamba est la partie suivante de l'étape.

## Besoin

Constaté dans les fichiers de NSI 1.4.5 et du DaynaPORT Installer 7.5.3, lus sur des copies des images de l'utilisateur :

| Ressource | Fichier | Place de la version | Valeur |
| --- | --- | --- | --- |
| `DRVR` 62 `.ENET0` | Network Resources SCSI/Link (Dayna) | quatre octets après le nom du driver, à l'octet pair suivant | `$01228000` (1.2.2) |
| `DRVR` 9 `.MPP`, 10 `.ATP`, 40 `.XPP`, 126 `.DSP` | AppleTalk (NSI) | même place | `$3A148000` pour `.MPP` |
| `INIT` 18, `atlk` 1 et 3, `lmgr` 0, `AINI` 30, 30000 et 32000, `ltlk` 1 et 3 | AppleTalk et Network Resources (NSI) | octet 8, le mot de l'octet 6 valant 8 | `$3A108000` pour `INIT` 18 |
| `ltlk` 0, 2, 4 et 5, `iopc` 127 et 128 | Network Resources (NSI) | aucune | — |

Les drivers d'AppleTalk écrivent leur version majeure en binaire (`$3A`, 58) et non en BCD comme la ressource `vers` du fichier (`$58`) : une version de ressource ne se compare qu'à une version lue de la même façon.

Les scripts d'Apple ne comparent jamais la version d'une ressource : les 21 `inra` du script de System 7.5 ont toutes un `invc` nul, et ceux de NSI et de Dayna, au format 3.4, n'ont pas ce champ. Le script de Dayna supprime tout `DRVR` nommé `.ENET0`, quel que soit son ID, puis copie le `DRVR` 62 par ID ; aucun composant du kit ne possède de ressources.

## Contrat

Tranché par l'utilisateur le 1er novembre 2026, sur le modèle des décisions A0 pour les fichiers ([PLAN.md](../PLAN.md), § 3) :

| Situation | Installation standard | Installation personnalisée |
| --- | --- | --- |
| Ressource absente | installée | proposée |
| Ressource plus ancienne | remplacée | proposée |
| Ressource de même version | non réinstallée, « à jour » | proposée pour réparation |
| Ressource plus récente | conservée, sans message | non proposée |
| Ressource présente, version illisible | conservée, message à l'écran | non proposée |
| ID pris par une ressource d'un autre nom | rien n'est installé, message à l'écran | non proposée |

L'utilisateur a demandé de garder les ressources possédées dans le profil, bien qu'aucun composant du kit n'en ait.

## Kit

Une clé `resources` par paquet ([schéma](../schema/v1/macinstaller.schema.json)) :

```yaml
packages:
  - name: Test Driver
    resources:
      - { type: DRVR, id: 62, name: .MItst, source: Test Resources.bin, version: after-driver-name, by-name: true }
  - name: Test Header
    resources:
      - { type: MIhd, id: 128, source: Test Resources.bin, version: in-header }
```

- La ressource va dans le System du dossier système de la cible (`special-macs:System`), qui doit exister ; elle garde son type, son ID et son nom ; sans `name`, elle n'en a pas.
- `version` dit où elle porte sa version : `after-driver-name` ou `in-header`, les deux places constatées plus haut.
- `by-name` : la ressource installée est celle de ce nom, quel que soit son ID ; elle est supprimée avant la copie, comme chez Dayna.
- InstallerScript refuse une source qui ne porte pas la ressource, une ressource d'un autre nom, une version illisible dans la source, `by-name` sans nom, une même ressource deux fois.

Un fichier qui ne porte que des ressources garde sur le disque de distribution le nom de son en-tête MacBinary.

## Script

Pour chaque ressource, le `.r` donne trois constantes : taille, taille des ressources qu'elle possède, version lue dans la source. Les ressources possédées sont celles des IDs `$C000 + code du type × $800 + ID × $20` à `+ 31`, pour un `DRVR`, `WDEF`, `MDEF`, `CDEF`, `PDEF` ou `PACK` d'ID 0 à 63 (Inside Macintosh I-109) : l'Installer les copie avec leur propriétaire, et la taille de l'atome les compte.

| Ressource du script | Rôle |
| --- | --- |
| `intf` 1 | `special-macs:System`, sans contrôle du type ni du creator (`ZSYS` sous System 6, `zsys` sous System 7) |
| `inra` 2000 et suivants | copie par ID : `copy`, `leaveAloneIfNewer`, `tgtRequired`, `byID`, et `nameMustMatch` quand la ressource a un nom ; version de la source ; `invc` 1 ou 2 selon la place |
| `inra` 3000 et suivants | pour `by-name` : suppression de la ressource de ce nom, avec la pièce source vide des suppressions d'Apple (`deleteWhenInstalling`, `tgtRequired`, `ignoreProtection`, `nameMustMatch`, sans `byID`) |
| `invc` 1 et 2, `infn` 1 et 2 | fonctions de version `driverVersion` et `headerVersion` |
| `infn` 2000 et suivants | une copie de `checkResource` par ressource |
| `inrf` 2000 et suivants | quatre par ressource, vers sa copie de `checkResource` ; le refCon donne la question : 1 ID pris, 2 version illisible, 3 plus récente, 4 à jour |

Un paquet qui porte des ressources force le redémarrage (`forceRestart`), que l'Installer ne demande que si le System actif est la cible.

Règles : le framework 765 pose quatre faits par ressource (`checkRuleFunction`). En installation standard, l'ensemble du paquet s'arrête, dans l'ordre, sur un fichier sans `vers`, un ID pris (message), une version illisible (message), « à jour » si tout l'est, plus récent compris (message), puis sur une ressource remplacée par nom plus récente (sans message : la suppression par nom l'emporterait sur la protection de l'atome, et le paquet n'est pas ajouté, même si d'autres de ses composants sont plus anciens). Une ressource plus récente qui n'est pas remplacée par nom laisse le paquet s'ajouter quand un autre de ses composants est périmé : son atome la garde, comme un fichier. En installation personnalisée, le paquet n'est listé que si aucune de ses ressources n'est plus récente, illisible ou d'ID pris.

## Code 68000

[functions/resource-functions.c](../functions/resource-functions.c), et la partie qui n'appelle pas le Macintosh, [functions/resource-version.h](../functions/resource-version.h), compilée aussi dans les tests de l'hôte :

- `driverVersion` et `headerVersion`, fonctions de version : elles lisent la ressource cible par les rappels de l'Installer (`GetTargetDataEOF`, `SetTargetDataPos`, `ReadTargetData`, sélecteurs 25, 23 et 34), comme le guide le demande pour un atome de ressource, et rendent `$FFFFFFFF` quand la version ne se lit pas ;
- `checkResource`, fonction de règle : elle ouvre en lecture le fork de ressources du fichier « System » du dossier béni de la cible (`PBHGetVInfo`, `PBHOpenRF`) et parcourt sa carte par le File Manager, sans toucher aux fichiers ouverts du Resource Manager, le System actif compris ; elle cherche la ressource par ID et, pour `by-name`, par nom.

Une fonction de règle ne reçoit qu'un refCon ; ce qu'elle doit chercher est donc écrit dans son code : un bloc de paramètres, signé `'MIrc'` et déclaré `volatile` pour que le compilateur ne se serve pas des valeurs qu'il y voit. InstallerScript écrit une copie du code par ressource, son bloc rempli.

Compilation par le CMake du projet, avec le GCC de Retro68 : `-mpcrel` rend relatives au PC toutes les références au code et aux constantes, si bien que le code tourne où l'Installer le charge ; `-ffixed-d2` laisse D2 libre, que le compilateur C d'Apple laisse changer aux rappels ; `-ffunction-sections` et `--gc-sections` ne gardent que le point d'entrée lié (`-e`). Le code est intégré à InstallerScript sous forme de tableaux d'octets, comme le schéma. Tailles : 490 octets pour chaque fonction de version, 2 086 pour `checkResource`. Le désassemblage ne montre aucune adresse absolue ; les appels système sont les pièges `_Read`, `_HGetVInfo`, `_HOpenRF` et `_Close`.

## Contrôles du script compilé

`--check` et la publication d'un script refusent désormais, en plus des contrôles du profil P1 :

- un `inra` qui copie sans `leaveAloneIfNewer`, ou dont l'`invc` n'appelle pas l'une des deux fonctions de version de l'outil, comparées octet pour octet ;
- un `inrf` dont le code n'est pas une copie de `checkResource` (identique hors du bloc), ou dont la question est inconnue ;
- règle 4 : le bloc d'une copie de `checkResource` doit lire la ressource (type, ID, nom), la place et la version qu'un `inra` copie et compare ;
- la règle 2 compte aussi les `inra` qui comparent leur version.

## Tests sur l'hôte

| Test | Ce qu'il vérifie |
| --- | --- |
| `unit-tests` | lecture de la version après des noms de driver de longueur paire et impaire, dans un en-tête, et refus des ressources trop courtes ; recherche par ID et par nom dans un fork construit par le test, fork vide, fork tronqué ; bloc de `checkResource` écrit puis relu, code modifié refusé ; noms et attributs lus par la couche commune |
| `templates` | `inra` format 1, `invc` et `inrf` compilés par `InstallerScriptTypes.r` identiques aux octets du codec ; les 21 `inra` du script de System 7.5 recompilés à l'identique |
| `script` | kit de ressources : atomes, tailles avec la ressource possédée, `invc`, `inrf`, frameworks ; six kits fautifs refusés ; sept variantes fautives du script refusées par `--check` |

`ctest` : 5 tests sur 5. Le disque de distribution du kit de test est écrit par MakeInstaller sans changement de l'outil.

## Essais sous Snow

### Méthode

[mkkit-p2.py](../prototypes/install-test/mkkit-p2.py) construit le kit de test, son script et son disque de distribution par InstallerScript et MakeInstaller, puis une cible « Cible » de 2 Mo par cas. Le kit compte six paquets, tous de ressources pour le System :

| Paquet | Ressources (version de la source) |
| --- | --- |
| Test Driver | `DRVR` 62 `.MItst` 2.0, remplacé par nom, et le `'STR '` -14400 qu'il possède |
| Other Driver | `DRVR` 61 `.MInbn` 2.0 |
| Test Header | `'MIhd'` 128 1.5, version dans l'en-tête, sans nom |
| Pair A | `DRVR` 60 `.MIpa` 2.0 et `'MIhd'` 129 1.5 |
| Pair B | `DRVR` 59 `.MIpb` 2.0 et `'MIhd'` 130 1.5 |
| Big Header | `'MIhd'` 131 1.5, de 20 000 octets |

Chaque cible porte un dossier système béni avec le System et le Finder de l'image de System 6.0.8 de l'utilisateur, copiés à chaque construction ; `Rez -a` y ajoute les ressources du cas, puis l'en-tête MacBinary reprend les drapeaux du Finder et les dates du System d'origine. Commandes, depuis le dossier du projet :

```bash
python3 -I prototypes/install-test/mkkit-p2.py build "<Installer 4.0.3.bin>" <dossier> \
    absent older same newer damaged mixed unreadable taken byname nosystem full
DIST=<dossier>/kit/dist.hda SECONDS_RUN=170 bash prototypes/install-test/snow-install.sh <dossier>/<cas> "<Installer 4.0.3.bin>" s \
    --double-click 471,180,42000 --double-click 134,155,55000 --screenshot-at 100000 --click 245,285,105000 \
    --screenshot-at 112000 --click 406,290,115000 --screenshot-at 130000 --screenshot-at 138000 \
    --click 377,252,140000 --screenshot-at 165000
python3 -I prototypes/install-test/mkkit-p2.py read <dossier>/<cas>/run-s/scsi1.img <dossier>/<cas>/run-s
```

Le Finder ouvre le disque du kit, puis l'Installer ; « Lecteur » choisit Cible, « Installer » installe, « Quitter » ferme. En installation personnalisée (`SECONDS_RUN=180`), après « Lecteur » : `--drag 134,63,134,84,110000 --screenshot-at 118000 --click 38,98,120000 --screenshot-at 124000 --click 406,290,126000 --screenshot-at 145000 --click 377,252,155000 --screenshot-at 170000`, qui passe en installation personnalisée et coche le premier paquet de la liste. Sur le disque de démarrage (`SECONDS_RUN=240`, cible relue dans `scsi0.img`), sans « Lecteur » : `--click 406,290,105000 --screenshot-at 125000 --screenshot-at 145000 --click 377,252,150000 --screenshot-at 175000 --screenshot-at 235000`. Chaque `snow-runner` sort avec le code 0, par fin de délai.

### Mise au point

Trois écarts sont apparus au premier passage et ont été corrigés avant la matrice ci-dessous :

| Observé | Cause, établie par un essai de contrôle | Suite |
| --- | --- | --- |
| « Le logiciel système requis pour cette installation est absent de "Cible" », avec un System dans un dossier béni | le dossier n'avait pas de Finder : le même disque avec le Finder passe | les cibles portent le Finder, comme un vrai dossier système |
| « Le script "" est endommagé » au clic sur « Installer » | l'`inra` de `'MIhd'` 128, sans nom, avec `nameMustMatch` : le paquet « Other Driver » seul s'installe, « Test Header » seul échoue, et passe sans `nameMustMatch` | InstallerScript ne pose `nameMustMatch` que pour une ressource nommée |
| Cible absente du bureau, aucun clic utile | sans un seul bloc libre, le Finder ne monte pas le disque, faute de pouvoir écrire son fichier Desktop | le cas « disque plein » laisse 10 Ko libres, et le kit porte une ressource de 20 Ko |

Le premier passage plaçait aussi la règle « plus récente, remplacée par nom » avant la règle « à jour » : « Test Driver » ne disait rien quand les autres paquets se disaient à jour. L'ordre a été inversé.

### Installation standard sur la cible inactive

| Cas | Cible avant | Écran, puis « Installer » | Cible après |
| --- | --- | --- | --- |
| absent | aucune ressource de test | les six descriptions | les neuf ressources, dont la ressource possédée et celle de 20 Ko |
| older | `DRVR` 62, 61, `'MIhd'` 128 en 1.0, ressource possédée « owned 1.0 » | les six descriptions | tout à la version du kit, ressource possédée « owned 2.0 » |
| same | versions du kit | « … is up to date. » pour les trois paquets présents, descriptions des trois autres | les trois premiers inchangés, les trois autres installés |
| newer | les mêmes en 3.0 | « … is up to date. » pour les trois paquets présents | les 3.0 conservées, les autres paquets installés |
| mixed | `DRVR` 60 3.0 et `'MIhd'` 129 1.0 ; `DRVR` 59 1.0 et `'MIhd'` 130 3.0 | les six descriptions | **`DRVR` 60 3.0 conservé**, `'MIhd'` 129 en 1.5 ; `DRVR` 59 en 2.0, **`'MIhd'` 130 3.0 conservé** ; aucun dialogue |
| unreadable | `DRVR` 62 et 61 sans version, `'MIhd'` 128 sans en-tête | trois messages « … without a readable version: … is left as it is. » (capture) | les trois inchangées, les autres paquets installés |
| taken | `DRVR` 62 et 61 nommés `.Other`, `'MIhd'` 128 nommée « Foo » | trois messages « Another … is in the System: … is left out. » (capture) | les trois inchangées, les autres paquets installés |
| byname | `DRVR` 63 `.MItst` 1.0 et le `'STR '` -14368 qu'il possède | les six descriptions | `DRVR` 63 et `'STR '` -14368 retirés ; `DRVR` 62 2.0 et `'STR '` -14400 posés |
| nosystem | aucun dossier système | les six descriptions ; « Installer » : « Le logiciel système requis pour cette installation est absent de "Cible" » | rien n'est écrit |
| full | aucune ressource, 10 Ko libres | les six descriptions ; « Installer » : installation impossible faute de place, « 23 Ko requis, 0 Ko disponibles » (capture) | rien n'est écrit |

Après chaque installation, « Quitter » ramène au Finder ; aucun dossier « Installer Temp » ne reste sur Cible.

![Cas taken : trois paquets laissés de côté, leur ID étant pris.](captures/16-id-pris.png)

*Cas taken : trois paquets laissés de côté, leur ID étant pris.*

![Cas unreadable : trois paquets laissés tels quels, leur version étant illisible.](captures/16-version-illisible.png)

*Cas unreadable : trois paquets laissés tels quels, leur version étant illisible.*

![Cas full : l'Installer refuse faute de place, avant toute écriture.](captures/16-disque-plein.png)

*Cas full : l'Installer refuse faute de place, avant toute écriture.*

### Installation personnalisée

| Cas | Liste | Paquet coché, puis « Installer » | Cible après |
| --- | --- | --- | --- |
| damaged : `DRVR` 62 2.0, de 37 octets au lieu de 30 | les six paquets, « Test Driver » compris | « Test Driver » | `DRVR` 62 réparé : 30 octets, version 2.0 |
| newer | « Pair A », « Pair B », « Big Header » seulement (capture) | « Pair A » | les 3.0 conservées, `DRVR` 60 et `'MIhd'` 129 posés |

![Installation personnalisée sur la cible plus récente : les trois paquets plus récents ne sont pas proposés.](captures/16-personnalisee-plus-recente.png)

*Installation personnalisée sur la cible plus récente : les trois paquets plus récents ne sont pas proposés.*

### Disque de démarrage

La cible est le disque de démarrage « System 6.0.8 », que l'Installer propose de lui-même ; son System ne porte aucune ressource de test.

| Disque | Écran après « Installer » | Résultat |
| --- | --- | --- |
| image d'origine, 458 Ko libres | installation impossible faute de place, « 458 Ko disponibles », « 599 Ko sont nécessaires » (capture) | rien n'est écrit |
| copie sans les pilotes LaserWriter, Personal LaserWriter SC, LQ AppleTalk ImageWriter et LQ ImageWriter, 872 Ko libres | « L'installation a réussi. Faites redémarrer votre Macintosh… », seul bouton « Redémarrer » (capture) | redémarrage : le journal de l'émulateur montre un second démarrage de la ROM, le Finder revient ; les neuf ressources sont dans le System |

Après le redémarrage, le dossier système porte un dossier « Installer Temp », qui contient l'ancien System, et un fichier « Installer Cleanup » de type `INIT` et de creator `kajr`. Un second démarrage de la même copie, 90 secondes jusqu'au Finder, les laisse en place.

Révisé : ces essais arrêtaient l'émulateur sans démonter le disque. Rejoué avec « Shut Down » après le redémarrage, le cas ne laisse ni « Installer Temp » ni « Installer Cleanup » : le ménage fait au démarrage restait dans le cache du volume ([note 17](17-dossiers-speciaux-et-system-7.md)).

![Disque de démarrage : il faut la place d'un System entier.](captures/16-demarrage-place.png)

*Disque de démarrage : il faut la place d'un System entier.*

![Disque de démarrage : l'installation réussie demande un redémarrage.](captures/16-demarrage-redemarrer.png)

*Disque de démarrage : l'installation réussie demande un redémarrage.*

## Enseignements

- **Exécuté en émulation.** Un `inra` format 1 copie une ressource dans le System d'une cible inactive et du disque de démarrage, avec les ressources qu'elle possède ; il remplace aussi celles d'une version plus ancienne.
- **Exécuté en émulation.** Les deux fonctions de version, appelées par l'Installer par `ReadTargetData`, gardent une ressource plus récente au niveau de l'atome, sans dialogue, même quand la règle a ajouté le paquet (cas mixed).
- **Exécuté en émulation.** `checkResource` lit le System de la cible, inactive ou active, par le dossier béni de son volume : à jour, version illisible et ID pris sont reconnus, et le paquet reste de côté avec son message. L'installation personnalisée masque les paquets plus récents et propose ceux de même version, qu'elle répare.
- **Exécuté en émulation.** La suppression par nom, suivie de la copie de la ressource de même nom, est acceptée par l'Installer 4.0.3 ; la ressource supprimée emporte celles qu'elle possède.
- **Exécuté en émulation.** L'Installer 4.0.3 juge un script endommagé quand un `inra` demande, par `nameMustMatch`, une ressource sans nom.
- **Exécuté en émulation.** Sans System, ou sans Finder à côté du System, `tgtRequired` arrête l'installation par une alerte, avant toute écriture ; sur un disque trop plein aussi.
- **Exécuté en émulation.** Pour changer le System actif, l'Installer demande la place d'un System entier (599 Ko pour un System de 575 Ko) et redémarre le Macintosh ; « Installer Cleanup » retire ensuite « Installer Temp » au démarrage (révisé par la [note 17](17-dossiers-speciaux-et-system-7.md)).

## Limites

- Plus et System 6.0.8 seulement : ni System 7, où le System est de type `zsys` et le nettoyage d'« Installer Temp » peut différer, ni SE/30, ni matériel. System 7.0.1, 7.5.3 et Mac OS 8.1 sont essayés dans la [note 17](17-dossiers-speciaux-et-system-7.md).
- Ressources de test seulement : aucun composant réel, ni le driver de Dayna ni AppleTalk ; c'est la partie suivante d'A7, avec le manifeste du kit de Mamba.
- Non essayés : un paquet dont une ressource remplacée par nom est plus récente et un autre composant plus ancien (le paquet est laissé de côté, sans message) ; l'installation personnalisée des cas unreadable et taken ; un System présent mais illisible pour `checkResource` ; une ressource protégée (`resProtected`).
- Le contenu d'« Installer Temp » n'a été relu qu'au premier niveau.
- Chaque cas a tourné une fois, avec des clics à instants fixes ; chaque résultat a été vérifié par la relecture de la cible après la sortie de l'Installer.

## Révisions

| Date | Révision |
| --- | --- |
| 1er novembre 2026 | Rédaction. |
| 1er novembre 2026 | « Installer Temp » et « Installer Cleanup » restaient par un défaut du banc, qui ne démontait pas le disque : correction et renvoi vers la note 17. |
| 4 novembre 2026 | Schéma déplacé dans `schema/v1/`, à sa version 1.0. |
