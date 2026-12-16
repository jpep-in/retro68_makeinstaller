# 09 · Paquets parents, atomes partagés, dialogue de version et `invc`

[English](en/09-packages-and-invc.md) · [Index des notes](README.md)

Banc : Snow v1.5.0 par `snow-runner` du dépôt Mamba (révision `6c3ac65`) ; Macintosh Plus de 4 Mo, ROM `4D1F8172`, System 6.0.8 en anglais (volume « System 6.0.8 ») pour la plupart des essais ; System 6.0.7 sur Plus, System 6.0.8 et 7.0.1 sur SE/30 pour quelques-uns ; Installer 4.0.3 français (System 7.5) du corpus ; Retro68 GCC 12.2.0 pour le code 68000. Statut : exécuté sur l'hôte et en émulation ; rien n'a été essayé sur matériel. Date : 31 octobre 2026. Étape A2 de [ROADMAP.md](../ROADMAP.md).

## Objet

Vérifier les points du contrat de protection que la [note 08](08-format-4-et-comparaison-par-version.md) laissait ouverts :

- un paquet parent qui regroupe un composant plus ancien et un composant plus récent que la cible ;
- un atome partagé par un paquet masqué et un paquet visible ;
- une suppression liée à un composant que l'Installer conserve ;
- le dialogue « Newer, Older or Cancel » de l'installation personnalisée et ses trois réponses ;
- un `invc` réel, et son comportement quand la version de la cible est illisible ;
- une fonction de règle (`checkRuleFunction`) qui retire le paquet dans ce cas.

## Méthode

[prototypes/install-test/mkkit-a2.py](../prototypes/install-test/mkkit-a2.py) construit chaque cas : fichiers sources, script `kajr`, disque cible « Cible » de 800 Ko qui contient déjà certains fichiers. Les fichiers sources sont en version 2.0 et créés le 1er janvier 1995. Les atomes de fichier portent la combinaison de drapeaux du script de System 7.5 sans compression, `deleteWhenRemoving deleteWhenInstalling copy useVersProcToCompare leaveAloneIfNewer rsrcFork dataFork` (`$E093`) ; l'atome de suppression porte `deleteWhenRemoving deleteWhenInstalling rsrcFork dataFork` sans `copy` (`$C003`), comme les 112 atomes de suppression de ce script.

[prototypes/install-test/version-functions.c](../prototypes/install-test/version-functions.c) contient deux fonctions de test, liées par Retro68 en ressources de code plates (`--mac-flat`) de type `infn`, le type des exemples du SDK 4.0.3 :

- `target_version`, la fonction de l'`invc` : elle lit la version de la cible dans sa ressource `'Mvrs'` 128 et renvoie `$FFFFFFFF` si elle ne la trouve pas ;
- `payload_unreadable`, la fonction de règle : elle renvoie vrai si le fichier « Payload » de la cible existe sans ressource `'Mvrs'` lisible.

Le code n'emploie ni variable globale ni littéral en mémoire : l'entrée de Retro68 est un trampoline relatif au PC, et le désassemblage ne montre aucune adresse absolue. L'Installer appelle ces fonctions en convention C (paramètre sur la pile, résultat dans D0), celle de GCC pour le 68000.

Les essais du paquet parent, de l'atome partagé et des cas i1 à i3 ont été lancés par `run-cases.sh` au travers de `scripts/snow-bench.sh` de Mamba (code de sortie 2 à chaque fois, fin par délai, attendue). Sous System 7, ce banc place le script dans le dossier Extensions, où l'Installer ne le cherche pas. Les autres essais passent donc par [snow-install.sh](../prototypes/install-test/snow-install.sh), propre au projet : il copie l'image du System, remplace le Finder par l'Installer, met le script à côté, dans le dossier Système, copie les fichiers sources à la racine et attache la cible en SCSI 1 ; il n'emploie de Mamba que le binaire `snow-runner` (code de sortie 0, fin par délai). `run-cases.sh` passe désormais par ce lanceur. Commande type, depuis le dossier du projet :

```bash
KIT_WORK=<dossier> MKKIT=mkkit-a2.py READ="Alpha Beta Obsolete" bash prototypes/install-test/run-cases.sh \
    "<Installer 4.0.3.bin>" e "p parent"
```

