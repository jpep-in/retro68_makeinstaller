# 13 · Génération du script

[English](en/13-script-generation.md) · [Index des notes](README.md)

Hôte : macOS, Apple clang 17.0.0, CMake 4.3.3, Rez de la toolchain Retro68 locale, Python 3.14. Banc : Snow v1.5.0 par `snow-runner` du dépôt Mamba (révision `6c3ac65`), lancé par [snow-install.sh](../prototypes/install-test/snow-install.sh) ; Macintosh Plus de 4 Mo, ROM `4D1F8172`, System 6.0.8 en anglais (volume « System 6.0.8 ») ; Installer 4.0.3 français (System 7.5) du corpus de l'utilisateur. Révision du projet : `f9645ef` et les changements que décrit cette note. Statut : compilé et exécuté sur l'hôte ; scripts produits exécutés en émulation ; rien n'a été essayé sur matériel. Date : 31 octobre 2026. Étape A4 de [ROADMAP.md](../ROADMAP.md), deuxième partie.

## Objet

Traduire un kit en script de l'Installer : écrire le `.r` du script avec des types Rez propres au projet, le compiler avec le Rez de Retro68, et vérifier deux choses :

- les types donnent, ressource par ressource, les octets des scripts d'Apple ;
- le script écrit par InstallerScript applique le contrat de protection ([PLAN.md](../PLAN.md), § 3), avec le résultat des scripts écrits à la main de la [note 10](10-contrat-a0-meme-version-et-sans-vers.md).

## Types Rez

[RIncludes/InstallerScriptTypes.r](../RIncludes/InstallerScriptTypes.r) déclare `infs`, `intf` (formats 0 et 1), `infa` (formats 0 et 1), `inpk`, `icmt`, `inrl` (les 27 clauses) et `infr`. Les déclarations suivent les dispositions du codec ([prototypes/installer-script.py](../prototypes/installer-script.py)) et des guides de l'Installer ; les `InstallerTypes.r` d'Apple n'ont pas été ouverts. Chaque bit d'un mot de drapeaux est une valeur nommée, et un `.r` les combine par `|` :

```c
resource 'infa' (1000) { format1 {
    deleteWhenRemoving | deleteWhenInstalling | copy | useVersProcToCompare | leaveAloneIfNewer
        | rsrcFork | dataFork,
    ...
```

[tests/check-templates.py](../tests/check-templates.py) écrit chaque ressource de ces types en Rez, la compile et compare les octets à ceux du codec, lui-même vérifié à l'octet près sur les scripts d'Apple (notes [03](03-format-scripts-3x-codec.md) et [10](08-format-4-et-comparaison-par-version.md)). Sans argument, il compile 13 vecteurs synthétiques : chaque type, chaque format, chaque clause, des chaînes de longueur paire et impaire, des IDs négatifs, les plus grandes valeurs non signées. Avec des scripts, il réécrit toutes leurs ressources de ces types.

```bash
python3 -I tests/check-templates.py <toolchain Retro68>/bin/Rez <dossier de travail> <scripts d'Apple>.bin
```

Code de sortie : 0.

| Script du corpus | Ressources identiques | Laissées de côté (compressées) |
| --- | --- | --- |
| Compatibilité DOS 3.4.4 | 54 sur 54 | 0 |
| DaynaPORT 7.5.3 (3.4) | 161 sur 161 | 0 |
| NSI 1.4.5 (3.4.3) | 2 136 sur 2 136 | 0 |
| System 6.0.7 (3.0.1) | 215 sur 215 | 0 |
| System 7.0.1 (3.2) | 624 sur 624 | 42 |
| System 7.1 (3.4) | 666 sur 666 | 44 |
| System 7.5 (4.0.3) | 1 432 sur 1 432 | 0 |
| System Update 3.0 (4.0) | 67 sur 67 | 0 |

Ces 5 355 ressources comprennent 1 719 `inrl`, 1 062 `inpk`, 875 `infa`, 777 `infs`, 582 `icmt`, 332 `intf` et 8 `infr`. Le contrôle échoue bien sur un type faussé : sans le bourrage des chaînes (`align word`), 7 vecteurs sur 13 seulement restent identiques.

### Défaut du Rez de Retro68

Le premier essai a révélé un défaut : `$$countof` d'un tableau vide imbriqué dans un autre tableau rend le compte du dernier tableau de même nom de la ressource. Par exemple, un framework dont le second ensemble de règles est vide reçoit, pour cet ensemble, le compte du premier. La cause est dans `ResourceCompiler.cc` : le compte n'est enregistré qu'à la première itération d'un tableau, et la recherche remonte alors au compte global du nom. InstallerScript n'écrit jamais de tableau vide imbriqué : chaque ensemble de règles et chaque liste de clause a au moins un élément. Les scripts du corpus ne rencontrent pas le cas. La correction est proposée à Retro68 (contribution C4 du plan).

