# 22 · Installer 4.0, mémoire du Plus, plusieurs scripts et disque sans System

[English](en/22-installer-4-memory-and-targets.md) · [Index des notes](README.md)

Hôte : macOS, toolchain Retro68 locale (Rez, libhfs, hfsutils). Banc des notes 16 et 17 : Snow v1.5.0 par `snow-runner` du dépôt Mamba, à la révision `6c3ac65` plus l'option `--ram` décrite ici (non commitée dans ce dépôt). Machines :
- Macintosh Plus, ROM `4D1F8172`, de 1, 2 ou 4 Mo, en System 6.0.8 anglais ou 6.0.7 de la matrice de Mamba ;
- SE/30 de 8 Mo en System 7.0.1 anglais.

Installers du corpus de l'utilisateur : 4.0.3 français (System 7.5) et 4.0 français (System Update 3.0). Révision du projet : `c396b07`. Statut : exécuté en émulation ; rien n'a été essayé sur matériel. Date : 1er novembre 2026.

## Objet

Cinq questions restaient ouvertes au § 13 de [PLAN.md](../PLAN.md) : 1, 4, 6, 7 et 8. Les quatre premières se tranchent par un essai. La huitième appelle une décision sur le kit : cette note en fait l'étude, puis décrit la règle retenue.

## Question 7 : « Installer Temp » sous System 6.0.7

La [note 09](09-paquets-dialogue-et-invc.md) avait trouvé, sur un Plus en 6.0.7, un dossier «  Installer Temp » resté sur la cible, avec le fichier remplacé. L'Installer y remplaçait le Finder, et le disque était relu sans avoir été démonté. Les notes 16 et 17 ont montré qu'un tel dossier n'est parfois qu'une suppression restée dans le cache du volume.

Essai : Plus de 4 Mo en System 6.0.7, Installer 4.0.3 lancé depuis le vrai Finder et le disque de distribution du contrat A0, cible avec Payload 1.0. On installe, on quitte, puis « Shut Down », qui démonte tous les disques.

```bash
SYSTEM=<image de System 6.0.7> DIST=<dist.hda> SECONDS_RUN=200 bash prototypes/install-test/snow-install.sh <cas> - s \
    --double-click 472,243,45000 --double-click 119,125,58000 --click 245,285,112000 --click 406,290,118000 \
    --click 377,252,145000 --drag 185,9,185,123,160000 --screenshot-at 170000
```

Sous 6.0.7, le disque du kit est en (472, 243) et sa fenêtre s'ouvre plus bas que sous 6.0.8 : l'Installer est en (119, 125). Le premier passage, aux positions de 6.0.8, a manqué l'Installer ; c'est le second qui compte.

Résultat : « L'installation a réussi », puis l'écran d'extinction. La cible relue contient Payload 2.0 et Notes. Il n'y a ni «  Installer Temp » ni « Dossier Système ».

Le constat de la note 09 venait donc du banc, comme celui de la note 16. Question close.

## Question 4 : la même chose avec l'Installer 4.0

`invs` permettrait d'exiger l'Installer 4.0.3. Il ne sert que si une autre version 4.x exécute mal nos scripts. L'Installer 4.0 du corpus est de la même famille (creator `kajr`, format 4) : le Finder lui ouvrirait nos scripts.

Essai : les disques de distribution sont refaits par MakeInstaller avec l'Installer 4.0 (`--installer "<Installer 4.0.bin>"`), scripts inchangés. La matrice est rejouée comme dans la note 17, sur SE/30 en 7.0.1, plus un cas sur le Plus en 6.0.8.

| Cas | Résultat avec l'Installer 4.0 |
| --- | --- |
| Contrat A0, standard : sans `vers`, Payload 1.0, 2.0, 3.0 | Payload laissé, remplacé, laissé (2.0 et 3.0) ; Notes installé : comme la 4.0.3 |
| Contrat A0, personnalisée : Payload 2.0 et 3.0 | réparation proposée et faite pour 2.0 ; Payload absent de la liste pour 3.0 |
| Ressources du System (P2), standard : absent, older, same, newer, mixed, unreadable, taken, byname | mêmes ressources relues que la 4.0.3, octet pour octet ; mêmes messages (taken relu à l'écran) |
| P2, nosystem | même alerte « Le logiciel système requis… est absent de "Cible" » |
| P2, personnalisée : damaged, newer | réparation de `DRVR` 62 ; seuls les paquets non plus récents proposés |
| Écran d'accueil, fiche d'un paquet, `min-system` | l'écran noir et blanc, la fiche complète et le message sur une cible 6.0.7 s'affichent comme avec la 4.0.3 |
| Plus en 6.0.8, Payload 1.0 | Payload 2.0 et Notes installés |

Une seule différence apparaît. L'Installer 4.0 donne aux fichiers installés une date de modification à l'heure de l'installation (« 2026-10-16 12:01:09 » à l'horloge émulée), et au fichier remplacé la date de création de la source (1995). La 4.0.3 gardait les deux dates de la source pour un fichier ajouté, et les dates de la cible pour un fichier remplacé (notes 10 et 13). Les versions, elles, ne changent pas.