`SYSTEM` (image partitionnée), `MODEL=SE30` et `CLICKS` choisissent le System, la machine et les clics. Images : System 6.0.7 et 7.0.1 de la matrice de Mamba (volume « Macintosh HD », d'où `SRC_VOLUME="Macintosh HD"` à la construction du cas) ; SE/30 avec la mémoire par défaut de Snow, ROM `97221136` et ROM vidéo de la matrice de Mamba.

## Résultats

### Paquet parent

Cas `p` : le paquet « Kit » regroupe les sous-paquets « Alpha » (copie d'Alpha et suppression d'Obsolete) et « Beta » (copie de Beta), tous `showsOnCustom`. La cible contient Alpha 3.0 (plus récent que la source), Beta 1.0 (plus ancien) et Obsolete. En installation personnalisée, le framework 766 ajoute « Kit » et n'ajoute « Alpha » seul que si Alpha est périmé (`checkFileVersion`).

| Essai | Clics | Alpha (3.0 sur la cible) | Beta (1.0) | Obsolete |
| --- | --- | --- | --- | --- |
| Installation standard | « Installer » | conservé, sans message | remplacé par 2.0 | **supprimé** |
| Personnalisée, « Plus récent » | « Kit », « Installer », « Plus récent » | conservé | remplacé par 2.0 | **supprimé** |
| Personnalisée, « Plus ancien » | « Kit », « Installer », « Plus ancien » | **remplacé par 2.0** | remplacé par 2.0 | supprimé |
| Personnalisée, « Annuler » | « Kit », « Installer », « Annuler » | conservé | conservé (1.0) | conservé |

En installation personnalisée, la liste ne montre d'abord que « Kit », replié. Déplié, il montre « Alpha » et « Beta » avec leurs cases : la règle qui juge Alpha à jour n'empêche pas l'Installer de l'ajouter sous son parent, comme l'annonce le Technical Guide (ligne 1671). « Alpha » n'apparaît pas au premier niveau, ce que la règle commandait.

![Paquet « Kit » déplié : « Alpha » apparaît malgré la règle qui le juge à jour.](captures/09-kit-deplie.png)

*Paquet « Kit » déplié : « Alpha » apparaît malgré la règle qui le juge à jour.*

Après « Installer », l'Installer affiche un dialogue avant toute écriture. Il nomme le fichier et le disque, dit que la version présente est plus récente, et propose trois boutons : « Plus récent » conserve le fichier, « Plus ancien » le remplace, « Annuler » laisse le disque intact. « Annuler » est le bouton par défaut.

![Dialogue « Plus récent, Plus ancien, Annuler », affiché avant toute écriture.](captures/09-dialogue-plus-recent.png)

*Dialogue « Plus récent, Plus ancien, Annuler », affiché avant toute écriture.*

Après remplacement, Beta garde les dates de création et de modification de l'ancien fichier (2000), comme dans les notes 07 et 08. Les installations se terminent par « L'installation a réussi » ; après « Annuler », l'Installer annonce que l'installation est annulée et que le disque est intact, ce que la relecture confirme.

### Atome partagé

Cas `s` : mêmes fichiers. Le paquet « Alpha » (copie d'Alpha et suppression d'Obsolete) et le paquet « Ensemble » (copie d'Alpha et de Beta) partagent l'atome d'Alpha. Le framework 766 ajoute « Ensemble » et n'ajoute « Alpha » que si Alpha est périmé.

La liste personnalisée ne montre qu'« Ensemble » : le paquet « Alpha » est bien masqué. Après « Ensemble » puis « Installer », le même dialogue apparaît pour Alpha, atteint par l'atome partagé. Avec « Plus récent » : Alpha conservé (3.0), Beta remplacé par 2.0, Obsolete conservé, puisqu'aucun paquet choisi ne le supprime.

### `invc` et fonction de règle

Cas `i` : « Payload » (version source 2.0) est comparé par l'`invc` 128, qui désigne la ressource de code `infn` 128 ; « Notes », sans version, est toujours installé. La ressource `vers` 1 de la cible dit l'inverse de sa ressource `'Mvrs'` 128, pour que le résultat montre laquelle l'Installer a lue. Installation standard.

| Cas | `vers` 1 de la cible | `'Mvrs'` 128 de la cible | Valeur rendue par l'`invc` | Si `vers` décidait | Observé |
| --- | --- | --- | --- | --- | --- |
| i1 | 3.0 | 1.0 | `$01008000` | conservé | **remplacé** |
| i2 | 1.0 | 3.0 | `$03008000` | remplacé | **conservé** |
| i3 | 1.0 | absente | `$FFFFFFFF` (erreur) | remplacé | **conservé** |

Notes est installé dans les trois cas, et aucune alerte n'apparaît.

Avec `--rule`, le framework de l'installation standard commence par la règle 1100 : `checkRuleFunction` appelle l'`inrf` 129 (ressource de code `infn` 129) ; si elle renvoie vrai, la règle affiche un message et n'ajoute que « Notes ». Sinon, la règle 1000 ajoute « Payload » et « Notes ».

| Cas | Cible | Comparaison de l'atome | Écran de l'installation standard | Observé |
| --- | --- | --- | --- | --- |
| i4 | `vers` 1.0, sans `'Mvrs'` | `invc` 128 | « Payload: version unreadable, left as it is. » (capture ci-dessous) | Payload conservé, Notes installé |
| i5 | `vers` 1.0, sans `'Mvrs'` | `vers` 1 (sans `invc`), qui jugerait la cible ancienne | même message | **Payload conservé**, Notes installé |

![Cas i4 : message de la fonction de règle dans l'écran de l'installation standard.](captures/09-regle-version-illisible.png)

*Cas i4 : message de la fonction de règle dans l'écran de l'installation standard.*

Le cas i5 isole la règle : sans elle, l'atome aurait remplacé la cible, comme dans le cas v3 de la note 08.

### `infs` en cible

Cas `q3` : l'atome de « Payload » désigne comme cible un `infs` de chemin `:Payload` et de date 0, comme le script 4.0 de la mise à jour 3.0, au lieu d'un `intf`. Installation standard, cible créée en 2000.

| Cas | Cible existante | Observé |
| --- | --- | --- |
| q3a | aucune | installé, `vers` 2.0 |
| q3b | `vers` 3.0 | conservé |
| q3c | `vers` 1.0 | remplacé par 2.0, malgré sa date plus récente |

L'Installer 4.0.3 accepte un `infs` en cible et compare la version de la même façon qu'avec un `intf`.

### Réinstallation, autres machines et autres Systems

Ces essais passent par le lanceur propre au projet ([snow-install.sh](../prototypes/install-test/snow-install.sh), voir « Méthode »). Installation standard du cas `p`, sauf indication.

| Essai | Machine, System | Observé |
| --- | --- | --- |
| Réinstallation (cible : disque laissé par la première installation standard) | Plus, 6.0.8 | réussie sans alerte ; Alpha 3.0 conservé, Beta 2.0 en place (à version égale, l'atome le remplace par un fichier identique, note 08, cas v4), l'atome de suppression d'un Obsolete déjà absent ne provoque aucune erreur |
| Installation standard | SE/30, 6.0.8 | identique au Plus |
| Installation standard | Plus, 6.0.7 | même résultat sur Alpha, Beta et Obsolete ; mais l'Installer a laissé sur la cible un dossier « Installer Temp », dans un « Dossier Système » qu'il a créé, avec l'ancien Beta et Obsolete (voir plus bas) |
| Installation standard | SE/30, 7.0.1 | l'Installer propose le disque de démarrage « Macintosh HD » comme destination, et non « Cible » ; « Installer » donne une alerte : le fichier source « Alpha » de ce disque serait écrasé, l'installation ne peut se poursuivre (capture ci-dessous). Rien n'est écrit. |
| Installation standard, « Lecteur » pour choisir « Cible » | SE/30, 7.0.1 | identique au Plus en 6.0.8 ; aucun « Installer Temp » restant |
| Cas i1 et i3 (`invc`), « Lecteur » | SE/30, 7.0.1 | i1 remplacé, i3 conservé, Notes installé : comme sur le Plus |

![System 7.0.1 : alerte de conflit, le fichier source serait écrasé.](captures/09-conflit-disque-source.png)

*System 7.0.1 : alerte de conflit, le fichier source serait écrasé.*

Sous System 6, l'Installer choisit d'emblée « Cible » ; sous 7.0.1, il propose le disque de démarrage. Quitter l'Installer éteint le Macintosh sous 7.0.1 et le relance sous 6.0.7 avec MultiFinder : sur ce banc, l'Installer tient la place du Finder.

### Dossier « Installer Temp »

L'Installer 4.0.3 ne supprime pas directement les fichiers qu'il remplace ou efface : il les déplace dans un dossier « Installer Temp », dont le nom commence par une espace, placé dans un dossier « Dossier Système » qu'il crée sur la cible si elle n'en a pas. Le nom de ce dossier vient de l'Installer français, même sous le System 6.0.8 anglais.

| Essai | État de la cible à la fin |
| --- | --- |
| Plus, 6.0.8, arrêt sur le dialogue de réussite, sans « Quitter » | « Dossier Système: Installer Temp » contient l'ancien Beta et Obsolete |
| Plus, 6.0.8, « Quitter » | dossiers absents |
| Plus, 6.0.7 avec MultiFinder, « Quitter », puis 100 s d'attente | dossiers toujours présents ; MultiFinder a relancé l'Installer |
| SE/30, 7.0.1, « Quitter » | dossiers absents |

Le ménage se fait donc quand l'Installer quitte. Sous 6.0.7, il n'a pas eu lieu sur ce banc ; l'essai ne dit pas si c'est le cas quand l'Installer est lancé depuis le vrai Finder.

## Enseignements

- **Exécuté en émulation.** En installation standard, `leaveAloneIfNewer` avec comparaison de version conserve un fichier plus récent sans message, quel que soit le chemin qui mène à l'atome : paquet parent, atome partagé. La combinaison de drapeaux d'Apple, qui ajoute `deleteWhenInstalling` à `copy`, ne supprime pas la cible plus récente.
- **Exécuté en émulation.** Une suppression s'exécute même quand l'Installer conserve le composant auquel elle est liée : Obsolete disparaît alors qu'Alpha reste en 3.0. Une suppression liée à la mise à jour d'un composant doit donc appartenir à un paquet que les règles n'ajoutent que si le composant sera effectivement remplacé.
- **Exécuté en émulation.** En installation personnalisée, masquer un paquet ne masque pas ses atomes : un sous-paquet `showsOnCustom` apparaît sous son parent malgré la règle, et un atome partagé est atteint par l'autre paquet. Dans les deux cas, l'Installer pose la question avant toute écriture ; « Annuler » est le choix par défaut et laisse le disque intact, mais « Plus ancien » rétrograde le fichier.
- **Exécuté en émulation.** Un `invc` lié par Retro68 en ressource `infn` plate est appelé par l'Installer 4.0.3 sur Plus (System 6.0.8) et sur SE/30 (System 7.0.1) ; sa valeur remplace la ressource `vers` 1 de la cible. L'Installer compare les versions sans signe : `$FFFFFFFF` en cas d'erreur conserve la cible, au contraire du 0 que demande le Technical Guide.
- **Exécuté en émulation.** Une fonction de règle `infn` appelée par `checkRuleFunction` peut retirer un paquet et afficher un message dans l'écran de l'installation standard ; elle protège la cible même quand l'atome l'aurait remplacée (cas i5).
- **Exécuté en émulation.** Un `infs` en cible se comporte comme un `intf` sous l'Installer 4.0.3 (question 3 du plan).
- **Exécuté en émulation.** Réinstaller sur une cible déjà à jour ne provoque aucune erreur ; une suppression dont la cible manque est ignorée.
- **Exécuté en émulation.** Sous System 7.0.1, l'Installer propose le disque de démarrage et refuse d'y installer un fichier qui serait aussi sa source.
- **Exécuté en émulation.** Les fichiers remplacés ou supprimés passent par « Installer Temp », dans un « Dossier Système » créé sur la cible au besoin, jusqu'à la sortie de l'Installer.

## Limites

- Les captures et les clics viennent d'instants fixes ; chaque résultat a été vérifié par la relecture du disque cible, mais un écran intermédiaire inattendu pourrait passer inaperçu entre deux captures.
- Aucune ressource du System, aucun `inra`, aucun redémarrage (`forceRestart` ne vaut que si le System actif est sur la cible) : étape A7.
- Le reste d'« Installer Temp » sous 6.0.7 n'a été vu qu'avec l'Installer à la place du Finder ; pas d'essai depuis le vrai Finder, ni sur matériel.
- Mémoire : le Plus de 4 Mo seulement ; le SE/30 avec la mémoire par défaut de Snow. System 7.1 non essayé (pas d'image), ni 6.0.7 sur SE/30.
- `invs` absent de tous les scripts ; mode `useSrcCrDateToCompare` du format 4 non essayé.

## Révisions

| Date | Révision |
| --- | --- |
| 31 octobre 2026 | Rédaction. |
| 1er novembre 2026 | Les images de System 6.0.7 et 7.0.1 de la matrice de Mamba étaient dites françaises : leur System porte le code de région 0 (États-Unis) dans sa ressource `vers` 1, et le Finder de 7.0.1 a des menus anglais ([note 17](17-dossiers-speciaux-et-system-7.md)). Seul l'Installer est français. La langue du Finder de 6.0.7 n'a pas été relue. |
| 1er novembre 2026 | « Installer Temp » sous 6.0.7 : rejoué depuis le vrai Finder et relu après l'extinction, il ne reste pas ; le constat venait du banc ([note 22](22-installer-4-0-memoire-et-disque-sans-system.md)). |
