# 25 · Conditions sur la cible : fichier exigé, fichier qui écarte un paquet

[English](en/25-target-conditions.md) · [Index des notes](README.md)

Hôte : macOS, toolchain Retro68 locale. Banc des notes 23 et 24 : Snow v1.5.0 par `snow-runner` du dépôt Mamba, révision `c1023ed`. Machines :
- Macintosh Plus de 4 Mo, System 6.0.8 anglais ;
- SE/30 de 8 Mo, System 7.0.1 anglais.

Installer 4.0.3 américain du SDK. Révision de ce dépôt : `c2a50be`, plus les ensembles de la note 24 et les changements de cette note. Statut : exécuté sur l'hôte et en émulation ; rien n'a été essayé sur matériel. Date : 2 novembre 2026.

## Besoin

Le kit de Mamba installe Mamba, MacTCP, EtherTalk Phase 2, le shell Ethernet, le driver DaynaPORT et Wi-Fi DA. Il laisse AppleTalk et le tableau de bord Network aux Network Software Installer d'Apple : leur mise à jour passe par du code d'Apple qui retouche les listes `ROv#` du System. Deux conditions manquaient, décidées avec l'utilisateur le 2 novembre 2026 :

- **un composant écarté quand un autre le remplace.** MacTCP et EtherTalk ne doivent pas être posés sous Open Transport. Le tableau de bord TCP/IP d'Open Transport a le même type et le même créateur que MacTCP (`cdev`/`ztcp`), et AppleTalk le même que Network (`cdev`/`atdv`). La présence d'Open Transport se lit sur ses fichiers, par exemple « Open Transport Library » dans Extensions, et non sur la version du System : 7.5.3 à 7.5.5 tournent avec ou sans lui ;
- **un fichier exigé avant toute installation.** Sous System 6, MacTCP n'atteint l'Ethernet qu'avec AppleTalk 58. Sans lui, mieux vaut ne rien poser et dire d'abord d'installer AppleTalk.

## Clés du kit

```yaml
requires:                                  # avant toute installation
  - name: AppleTalk
    folder: system-folder
    version: "58.0"                        # sa 'vers' 1, ou plus récente
    before-system: "7.0"                   # vérifié seulement sous un System plus ancien
    message: System 6 needs AppleTalk 58 first ...
packages:
  - name: MacTCP
    unless-present:                        # le paquet est écarté si l'un de ces fichiers existe
      - { name: Open Transport Library, folder: extensions }
```

## Ce qu'écrit InstallerScript

**Fichiers seulement cherchés.** Un fichier de `requires` ou de `unless-present` a un `intf` de 4000 + i, sans type ni créateur, écrit une fois par chemin.

**Faits du framework 765.**
- `kProbe<ID>Present` : le fichier a un fork de données ou un fork de ressources.
- Par borne `before-system` : `kTargetSystemFrom<version>`, par `checkFileVersion` sur `special-macs:System`.
- Par exigence : `kRequirement<n>Met`, par `checkFileRsrcForkExists` puis `checkFileVersion` sur le fichier.

**Exigence non remplie.** Ses clauses sont : un System sur la cible, plus ancien que la borne s'il y en a une, et l'exigence non remplie.
- En installation standard, un premier ensemble affiche le message par `reportVolError`, ce qui grise Install, comme `min-system` (note 21). Chaque paquet commence par une règle muette sur la même condition.
- En installation personnalisée, la même règle avec message vient en tête.

**Fichier qui écarte un paquet.**
- En installation standard : « X is left out: Y is on the target disk. »
- En installation personnalisée, le paquet n'est pas listé. L'assertion s'ajoute donc aux conditions du paquet, et aussi à celles des ensembles qui le contiennent (note 24).

**Règle de profil 4, assouplie.** `--check` refusait toute lecture de version d'un fichier qu'aucun atome ne compare, sauf le System de la cible. Il ne refuse plus que la lecture de version d'un fichier qu'un atome copie ou supprime sans comparer cette version. Un fichier qu'aucun atome ne touche ne protège rien par sa version. La règle garde son objet : la règle qui ajoute un paquet lit la même version que ses atomes.

## Essais sur l'hôte

`ctest --test-dir build` : le test `script` passe. Le test `disk` échoue toujours environ une fois sur 25, sans lien avec ce changement.

Le test `script` vérifie :
- les deux `intf` cherchés ;
- le message de l'exigence en tête de l'installation standard ;
- la règle muette puis la règle « left out » du paquet ;
- l'exigence et le masquage en installation personnalisée ;
- la lecture des versions dans le framework 765 ;
- `--check`.

Côté règle 4 :
- un fichier qu'aucun atome ne touche est désormais accepté ;
- un fichier qu'un atome supprime, sans comparer sa version, reste refusé.

## Essais sous Snow

Avec le kit de Mamba : son disque attaché en SCSI 2, l'Installer ouvert depuis le Finder, « Continue » sur l'écran d'accueil, « Switch Disk » jusqu'à la cible, installation standard.

| Cible | Écran | Cible après |
| --- | --- | --- |
| Plus, 6.0.8 neuve, sans fichier AppleTalk | « System 6 needs AppleTalk 58 first: install it with Network Software Installer 1.4.5, then run this Installer again. », Install grisé | non modifiée |
| Plus, 6.0.8 avec AppleTalk 58.0 (installeur DaynaPORT 7.5.3 déjà passé) | l'ensemble « Mamba for BlueSCSI Wi-Fi », MacTCP et driver DaynaPORT « up to date » | Mamba, EtherTalk 2.5.6, shell 127.2, Wi-Fi en `DRVR` 21 |
| SE/30, 7.0.1 sans Open Transport | même ensemble ; l'exigence n'est pas vérifiée au-dessus de 7.0 | Mamba, EtherTalk 2.5.6, shell, Wi-Fi dans Apple Menu Items |

Sur les deux cibles installées, le banc réseau de Mamba passe, avec le Mamba posé par l'installeur.

## Limites

- **`unless-present` non essayé sous Snow avec Open Transport présent** : seul son script a été vérifié sur l'hôte.
- **Une exigence porte sur une version de `vers` 1.** Un fichier sans `vers` 1 ne la remplit jamais.
- **Les messages s'écrivent en anglais**, comme le reste du kit.

## Révisions

| Date | Révision |
| --- | --- |
| 2 novembre 2026 | Rédaction. |
