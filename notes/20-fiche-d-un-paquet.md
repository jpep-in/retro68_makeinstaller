# 20 · Fiche d'un paquet

[English](en/20-package-information.md) · [Index des notes](README.md)

Hôte : macOS, toolchain Retro68 locale (Rez, libhfs, hfsutils). Bancs de la [note 17](17-dossiers-speciaux-et-system-7.md) : Snow v1.5.0, Macintosh Plus de 4 Mo en System 6.0.8 et SE/30 en System 7.0.1, tous deux en anglais, depuis le vrai Finder. Installer 4.0.3 français (System 7.5) du corpus de l'utilisateur, repris d'un disque de distribution construit plus tôt. Révision du projet : `1131309` et les changements que décrit cette note. Statut : compilé et exécuté sur l'hôte ; fiches exécutées en émulation ; rien n'a été essayé sur matériel. Date : 1er novembre 2026.

## Objet

En installation personnalisée, l'Installer peut montrer pour chaque paquet une fiche : une icône, la taille, la mémoire requise, la version, la date et un texte. Sans elle, l'élément de la liste n'a que sa case et son nom. Un kit peut maintenant donner cette fiche (`packages[].about`).

## Ce que disent les sources

Constaté dans les sources : le champ de commentaire de l'`inpk` désigne une ressource `inpc`, ou l'ancienne `icmt`. Selon le « Installer 4.0.3 Technical Guide » :
- l'`inpc` format 1 porte une date (secondes depuis 1904), une version, la mémoire requise, l'ID d'une icône et celui d'une ressource `TEXT` de 32 Ko au plus, sans style ;
- l'`icmt` porte le texte lui-même, sans la mémoire ;
- la version s'écrit en décimal (100 pour 1.0) ou comme dans une ressource `vers` ;
- l'icône est une famille ICON, ICN#, icl4 ou icl8, d'ID 1024 ou plus, prise dans le script.

Les scripts du corpus, y compris ceux de l'Installer 4 (System 7.5, System Update 3.0), n'emploient que l'`icmt`, avec une version décimale et une icône ICON, parfois icl8.

## Comportement observé

Un premier essai porte sur un script écrit à la main : un `inpc` pour un paquet, un `icmt` pour l'autre. Exécuté en émulation (SE/30, System 7.0.1) :

- un petit bouton « i » apparaît à droite de chaque élément qui a un commentaire, et seulement de ceux-là ;
- le bouton ouvre une fenêtre modale : icône en haut à gauche, nom du paquet, taille, mémoire, version, date, puis le texte dans une zone qui défile, et un bouton OK que Retour actionne ;
- la taille est celle de l'`inpk`, en Ko : « zéro Ko » pour un paquet de moins d'1 Ko ;
- la mémoire de l'`inpc` est comptée en octets : 524 288 s'affiche « 512 Ko » ; l'`icmt` affiche « n/a » ;
- une version au format `vers` (`$02008000`) s'affiche « 2.0 », une version décimale (100) « 1.0 » ;
- la date suit le format du System : « Sun, Nov 1, 2026 » sous ces Systems anglais ;
- un champ à 0 s'affiche « n/a » ; une icône à 0 laisse l'icône par défaut, un Macintosh ;
- une ICN# seule suffit : ni ICON ni icl4 ni icl8 ne sont nécessaires.

## Kit

```yaml
packages:
  - name: Payload
    about:
      text: |                               # obligatoire
        Payload 2.0 installe le fichier Payload à la racine du disque cible.

        Une version plus récente déjà présente est conservée.
      version: 2.0                          # facultatif : 1 ou 2 chiffres, puis jusqu'à deux .chiffre
      date: 2026-11-01                      # facultatif
      memory: 512                           # facultatif, en Ko
      icon: { source: Icons.bin, id: 128 }  # facultatif
```