Décision proposée : pas d'`invs`. Nos scripts protègent par les versions, que les deux Installer respectent ; un `invs` 4.0.3 n'apporterait qu'un refus sous la 4.0.

## Question 6 : un Plus de 1 ou 2 Mo

Constaté dans les sources : la ressource `SIZE` -1 de l'Installer 4.0.3 demande 800 Ko, au minimum comme de préférence.

Banc : `snow-runner` prend maintenant `--ram Ko`, parmi les tailles que Snow admet pour le modèle (1024, 2048 ou 4096 Ko pour un Plus) ; une autre valeur est refusée avec la liste. `snow-install.sh` la passe telle quelle. Vérifié : la variable système MemTop ($108), relue par `--dump 108,4`, vaut $100000, $200000 et $400000.

Essai : Plus en System 6.0.8, depuis le vrai Finder, sans MultiFinder, installation standard sur Cible.

| Mémoire | Contrat A0, Payload 1.0 | Ressources du System (P2), absent, script de 24,9 Ko |
| --- | --- | --- |
| 1 Mo | Payload 2.0 et Notes installés | les neuf ressources installées ; « L'installation a réussi » |
| 2 Mo | idem | idem |

L'Installer 4.0.3 fonctionne donc sur un Plus de 1 Mo, avec le plus gros de nos scripts. Question close pour ce banc.

## Question 1 : plusieurs scripts

Essai : le disque du kit des dossiers reçoit un second script (« Kit Script », du contrat A0) à côté de « Folder Kit Script ». L'Installer est lancé depuis son icône, sur SE/30 en 7.0.1.

- Une alerte apparaît : « Le programme Installation a détecté 2 scripts sur le disque "Folder Kit". Ouvrez le script d'installation désiré. », avec « Quitter » et « Choisir » (capture).
- « Choisir » ouvre le dialogue d'ouverture standard sur ce disque, qui liste les deux scripts (capture).
- Le script choisi s'ouvre ensuite comme d'habitude.

C'est ce que décrit le guide. Un double-clic sur un script l'ouvre directement. MakeInstaller ne met qu'un script par disque : la question ne touche que l'utilisateur qui en rassemble plusieurs. Question close.