## Script écrit par InstallerScript

```bash
InstallerScript kit.yaml -o "Mon Kit Script.bin" [--rez kit.r]
```

L'outil lit le kit, lit chaque fichier source en MacBinary et sa ressource `vers` 1. Il écrit le `.r`, le compile avec Rez (type et creator `kajr`), puis donne au script le nom du fichier de sortie, sans `.bin`. Le script est écrit sous un nom provisoire, puis renommé : une construction qui échoue ne laisse pas de script d'apparence complète. Le `.r` reste à côté du script pour qu'on puisse le relire. Ses chaînes sont en MacRoman échappé (`\0xNN`), ce qui le garde en ASCII quel que soit l'éditeur.

| Élément du kit | Ressources |
| --- | --- |
| fichier source | constantes en tête du `.r` (tailles des forks, date de création brute, version de `vers` 1) et un `infs` ; chemin `<nom du kit>:<nom du fichier>`, à la racine du disque de distribution |
| fichier copié | un `intf` format 0 (type et creator de la source) et un `infa` format 1 de drapeaux `$E093`, comparé par `vers` 1 de la cible |
| fichier supprimé | un `intf` (type et creator 0) et un `infa` de drapeaux `$C003`, sans source, dans le paquet du composant (règle de profil 3) |
| paquet | un `inpk` : `showsOnCustom`, et `dontForceRestart` sauf si `restart: true` ; ses atomes ; la somme des tailles |
| dossier | `:` pour la racine du disque cible ; `special-macs`, `special-extn`, `special-ctrl`, `special-pref`, `special-amnu`, `special-strt` pour les dossiers du System Folder ; les sous-dossiers de `path` à la suite |

Pour chaque fichier copié, le framework global 765 (un ensemble `pickAll`) pose cinq assertions, comme dans la note 10. Chaque clause qui lit le fork de ressources est précédée de `checkFileRsrcForkExists` (règle de profil 5) :

| Assertion | Règle |
| --- | --- |
| `HasVers` | `checkFileRsrcForkExists`, `checkFileContainsRsrcByID` `'vers'` 1 |
| `Present` | `checkFileDataForkExists` ; seconde règle : `checkFileRsrcForkExists` |
| `Newer` | `checkFileRsrcForkExists`, `checkFileVersion` version de la source plus un |
| `UpToDate` | `checkFileRsrcForkExists`, `checkFileVersion` version de la source |
| `NoVers` | `checkAnyAssertion` `Present`, `checkAnyNonAssertion` `HasVers` |

L'installation standard (framework 1) a un ensemble `pickFirst` par paquet, essayé dans cet ordre :

1. un fichier du paquet est présent sans `vers` : message « … is present without a version: … is left as it is. » ;
2. tous les fichiers du paquet sont à jour : message « … is up to date. » ;
3. sinon : la description du paquet, ou son nom, et le paquet ajouté.

L'installation personnalisée (framework 766, un ensemble `pickAll`) liste chaque paquet sauf si l'un de ses fichiers est strictement plus récent sur la cible, ou présent sans `vers`. Un paquet qui ne fait que supprimer est toujours proposé.

Un fichier source sans `vers` 1 vaut la version 0, avec un avertissement : il n'est installé que là où il est absent, car toute cible qui porte une `vers` est au moins aussi récente, et une cible sans `vers` est laissée telle quelle.

InstallerScript refuse, avec le fichier, la ligne et la colonne :

- les dossiers `application` et `fonts`, hors du profil P1 pour l'instant ;
- une même cible installée ou supprimée deux fois, à la casse près ;
- deux sources différentes du même nom sur le disque de distribution ;
- un paquet qui n'installe rien ;
- une version source `$FFFFFFFF`, qui ne laisse pas de place à « plus récent » ;
- un texte de plus de 254 octets pour l'écran de l'installation standard.

Un `min-system` est signalé par un avertissement : le script ne le vérifie pas encore ([PLAN.md](../PLAN.md), question 9). Révisé : il est vérifié depuis la [note 21](21-version-minimale-du-system.md).

[tests/check-script.py](../tests/check-script.py) construit avec Rez deux sources, l'une avec `vers` 1 et l'autre sans. Il fait écrire le script d'un kit de deux paquets (copie et suppression dans les Extensions, copie dans un sous-dossier des Control Panels, redémarrage), le relit avec le codec et le compare au contrat. Il vérifie aussi que chaque clause lisant le fork de ressources suit `checkFileRsrcForkExists` dans sa règle, que chaque clause désigne un `intf` existant, et que cinq kits fautifs sont refusés. `ctest` : 3 tests sur 3 réussis (`unit-tests`, `templates`, `script`).

