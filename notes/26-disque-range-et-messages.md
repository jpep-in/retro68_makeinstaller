# 26 · Disque de distribution rangé, messages groupés, version et icône de la fiche

[English](en/26-disk-layout-and-messages.md) · [Index des notes](README.md)

Hôte : macOS, toolchain Retro68 locale. Statut : exécuté sur l'hôte (`ctest`, 5 tests sur 5) ; vérifié sous émulation par l'utilisateur, sur les captures de l'Installer et du Finder qu'il a faites avec le kit de Mamba ; rien n'a été essayé sur matériel. Date : 3 novembre 2026.

## Besoin

Avec un kit de six paquets, l'installeur de Mamba a montré cinq défauts :

- les fichiers du kit, l'Installer et le script étaient mêlés à la racine du disque, sous des icônes que le Finder plaçait à sa guise ;
- chaque dossier s'ouvrait « par petite icône » ;
- en installation standard, la septième ligne devenait « and other software. » ;
- un même motif d'exclusion se répétait pour chaque paquet, par exemple « X is not installed » pour trois paquets écartés par Open Transport ;
- la fiche d'un paquet montrait « Version : n/a » quand le kit ne donnait pas de version.

## Disposition du disque : clé `disk`

```yaml
disk:
  folder: Installer Files            # les fichiers du kit, dans ce dossier
  documents:                         # copiés à la racine, jamais installés
    - { name: Read Me, source: Read Me.txt }
  folders: [Extras]                  # dossiers vides, remplis par un autre outil
  icons:                             # rangées d'icônes de la fenêtre du disque
    - [Installer, My Kit Script, Read Me]
    - [Extras, Installer Files]
```

**Fichiers.**
- Avec `folder`, chaque `infs` du script désigne sa source par `Kit:dossier:fichier` ; l'Installer la trouve sur son propre disque.
- Un document `.txt` en UTF-8 devient un document TeachText : type `TEXT`, créateur `ttxt`, MacRoman, fins de ligne CR. Tout autre document est lu en MacBinary.

**Rangées.**
- Chaque nom de la racine doit figurer dans une rangée, et une seule fois : Installer, script, dossier, documents, dossiers.
- MakeInstaller place les icônes sur une grille : 130 pixels par colonne, 72 par rangée, première icône en (14, 50). Il dimensionne la fenêtre de la racine à ses rangées, range les fichiers du dossier du kit trois par rangée, par ordre de nom, et ouvre chaque dossier un peu plus bas et à droite que le précédent.

**Drapeaux du Finder.** Un fichier placé garde `hasBeenInited`, sans quoi le Finder replace ses icônes. Le Finder n'initialise plus un tel fichier, donc ne lit plus son bundle : MakeInstaller pose lui-même `hasBundle` sur un fichier placé qui contient un `BNDL`. Sans cela, un fichier produit par Rez, qui ne pose aucun drapeau, s'affichait en document vierge.

**Vue « par icône ».** Le Finder montre « par petite icône » un dossier dont le champ `frView` de la DInfo vaut 0. Il écrit lui-même `$0100` sous System 6 et `$0120` sous System 7, comme on le lit sur des disques qu'il a rangés. libhfs garde ce champ sans l'exposer : `HfsVolume::setIconViews` le pose à `$0100` dans l'arbre du catalogue, sur le volume démonté.

## Installation standard

- **Lignes.** La fenêtre montre environ six lignes, puis « and other software. ». Une `description` vide n'ajoute aucune ligne, pour un paquet que la ligne d'un autre couvre ; sans `description`, c'est le nom du paquet.
- **Paquet déjà installé.** Il est écarté sans message, comme dans les scripts d'Apple.
- **Messages d'exclusion.** Un seul message par motif, après les lignes des paquets, qui nomme tous les paquets qu'il écarte : « The selected disk has Open Transport: MacTCP, EtherTalk and the shell are not installed. »
- **Étiquette.** `unless-present` accepte une `label` pour nommer le fichier dans ce message, par exemple « Open Transport » pour « Open Transport Library ».
- **Disque sans System.** Si chaque paquet de l'installation standard demande un System, un disque qui n'en a pas reçoit l'erreur de volume de l'Installer (`reportVolError`), qui grise Install.
- **Nom du disque.** L'Installer remplace `^0` par le nom du disque dans `reportVolError` seulement ; une ligne `addUserDescription` le montrait tel quel. Les lignes disent donc « the selected disk ». Le guide de l'Installer 4.0.3 le décrit pour `reportVolError` ; les scripts de Network Software Installer 1.5.1 ne l'emploient que là.

## Fiche d'un paquet

- **Version.** Sans `version` dans le kit, la fiche montre la version du composant que le paquet installe : la ressource `vers` 1 de son premier fichier, ou sinon la version de sa première ressource. Une version qui n'est pas un BCD valide, comme 127.2 écrit `$7F`, est laissée de côté : la fiche l'afficherait fausse.
- **Icône.** `about.icon` reprend l'`ICN#`, l'`icl4` et l'`icl8` du fichier source : la fiche montre en couleur un paquet dont le fichier en a.

## Essais

**Sur l'hôte.** `ctest --test-dir build` : 5 tests sur 5.

`check-disk.py` vérifie :
- le dossier du kit et le chemin des `infs` ;
- le document TeachText ;
- les positions, les fenêtres et la vue « par icône », lues dans le catalogue par un lecteur indépendant de libhfs ;
- `hasBundle` sur l'Installer de test, qui porte un `BNDL` ;
- le refus d'une disposition incomplète.

`check-script.py` vérifie :
- l'erreur de volume quand chaque paquet demande un System ;
- les messages groupés après les lignes ;
- l'étiquette ;
- la description vide ;
- la version reprise du fichier.

**Sous émulation, avec le kit de Mamba**, d'après les captures de l'utilisateur :
- les fenêtres s'ouvrent par icône et sont rangées ;
- le fichier « Mamba » montre son icône ;
- l'installation standard tient en six lignes, avec le message d'Open Transport en dernier, sous Mac OS 7.6 ;
- la fiche de Mamba montre sa version.

## Limites

- **Grille fixe.** Une fenêtre trop grande pour l'écran d'un Plus n'est pas réduite. L'outil qui remplit un dossier vide déclaré par `folders` doit placer lui-même ses icônes et dimensionner sa fenêtre.
- **Catalogue.** `setIconViews` exige un catalogue contenu dans sa première extension ; un volume que MakeInstaller vient d'écrire remplit cette condition.
- **Versions binaires.** Une version écrite en binaire plutôt qu'en BCD n'apparaît pas dans la fiche.

## Révisions

| Date | Révision |
| --- | --- |
| 3 novembre 2026 | Rédaction. |
| 4 novembre 2026 | La clé `folder` devient `packages-folder`, et `folders` une liste d'objets, éventuellement remplis depuis une image ([note 27](27-dossier-rempli-depuis-une-image.md)). |
