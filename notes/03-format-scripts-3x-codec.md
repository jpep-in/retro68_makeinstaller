# 03 · Format des scripts 3.x et codec

[English](en/03-script-format-and-codec.md) · [Index des notes](README.md)

Statut : exécuté sur l'hôte (macOS, Python 3). Aucun script produit par le codec n'a encore été lancé dans l'Installer.

## Objet

Établir que les dispositions décrites par l'« Installer 3.4 Scripting Guide » et par `InstallerTypes.r` correspondent exactement aux scripts réels, avant d'écrire des définitions Rez et des outils qui en produisent.

## Sources

- « Installer 3.4 Scripting Guide », Apple, 17 septembre 1992, 62 pages  ([note 01](01-references.md)).
- `InstallerTypes.r` livré avec le SDK 3.4 : c'est la version 3.3 du fichier (« PROJECT: Installer 3.3 »). Les notes de version de la 3.4 indiquent que les scripts 3.3 et 3.4 sont identiques (type et creator `bbkr`) et que la documentation 3.3 reste valable.
- Les en-têtes d'Apple se lisent pour comprendre ; aucune ligne n'en est reprise dans le codec.

## Méthode

[prototypes/installer-script.py](../prototypes/installer-script.py) lit le fork de ressources d'un fichier MacBinary, décode chaque ressource d'un type documenté en champs nommés, la réencode et compare les octets. Une ressource est déclarée inexpliquée si un octet reste après le décodage, si un octet de bourrage n'est pas nul ou si une clé de variante est inconnue. Les autres types sont conservés tels quels.

```bash
python3 -I prototypes/installer-script.py roundtrip <scripts>/*.bin
python3 -I prototypes/installer-script.py dump "<script NSI 1.4.5.bin>" inpk infa
```

## Dispositions retenues

Toutes les valeurs sont big-endian. Une chaîne « paire » est une chaîne Pascal suivie d'un octet nul si sa longueur est paire, de sorte que le champ suivant commence à une adresse paire. Les drapeaux sont des mots de 16 bits, bit de poids fort en premier.

| Type | Champs |
| --- | --- |
| `inpk` | format (0), drapeaux, ID du commentaire `icmt`, taille, nom (chaîne paire), nombre de parties, puis pour chaque partie un type (4 octets) et un ID |
| `icmt` | date, version (4 octets), ID d'icône, texte (chaîne paire) |
| `infs` | type, creator, date de création, drapeaux, chemin (chaîne paire) |
| `infa` | format (0), drapeaux, `infs` cible, `infs` source, taille, description |
| `inra` | format (0), drapeaux, `infs` cible, `infs` source, type de ressource, ID source, ID cible, taille, description, nom de ressource |
| `inff` | en-tête, puis famille entière (clé 1) ou liste de strikes (clé 2), description, nom de famille |
| `inaa` | format (0 ou 1), drapeaux, type et ID du code, refCon, description |
| `inat` | format (0), `infs` cible, sélecteur, valeur |
| `inbb` | format (0), drapeaux, valeur selon une clé (-1, 1 à 16, 18, 19), description |
| `inrl` | format (0), drapeaux, nombre de clauses, puis chaque clause : clé (-2 à 21) et ses paramètres |
| `infr` | format (0), nombre d'ensembles, puis drapeaux (`pickFirst`/`pickAll`) et liste d'IDs de règles |
| `indo` | format (0), liste de noms de disques |
| `invs` | format (0), version (4 octets), version courte (chaîne Pascal simple) |

Bits des drapeaux, du poids fort au poids faible :

| Ressource | Bits |
| --- | --- |
| `inpk` | 15 `showsOnCustom`, 14 `removable`, 13 `dontForceRestart` |
| `infa` | 15 `deleteWhenRemoving`, 14 `deleteWhenInstalling`, 13 `copy`, 12 à 5 réservés, 4 `leaveAloneIfNewer`, 3 `keepExisting`, 2 `copyIfUpdate`, 1 `rsrcFork`, 0 `dataFork` |
| `inra` | 15 à 13 comme `infa`, 12 à 7 réservés, 6 `tgtRequired`, 5 `keepExisting`, 4 `copyIfUpdate`, 3 `ignoreProtection`, 2 `srcNeedNotExist`, 1 `byID`, 0 `nameMustMatch` |
| `infs` | 15 `searchForFile`, 14 `typeCrMustMatch` |