## Essai sous Snow

[mkkit-yaml.py](../prototypes/install-test/mkkit-yaml.py) reprend les fichiers du cas `policy` de la note 10 : Payload 2.0 avec `vers` 1, Notes sans `vers`. Il écrit un kit en YAML qui les installe à la racine du disque cible, chacun dans son paquet, et fait écrire le script par InstallerScript. Le kit porte le nom du disque de démarrage, « System 6.0.8 », où `snow-install.sh` dépose les sources. Clics et captures sont ceux de la note 10 : écran de l'installation standard, passage en installation personnalisée, liste, première case cochée, « Installer », puis « Quitter ».

```bash
KIT_WORK=<dossier> MKKIT=mkkit-yaml.py READ="Payload Notes" SECONDS_RUN=150 \
CLICKS="--screenshot-at 62000 --drag 134,63,134,84,64000 --screenshot-at 72000 --click 38,98,74000 --screenshot-at 76000 --click 406,290,78000 --screenshot-at 90000 --click 377,252,96000 --screenshot-at 106000" \
bash prototypes/install-test/run-cases.sh "<Installer 4.0.3.bin>" c "y0 absent"
```

Les cinq cas (`y0 absent`, `y1 02008000`, `y2 03008000`, `y3 novers`, `y4 01008000`) ont été lancés en parallèle, un `run-cases.sh` chacun. Les clics sont datés en temps émulé ; chaque essai a atteint la limite de 150 s de temps réel après environ 1 070 s émulées, bien au-delà du dernier clic. Code de sortie de `snow-runner` : 0 à chaque fois.

| Cas | Payload sur la cible | Écran de l'installation standard | Liste personnalisée | Après installation de la première case | Note 10 |
| --- | --- | --- | --- | --- | --- |
| y0 | absent | « Payload 2.0 », « Notes » | Payload, Notes | Payload 2.0 installé (dates de la source, 1995) | a0 |
| y1 | `vers` 2.0 | « Payload is up to date. », « Notes » | Payload, Notes | Payload réinstallé, contenu « NEW », sans dialogue | a1 |
| y2 | `vers` 3.0 | « Payload is up to date. », « Notes » | Notes | Notes installé ; Payload 3.0 intact | a2 |
| y3 | sans `vers` ni fork de ressources | « Payload is present without a version: Payload is left as it is. », « Notes » | Notes | Notes installé ; Payload intact : pas de fork de ressources créé, dates inchangées | a3 avec la garde (h3) |
| y4 | `vers` 1.0 | « Payload 2.0 », « Notes » | Payload, Notes | Payload remplacé par la 2.0 | a4 |

Dans les cas y1 et y4, le fichier remplacé garde les dates de création et de modification de la cible (2000), et non celles de la source (1995). La relecture se fait après « Quitter » (note 10) ; chaque essai a montré le dialogue « L'installation a réussi », puis le bureau.

![Cas y2 : Payload 3.0 sur la cible, installation standard.](captures/13-standard-a-jour.png)

*Cas y2 : Payload 3.0 sur la cible, installation standard. Chaque paquet écrit sa ligne.*