- `text` passe en MacRoman ; chaque fin de ligne devient un CR, et la dernière est retirée. Il compte de 1 à 32 000 caractères.
- `version` devient une version `vers` de diffusion finale : 2.0.1 donne `$02018000`.
- `date` devient le nombre de secondes depuis 1904 à minuit, l'horloge du Macintosh étant à l'heure locale. Un jour qui n'existe pas, ou hors de 1904 à 2039, est refusé : `2026-02-29: not a day from 1904 to 2039`.
- `memory` est multipliée par 1 024.
- `icon` désigne un fichier MacBinary, cherché comme une source (souvent l'application elle-même), et l'ID de sa famille d'icônes. Les ICN#, icl4, icl8 et ICON de cet ID sont copiées ; s'il n'y en a aucune : `Icons.bin holds no 'ICN#', 'icl4', 'icl8' or 'ICON' 129`.

Un champ absent vaut 0, et l'Installer affiche « n/a ».

## Script

InstallerScript écrit l'`inpc` format 1, de l'ID de l'`inpk` (1000 et suivants), la `TEXT` de même ID, et la famille d'icônes à 1024 plus le rang du paquet. Il emploie l'`inpc` plutôt que l'`icmt`, pour la mémoire et la longueur du texte. Le type `inpc` s'ajoute à `InstallerScriptTypes.r`, et le fichier de dépendances cite les fichiers d'icônes. Le script de démonstration commence ainsi :

```c
resource 'inpk' (1000) {
    showsOnCustom | dontForceRestart, 1000, kPayloadDataSize + kPayloadRsrcSize,
    "Payload", { 'infa', 1000 } };
resource 'inpc' (1000) { format1 { 0xE70C3180, 0x02008000, 524288, 1024, 1000 } };
data 'TEXT' (1000) {
    "Payload 2.0 installe le fichier Payload \0x88 la racine du disque ci"
    …
};
data 'ICN#' (1024) { /* icon, ICN# */
```

Le contrôle du script compilé accepte maintenant les `inpc`, les `TEXT` et les icônes, et vérifie que :
- chaque commentaire d'un paquet existe, `inpc` ou `icmt` ;
- chaque `inpc` a son texte, et son icône quand elle n'est pas à 0 ;
- chaque icône a un ID de 1024 ou plus.

## Tests sur l'hôte

- `tests/check-templates.py` : un vecteur `inpc` compilé avec nos types donne les octets du codec. Le corpus n'ayant pas d'`inpc`, la disposition repose sur le guide, et sur l'essai en émulation qui l'affiche correctement.
- `tests/check-script.py`, pour un paquet avec une fiche complète :
  - le commentaire de son `inpk` et les champs de son `inpc` ;
  - le texte en MacRoman avec ses CR ;
  - l'ICN# et l'icl4 copiées à 1024 ;
  - aucun commentaire pour l'autre paquet.
- Refusés par `check-script.py` : un jour qui n'existe pas, une version à trois chiffres, une icône absente de sa source, un texte vide. Le contrôle refuse aussi un `inpc` sans texte, un `inpc` sans icône, une icône d'ID 128 et un commentaire manquant.
- `ctest` : 5 tests sur 5 réussis.

## Démonstration en émulation

Le kit « Payload Kit » du contrat A0 reçoit deux fiches :
- **Payload :** fiche complète, avec un texte français accentué et une ICN# faite pour l'essai ;
- **Notes :** texte seul.

InstallerScript et MakeInstaller en font le disque de distribution. Sur la cible de Payload 1.0, l'installation personnalisée liste les deux paquets avec leur bouton « i » (première capture). Pour chacun, on clique sur son bouton, on capture la fiche, puis Retour la ferme.

| Machine, System | Fiche de Payload | Fiche de Notes |
| --- | --- | --- |
| SE/30, 7.0.1 | icône de l'essai ; taille « zéro Ko » ; mémoire « 512 Ko » ; version « 2.0 » ; date « Sun, Nov 1, 2026 » ; texte accentué intact, deux paragraphes (seconde capture) | icône par défaut ; mémoire, version et date « n/a » ; texte |
| Plus, 6.0.8 | identique | identique |

Codes de sortie : 0 pour chaque `snow-runner`, par fin de délai.

![Installation personnalisée : un bouton « i » pour chaque paquet qui a une fiche.](captures/20-liste-personnalisee.png)

*Installation personnalisée : un bouton « i » pour chaque paquet qui a une fiche.*

![La fiche du paquet Payload, sur SE/30 en System 7.0.1.](captures/20-fiche-du-paquet.png)

*La fiche du paquet Payload, sur SE/30 en System 7.0.1.*

## Limites

- Icônes en noir et blanc seulement à l'écran : l'icl4 et l'icl8 sont copiées, mais aucun banc couleur n'a ouvert de fiche. Sous QEMU, piloté au clavier, le bouton « i » n'est pas accessible.
- Aucun System français essayé : la date en français n'est pas vue.
- Version de diffusion finale seulement : ni alpha, ni bêta, ni développement.
- Non essayés : un texte proche de 32 000 caractères, l'`icmt` produit par l'outil (il n'en produit pas), Mac OS 8.1 et le matériel.
- Chaque cas a tourné une fois.

## Révisions

| Date | Révision |
| --- | --- |
| 1er novembre 2026 | Rédaction. |