![Deux scripts à côté de l'Installer : il demande lequel ouvrir.](captures/22-deux-scripts.png)

*Deux scripts à côté de l'Installer : il demande lequel ouvrir.*

![Le dialogue d'ouverture, après « Choisir ».](captures/22-choisir-un-script.png)

*Le dialogue d'ouverture, après « Choisir ».*

## Question 8 : où installer

### Ce qui se passe aujourd'hui

- Au lancement, l'Installer propose le disque de démarrage, puis le disque SCSI 0, puis les autres ; « Lecteur » en change (notes 09 et 14).
- Il installe sans difficulté dans le System actif.
  - **Ressources du System :** il en écrit une copie, demande la place d'un System entier, puis fait redémarrer ; au démarrage suivant, « Installer Cleanup » retire l'ancien System (notes 16 et 17).
  - **Disque de démarrage :** sous 7.5.3, il fait d'abord quitter les autres applications (note 17).
  - Le risque d'écrire dans le System qui tourne est donc pris en charge par l'Installer lui-même.
- Exécuté en émulation, essai nouveau : sur un disque **sans System**, un kit d'extensions ne refuse rien. L'Installer crée un dossier « Dossier Système », au nom de sa propre langue. Il y range tous les fichiers à plat, extensions comprises, comme pour une cible en System 6. Ce dossier n'est le System Folder de rien : une extension placée là ne sera jamais chargée.

### Les cas, et s'ils ont du sens

| Cas | Exemple | Utile ? |
| --- | --- | --- |
| Peu importe le disque | une application, des documents | oui : le comportement actuel |
| Le System Folder doit exister | extensions, tableaux de bord, ressources du System | **oui** : sans lui, l'Installer crée un « Dossier Système » inutile, constaté ci-dessus. Les ressources du System le demandent déjà (`tgtRequired`, note 16) ; les fichiers des dossiers spéciaux, non |
| Seulement le disque de démarrage | un kit dont les règles choisissent selon la machine qui tourne (`checkGestalt` : modèle, processeur, carte) | parfois : installé ailleurs, il conviendrait à la machine du moment, pas à celle qui démarrera ce disque. Les règles de Mamba choisissent d'après le System de la cible, pas d'après la machine : sans objet pour ce kit |
| Jamais le disque de démarrage | un composant que l'Installer ne sait pas remplacer à chaud | rarement avec l'Installer 4 : il remplace à chaud fichiers et System. Le besoin venait des Installer 3.x, qui ne pouvaient pas mettre à jour le System actif |
| L'Installer doit tourner depuis son propre disque | les mises à jour de System 6 d'Apple : démarrer sur la disquette « Installation », puis installer sur le disque dur | non pour nous : il faut un disque de distribution démarrable, que MakeInstaller ne fait pas. L'intérêt était un démarrage propre, sans extension |
| Pas sur une disquette | un kit trop gros, ou réservé aux disques durs | possible, par `checkTgtVolSize`, et sans code ; la place libre est déjà vérifiée par l'Installer |

### Décision

L'utilisateur a retenu le point le plus utile, sans clé dans le kit : le script détecte seul qu'un paquet a besoin d'un System. Les cas restreints (disque de démarrage seulement, jamais lui, Installer lancé depuis son propre disque, pas de disquette) ne sont pas proposés.

Un paquet a besoin d'un System sur la cible quand l'un de ses fichiers va ailleurs qu'à la racine (`folder` autre que `target-disk`), ou quand il a des ressources pour le System. La décision est prise paquet par paquet : une application à la racine s'installe encore sur un disque de données. InstallerScript écrit :
- dans le framework global 765, le fait `kTargetSystem`, déjà employé par `min-system` (note 21) : la cible a un fichier System, lu par `checkFileRsrcForkExists` sur `special-macs:System` ;
- en installation standard, en tête de l'ensemble de chaque paquet concerné, la règle « pas de `kTargetSystem` », avec le message « <paquet> goes in the System Folder, which the target disk lacks: <paquet> is left out. » ;
- en installation personnalisée, la condition `kTargetSystem` avant d'ajouter le paquet à la liste.

Le message passe par `addUserDescription`, comme ceux des fichiers à jour ou sans version : le bouton « Installer » reste actif pour les autres paquets. Les ressources gardaient déjà `tgtRequired`, qui refuse plus tard par une alerte ; la règle les écarte maintenant dès l'écran.

`tests/check-script.py` vérifie le fait et les règles, sur le kit de fichiers (Notes, dans les tableaux de bord) et sur le kit de ressources. `ctest` : 5 tests sur 5 réussis.

Exécuté en émulation, SE/30 en System 7.0.1, depuis le vrai Finder :

| Kit, cible | Écran | Cible après |
| --- | --- | --- |
| « Mixed Kit » (Payload à la racine, une extension), disque sans System | « Payload 2.0 » et « Extension goes in the System Folder, which the target disk lacks: Extension is left out. » (capture) | Payload seul, pas de « Dossier Système » |
| idem, installation personnalisée | Payload seul dans la liste | Payload seul |
| idem, cible en System 7.0.1 | « Payload 2.0 », « An extension » | Payload, et l'extension dans Extensions |
| kit des dossiers de la note 17, disque sans System | le message seul ; « Installer » ne fait rien | rien d'écrit |

![Un paquet d'extension laissé de côté sur un disque sans System, l'autre paquet installé.](captures/22-sans-system.png)

*Un paquet d'extension laissé de côté sur un disque sans System, l'autre paquet installé.*

## Limites

- Installer 4.0 : un seul passage par cas, sur SE/30 en 7.0.1 surtout ; un cas sur le Plus. Les autres versions 4.x (4.0.1, 4.0.2) n'ont pas été essayées : le corpus ne les a pas.
- Mémoire : Plus en 6.0.8 seulement, sans MultiFinder ; pas d'essai de 1 Mo sous System 7, ni sur matériel.
- Question 7 : un passage sous 6.0.7 ; la langue du Finder de cette image n'a pas été relue.
- Question 8 : seule la règle du System Folder est faite ; elle est essayée sous 7.0.1 seulement. Les cas restreints restent une étude.

## Révisions

| Date | Révision |
| --- | --- |
| 1er novembre 2026 | Rédaction. |
| 1er novembre 2026 | Question 8 : règle du System Folder retenue par l'utilisateur, faite et essayée ; pas de clé `destination`. |
| 3 novembre 2026 | Titre : les sujets de la note plutôt que « Questions ouvertes ». |