Clauses de règle `inrl`, par clé : -2 `alwaysFalse`, -1 `alwaysTrue`, 1 `checkGestalt`, 2 `checkMinMemory`, 3 `checkFileDataForkExists`, 4 `checkFileRsrcForkExists`, 5 `checkFileContainsRsrcByID`, 6 `checkFileContainsRsrcByName`, 7 `checkFileVersion`, 8 `checkFileCountryCode`, 9 `checkTgtVolSize`, 10 `checkUserFunction`, 11 `checkAllAssertions`, 12 `checkAnyAssertion`, 13 `checkMoreThanOneAssertion`, 14 `addUserDescription`, 15 `addPackages`, 16 `addAssertion`, 17 `reportVolError`, 18 `reportSysError`, 19 `addAuditRec`, 20 `checkAuditRec`, 21 `checkAnyAuditRec`.

## Résultats

Codes de sortie : 0 pour les scripts sans ressource compressée ni ressource au format 4.

| Script (corpus) | Installer | Ressources identiques après réencodage | Non décodées |
| --- | --- | --- | --- |
| System 6.0.7 FR | 3.0.1 | 465 : `icmt` 36, `inbb` 1, `infa` 44, `infs` 68, `inpk` 67, `inra` 249 | 0 |
| System 7.0.1 FR | 3.2 | 1 516 | 0 ; 42 `inpk` compressés |
| System 7.1 FR | 3.4 | 1 623, dont 12 `inff` | 0 ; 44 `inpk` compressés |
| DaynaPORT 7.5.3 | 3.4 | 210 | 0 |
| NSI 1.4.5 | 3.4.3 | 2 289, dont 702 `inrl` et 533 `inpk` | 0 |
| Compatibilité DOS (7.5.3) FR | 3.4.4 | 58 | 0 |
| Mise à jour 3.0 FR, 800 Ko | 4.0 | 121 (131 avec le codec étendu au format 4, [note 08](08-format-4-et-comparaison-par-version.md)) | 8 `infa` (0 avec le format 4) |
| System 7.5 FR | 4.0.3 | 896 (1 523 avec le format 4, note 08) | 325 `infa`, 21 `inra`, 9 `inff`, 1 `inaa`, 5 `inrl` (clés 22 et 24) ; 0 avec le format 4 |

Conservés tels quels : `incd`, `inor`, `infn` (code des user functions, vraisemblablement), `indm` (default maps de l'Installer 3.0.1), `fld#`, et des ressources propres aux scripts d'Apple non décrites par le guide (`CCRD`, `CHKA`, `CHKD`, `CHKE`, `CHKT`, `CNTY`, `FFMP`, `FIXR`, `FROV`, `IMap`, `SGBL`, `SYST`, `TRTR`, `TSTD`, `TSTE`, `TSTT`, `UPDE`). Le script 4.0.3 ajoute `intf`, `inpr`, `inex`, `insz`, `inr#`, `exfn`.

## Enseignements

- **Exécuté sur l'hôte.** De l'Installer 3.0.1 à 3.4.4, les dispositions des ressources communes sont les mêmes ; les versions ajoutent des types (règles en 3.1, `invs` et `indo`, `inff` et `inaa` format 1 en 3.3).
- **Exécuté sur l'hôte.** Les scripts système d'Apple compressent une partie de leurs paquets (voir la [note 05](05-ressources-compressees-et-tomes.md)) ; un script écrit pour nos besoins n'a pas à l'être.
- **Constaté dans le décodage.** Les règles de NSI comparent les versions par `checkFileVersion` sur des spécifications de fichier de la cible : Network 3.0.2 (`03 02 80 00`), EtherTalk Phase 2 2.5.6 (`02 56 80 00`).
- **Exécuté sur l'hôte.** Le format 4.0 change les atomes (`infa` et `inra` format 1, `inaa` format 2, `inff` format 2) et ajoute des clés de clause (22, 24) ; il demande le Technical Guide 4.0.3.

## Limites

- `incd`, `inor`, `infn` et les ressources propres aux scripts d'Apple ne sont pas documentés.
- Le réencodage identique prouve la cohérence du codec avec les scripts lus, pas que l'Installer accepte un script neuf.
- Le décodage des ressources compressées par `dcmp` 0 n'est pas implémenté.

## Révisions

| Date | Révision |
| --- | --- |
| 30 octobre 2026 | Rédaction, à partir des essais sur le corpus. |
| 31 octobre 2026 | Format 4 décodé par le codec étendu (note 08). |
