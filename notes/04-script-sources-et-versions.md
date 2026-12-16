# 04 · Script, fichiers sources et versions

[English](en/04-scripts-sources-and-versions.md) · [Index des notes](README.md)

Statut : constaté dans la documentation (« Installer 3.4 Scripting Guide ») ; les points marqués « à vérifier » n'ont pas été essayés.

## L'Installer est générique

La même application sert à tous les produits : System 7.1, NSI et DaynaPORT emploient l'Installer 3.4, avec chacun leur script. Le script est un document à part, de type et creator `bbkr` pour 3.3 et 3.4, `kajr` pour 4.x ; l'ouvrir lance l'Installer. Le message prévu par la ressource `invs` invite à ouvrir « l'application Installer qui est dans le même dossier que ce document ». Sur l'image DaynaPORT, l'Installer et le « DaynaPORT Script » sont côte à côte.

- **À vérifier** : comment l'Installer lancé seul choisit son script (document `bbkr` du même dossier, vraisemblablement). Sous Snow, un script posé dans le System Folder à côté de l'Installer est trouvé ([note 02](02-historique-versions-installer.md)).
- Le guide conseille de lancer l'Installer plutôt que le script, sinon le Finder peut ouvrir une autre copie de l'Installer.
- L'Installer refuse d'installer sur le volume d'où il a été lancé.

## Fichiers sources

Chaque spécification source (`infs`) donne un chemin complet qui commence par le nom du disque, par exemple `Network Software Installer:AppleTalk Files:AppleTalk`. Quand l'Installer a besoin d'un disque, il cherche, dans l'ordre :

1. sur son propre disque, en retirant le nom du disque du chemin (les copies de sauvegarde peuvent avoir un autre nom) ;
2. un dossier portant le nom du disque, au même niveau HFS que l'Installer ;
3. un dossier portant le nom du disque, à la racine du volume de l'Installer ;
4. sinon, il demande la disquette.

Tous les fichiers d'un même disque doivent se trouver ensemble. Le disque de l'Installer est toujours lu en premier, et son contenu est vérifié avant toute suppression ou copie. La ressource `indo` fixe l'ordre de demande des disques.

**Date de création.** Si le champ date d'un `infs` source n'est pas nul, le fichier n'est reconnu que si sa date de création est exactement celle-là. Le même champ sert à la comparaison de `leaveAloneIfNewer` en format 3.x : une date 0 supprime la protection contre le remplacement d'un fichier plus récent ([note 07](07-premieres-installations-et-dates.md)). Un générateur doit donc écrire la date réelle du fichier copié sur l'image, comme le faisait ScriptCheck (valeur 1 dans le champ).

**Nom du disque source.** Exécuté en émulation : un chemin source dont le nom de disque diffère du volume de l'Installer n'est pas cherché à la racine de ce volume ; l'Installer demande le disque. Le nom de disque doit être celui du volume de l'image, ou celui d'un dossier placé à côté de l'Installer ([note 07](07-premieres-installations-et-dates.md)).

## Fichiers cibles et dossiers spéciaux

Le chemin cible est relatif au disque cible : `:fichier` pour la racine, `special-macs:…` pour le dossier système. Dossiers spéciaux définis : `macs` (System Folder), `prnt`, `strt`, `amnu`, `extn`, `pref`, `ctrl`, `font` (7.1). L'Installer crée les dossiers manquants. Selon le guide de l'Installer 3.4, en l'absence de ressource `fld#` dans le script, il ramène tous les dossiers spéciaux au System Folder, ce qui convient à System 6. L'Installer 4.0.3 prend les noms dans le System de la cible, et ne ramène au System Folder que pour une cible antérieure à System 7 ([note 17](17-dossiers-speciaux-et-system-7.md)).

## Présence, absence et versions

| Besoin | Mécanisme |
| --- | --- |
| Composant présent ou absent | clauses `checkFileDataForkExists`, `checkFileRsrcForkExists`, `checkFileContainsRsrcByID` ; drapeaux `keepExisting` (ne pas toucher un fichier existant) et `copyIfUpdate` (seulement s'il existe) |
| Ne pas écraser une version plus récente | clause `checkFileVersion` (lit la ressource `vers` ; faux si elle manque) ; drapeau `leaveAloneIfNewer` : en Easy Install le fichier n'est pas recopié, en Custom Install un dialogue « Newer, Older or Cancel » s'affiche |
| Version du System | `checkFileVersion` sur la spécification du fichier System ; le guide donne l'exemple de 6.0.5 ou plus récent |
| Suppression d'un ancien composant | drapeau `deleteWhenInstalling` sans `copy` (NSI supprime ainsi l'ancien fichier « ADSP ») |

- Le critère « plus récent » de `leaveAloneIfNewer` est, en format 3.x, la date de création (Technical Guide 4.0.3, `useSrcCrDateToCompare` ; vérifié en émulation sous 3.4.3 et 4.0.3, [note 07](07-premieres-installations-et-dates.md)). Le format 4 ajoute la comparaison par ressource `vers` 1 (`useVersProcToCompare`).
- Les noms de fichiers installés dépendent de la langue du System : NSI teste la version du tableau de bord Network sous 22 noms (`special-ctrl:Réseau`, `Netzwerk`, `Netwerk`…).
- Le Technical Guide 4.0.3 décrit en plus des fonctions de comparaison de versions (`invc`).

## Révisions

| Date | Révision |
| --- | --- |
| 30 octobre 2026 | Rédaction. |
| 31 octobre 2026 | Date des `infs` : 0 supprime la protection ; critère de `leaveAloneIfNewer` établi ; nom du disque source ; noms localisés. |
| 1er novembre 2026 | Dossiers spéciaux : la règle sans `fld#` est celle de l'Installer 3.4 ; renvoi vers la note 17 pour l'Installer 4.0.3. |
