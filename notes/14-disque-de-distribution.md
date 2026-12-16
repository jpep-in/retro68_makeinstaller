# 14 · Disque de distribution

[English](en/14-distribution-disk.md) · [Index des notes](README.md)

Hôte : macOS, Apple clang 17.0.0, CMake 4.3.3, toolchain Retro68 locale (Rez, libhfs, hfsutils). Banc : Snow v1.5.0 par `snow-runner` du dépôt Mamba (révision `6c3ac65`), lancé par [snow-install.sh](../prototypes/install-test/snow-install.sh) ; Macintosh Plus de 4 Mo, ROM `4D1F8172`, System 6.0.8 en anglais avec son Finder ; Installer 4.0.3 français (System 7.5) du corpus de l'utilisateur. Révision du projet : `d2d320e` et les changements que décrit cette note. Statut : compilé et exécuté sur l'hôte ; disques produits exécutés en émulation ; rien n'a été essayé sur matériel. Date : 31 octobre 2026. Étape A5 de [ROADMAP.md](../ROADMAP.md).

## Objet

Assembler le disque qu'on distribue : un volume HFS qui porte le nom du kit et contient l'Installer d'Apple, le script écrit par InstallerScript et les fichiers du kit. Puis installer depuis ce disque comme le ferait un utilisateur : ouvrir le disque dans le Finder, double-cliquer sur l'Installer.

## MakeInstaller

```bash
MakeInstaller kit.yaml --installer <Installer 4.0.3.bin> --script "Mon Kit Script.bin" -o "Mon Kit.dsk" [--size 800K]
MakeInstaller kit.yaml --installer <Installer 4.0.3.bin> --script "Mon Kit Script.bin" -o "Mon Kit.hda" --driver-from <image partitionnée>
```

[MakeInstaller/main.cpp](../MakeInstaller/main.cpp) suit ces étapes :

1. Il lit le kit et ses fichiers sources, par la même fonction qu'InstallerScript ([InstallerScript/sources.cpp](../InstallerScript/sources.cpp)) : chaque source est à la racine du disque, sous le nom du premier fichier qu'elle installe.
2. Il vérifie l'Installer (type `APPL`, creator `kajr`) et le script (type et creator `kajr`, contrôles de la [note 13](13-generation-du-script.md)).
3. Il vérifie que le script est bien celui du kit. Chaque source a son `infs`, de chemin `<nom du kit>:<nom>`, et de même type, creator et date de création. Aucun `infs` ne désigne un fichier absent. Sinon, il demande de réécrire le script avec InstallerScript et sort avec le code 2.
4. Il refuse deux fichiers du même nom, à la casse près : l'Installer, le script et les sources partagent la racine.
5. Il efface les drapeaux du Finder `hasBeenInited` et `isOnDesk`, qui décrivent ce qu'un Finder a fait de la copie d'origine : sur le disque neuf, le Finder doit lire le bundle des fichiers et placer leurs icônes.
6. Il formate le volume sur une image provisoire et y écrit les fichiers par la couche commune ([note 11](11-couche-fichier-macbinary-hfs.md)) ; les forks et les dates sont copiés tels quels.
7. Il relit chaque fichier et le compare à ce qui a été écrit.
8. Pour un `.hda`, il reprend de l'image donnée par `--driver-from` le Driver Descriptor Map, la carte des partitions et la partition du driver. Il met le volume à la place de sa partition `Apple_HFS`, ajuste les tailles, puis relit la partition par libhfs.
9. Il renomme l'image provisoire : une construction qui échoue ne laisse aucun disque.

Sans `--size`, le volume prend la plus petite taille qui contient les fichiers, 800 Ko au moins. L'estimation part de la somme des forks, plus un huitième et 64 Ko, et grandit d'un quart tant que libhfs signale un volume plein. Avec `--size`, une taille trop petite est une erreur, jamais un changement de taille.

[tests/check-disk.py](../tests/check-disk.py) relit les disques par hfsutils, outil indépendant de MakeInstaller :

- noms, types et creators des trois fichiers ;
- volume de 800 Ko ;
- `hasBeenInited` et `isOnDesk` effacés sur un faux Installer qui les portait ;
- carte et partition d'un `.hda` construit sur une image modèle synthétique, avec le volume à la place de la partition `Apple_HFS`.

Il vérifie aussi qu'un fichier de 900 Ko donne un volume plus grand en taille automatique. Quatre cas sont refusés sans laisser de fichier :

- ce même fichier avec `--size 800K` ;
- un faux Installer qui n'a pas le creator `kajr` ;
- un fichier du kit nommé comme l'Installer ;
- une source dont le creator a changé depuis le script.

Le contrôle des drapeaux échoue bien quand MakeInstaller ne les efface plus. `ctest` : 4 tests sur 4 réussis.

## Essai sous Snow, depuis le vrai Finder

[mkkit-yaml.py](../prototypes/install-test/mkkit-yaml.py) construit les fichiers et la cible du cas `policy` de la note 10. Avec `DIST_INSTALLER`, il appelle aussi MakeInstaller, qui écrit le disque de distribution `dist.hda` avec le driver de l'image du System 6.0.8. Le kit s'appelle « Payload Kit ».