![Cas y3 : Payload sans `vers`, liste de l'installation personnalisée.](captures/13-personnalisee-sans-vers.png)

*Cas y3 : Payload sans `vers` sur la cible ; l'installation personnalisée ne propose que Notes.*

## Contrôles du script compilé

InstallerScript relit le script que Rez vient de compiler et ne le publie que s'il passe ses contrôles ; sinon il le supprime et sort avec le code 2. `InstallerScript --check SCRIPT.bin` contrôle un script qui existe déjà. Les contrôles lisent les octets, ce que l'Installer verra, indépendamment du générateur ([InstallerScript/check.cpp](../InstallerScript/check.cpp)) :

- chaque ressource que le `.r` déclare est dans le script compilé, une seule fois : Rez garde sans message la dernière de deux ressources de même type et de même ID (contribution C2), et le défaut C4 fausserait un compte ;
- seuls les types et les clauses du profil P1 sont admis, et chaque ressource est lue jusqu'à son dernier octet ;
- les références se résolvent : cibles et sources des atomes, parties et commentaires des paquets, fichiers testés et paquets ajoutés par les règles, règles des frameworks ; les frameworks 1 et 766 existent ; les sous-paquets ne forment pas de cycle ;
- règle de profil 1 : un paquet qui fait partie d'un autre n'est ni affiché en installation personnalisée, ni ajouté par une règle ;
- règle de profil 2 : un atome qui compare les versions n'appartient qu'à un paquet visible ;
- règle de profil 4 : `checkFileVersion` lit, pour une cible, la version que compare l'atome qui la copie, ou cette version plus un ;
- règle de profil 5 : `checkFileVersion` et `checkFileContainsRsrcByID` suivent `checkFileRsrcForkExists` sur le même fichier, dans la même règle ;
- avertissements : paquet qu'aucune règle n'ajoute, atome hors de tout paquet, source qu'aucun atome ne copie, règle hors de tout framework.

La règle de profil 3 (une suppression dans le paquet du composant qu'elle accompagne) ne se lit pas dans les octets : le générateur la tient en plaçant chaque suppression dans le paquet où le kit la déclare.

`check-script.py` fait passer `--check` au script généré et à un petit script valide écrit à la main en Rez, puis à sept variantes fautives de ce dernier. Chaque variante est refusée avec le code 2 :

| Faute | Message |
| --- | --- |
| `checkFileVersion` sans garde | `'inrl' 1000: reads the resource fork of 'intf' 1000 without checkFileRsrcForkExists before it (profile rule 5)` |
| paquet visible dans un autre | `'inpk' 1000: part of another package, yet shown on Custom Install (profile rule 1)` |
| atome dans deux paquets visibles | `'infa' 1000: compares versions but belongs to 2 visible packages (profile rule 2)` |
| règle qui lit une autre version | `'inrl' 1000: reads version $01008000 of 'intf' 1000, its atom compares $02008000 (profile rule 4)` |
| cible absente | `'infa' 1000: its target 'intf' 2000 is missing` |
| framework 766 absent | `'infr' 766: missing` |
| paquet qui se contient | `'inpk' 1000: its sub-packages form a cycle` |

Le test échoue bien quand le contrôle de la règle 5 est désactivé. Un script d'Apple est refusé dès sa première clause hors du profil, par exemple `checkGestalt` dans celui de System Update 3.0. `ctest` : 3 tests sur 3 réussis.

## Enseignements

- **Exécuté sur l'hôte.** Les types Rez du projet donnent les octets d'Apple pour 5 355 ressources de huit scripts, des formats 3.0.1 à 4.0.3, et pour les 27 clauses de règle.
- **Exécuté sur l'hôte.** Le Rez de Retro68 compte mal un tableau vide imbriqué ; le défaut est contourné et sera proposé en correction.
- **Exécuté en émulation.** Le script écrit par InstallerScript depuis un kit en YAML donne les résultats des scripts écrits à la main de la note 10, dans les cinq cas, et la garde `checkFileRsrcForkExists` laisse intact un fichier sans fork de ressources.
- **Exécuté en émulation.** Un framework d'installation standard à plusieurs ensembles `pickFirst` décide paquet par paquet : chaque ensemble ajoute sa ligne à l'écran.
- **Exécuté en émulation.** Une source sans `vers` (Notes, version 0) s'installe là où elle est absente, par le même atome `$E093` que les fichiers versionnés.
- **Exécuté sur l'hôte.** Les contrôles du script compilé refusent chacune des sept fautes essayées, et acceptent les scripts que produit InstallerScript.

## Limites

- Sous Snow : deux paquets d'un fichier chacun, à la racine, sur un Plus en System 6.0.8. N'ont été vérifiés que sur l'hôte, par `check-script.py` :
  - les paquets de plusieurs fichiers ;
  - les suppressions ;
  - les dossiers spéciaux et les sous-dossiers ;
  - le redémarrage.
- Le SE/30 et System 7.0.1 n'ont pas été essayés avec ces scripts.
- Les sources sont sur le disque de démarrage, dont le kit porte le nom ; le disque de distribution écrit par MakeInstaller est essayé dans la [note 14](14-disque-de-distribution.md).
- Les dossiers `application` (choix du dossier par l'utilisateur, `folder-user`) et `fonts` sont refusés ; `min-system` n'est pas vérifié (il l'est depuis la note 21).
- Les textes de l'installation standard sont en anglais et fixes.
- Une source sans `vers` ne met jamais à jour un fichier existant.
- Comme dans la note 10, une cible dont le fork de données est vide et qui n'a pas de fork de ressources compte comme absente.
- Les contrôles d'InstallerScript ne comparent pas les `infs` (date, type, creator) aux fichiers : MakeInstaller le fait en les plaçant ([note 14](14-disque-de-distribution.md)).
- Le commentaire en tête du `.r` reprend le chemin du kit tel qu'il est donné à l'outil.

## Révisions

| Date | Révision |
| --- | --- |
| 31 octobre 2026 | Rédaction. |
| 31 octobre 2026 | Contrôles du script compilé et option `--check` (A4, troisième partie). |
| 31 octobre 2026 | Renvois vers la note 14 pour le disque de distribution et la concordance des sources. |
| 1er novembre 2026 | `min-system` est maintenant vérifié sur le System de la cible ([note 21](21-version-minimale-du-system.md)). |