Avec `DIST`, `snow-install.sh` garde le Finder du System, ne copie rien sur le disque de démarrage et branche le disque de distribution en SCSI 2. La cible est en SCSI 1. Seul le Responder d'AppleTalk est retiré, comme avant, parce qu'il demande le nom du Macintosh au démarrage.

```bash
SRC_VOLUME="Payload Kit" DIST_INSTALLER="<Installer 4.0.3.bin>" \
    python3 -I prototypes/install-test/mkkit-yaml.py <dossier>/d4 01008000
DIST=<dossier>/d4/dist.hda SECONDS_RUN=60 bash prototypes/install-test/snow-install.sh <dossier>/d4 "<Installer 4.0.3.bin>" e \
    --double-click 471,180,42000 --double-click 128,148,55000 --screenshot-at 100000 --click 245,285,105000 \
    --screenshot-at 112000 --click 406,290,115000 --screenshot-at 130000 --click 377,252,140000 --screenshot-at 165000
python3 -I prototypes/install-test/readtarget.py <dossier>/d4/run-e/scsi1.img <dossier>/d4/run-e Payload Notes
```

Déroulé, en temps émulé :

| Instant | Action |
| --- | --- |
| 42 s | double-clic sur l'icône du disque « Payload Kit » |
| 55 s | double-clic sur l'Installer, nommé « Installation » |
| 100 s | fenêtre de l'Installer ouverte sur le script |
| 105 s | clic sur « Lecteur » pour passer à Cible |
| 115 s | clic sur « Installer » (installation standard) |
| 140 s | clic sur « Quitter » |

Deux cas ont été lancés en parallèle : d4, cible avec Payload 1.0, et d2, cible avec Payload 3.0. Code de sortie de `snow-runner` : 0 pour chacun.

| Constat | d4 | d2 |
| --- | --- | --- |
| Fenêtre du disque | Installation, Kit Script, Notes, Payload ; icônes de l'Installer et de son document | idem |
| Destination proposée | le disque de démarrage, « System 6.0.8 » ; Cible après un clic sur « Lecteur » | idem |
| Écran de l'installation standard, sur Cible | « Payload 2.0 », « Notes » | « Payload is up to date. », « Notes » |
| Fin | « L'installation a réussi », puis retour au Finder | idem |
| Payload sur la cible | remplacé par la 2.0 | 3.0 intact |
| Notes sur la cible | installé | installé |

Sur la cible, le seul autre fichier est le fichier « Desktop » du Finder ; il n'y a pas de dossier « Installer Temp ».

![La fenêtre du disque de distribution dans le Finder, après l'installation.](captures/14-disque-de-distribution.png)

*La fenêtre du disque de distribution dans le Finder, après l'installation (cas d4).*

![L'Installer, lancé depuis le disque de distribution, après le choix de Cible.](captures/14-destination-cible.png)

*L'Installer, lancé depuis le disque de distribution, après le choix de Cible (cas d2, Payload 3.0 sur la cible).*

## Enseignements

- **Exécuté en émulation.** Lancé d'un double-clic depuis le disque de distribution, l'Installer 4.0.3 ouvre le script posé à côté de lui et trouve les sources du kit sur ce disque, par son nom. Le résultat est celui des notes 10 et 13.
- **Exécuté en émulation.** Le Finder lit les bundles du disque neuf : l'Installer et son script ont leurs icônes. L'Installer du corpus ne portait pas `hasBeenInited` (drapeaux `$2040`) : l'effacement de ce drapeau n'est vérifié que sur l'hôte.
- **Exécuté en émulation.** Sous System 6.0.8 lancé avec son Finder, l'Installer propose le disque de démarrage. Quand l'Installer remplaçait le Finder, il proposait Cible. L'utilisateur choisit la destination avec « Lecteur ».
- **Exécuté sur l'hôte.** Le disque est relu fichier par fichier, avant d'être publié. hfsutils lit les mêmes fichiers, types, creators et drapeaux.

## Limites

- Sources à la racine seulement : MakeInstaller ne crée pas de dossier.
- Le `.dsk` de 800 Ko n'a pas été essayé comme disquette. Snow insère une disquette dès le démarrage, et la ROM du Plus éjecte une disquette sans System. L'insérer plus tard demande un texte sur le port modem, que l'Installer n'écrit pas. L'image de 1 440 Ko n'a pas été essayée non plus.
- Un seul driver essayé, celui de l'image du System 6.0.8 ; les partitions qui suivent `Apple_HFS` dans l'image modèle restent dans la carte telles quelles.
- Plus en System 6.0.8 seulement ; ni le SE/30, ni System 6.0.7 ou 7.0.1 n'ont été essayés avec ces disques.
- Un seul script sur le disque : le choix de l'Installer entre plusieurs scripts ([PLAN.md](../PLAN.md), question 1) n'a pas été essayé.
- La taille automatique procède par essais, sans calcul des B-trees de libhfs.
- Le script porte la date de sa compilation par Rez : deux constructions ne donnent pas un disque identique à l'octet près.

## Révisions

| Date | Révision |
| --- | --- |
| 31 octobre 2026 | Rédaction. |
