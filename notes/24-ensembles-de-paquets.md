# 24 · Ensembles de paquets et installation standard choisie

[English](en/24-bundles.md) · [Index des notes](README.md)

Hôte : macOS, toolchain Retro68 locale. Banc de la [note 23](23-accessoires-de-bureau.md) : Snow v1.5.0 par `snow-runner` du dépôt Mamba, révision `c1023ed`. Machines :
- Macintosh Plus de 4 Mo, System 6.0.8 anglais avec son vrai Finder ;
- SE/30 de 8 Mo, System 7.0.1 anglais.

Installer 4.0.3 **américain** du SDK 4.0.3 (dossier « Installer 4.0.3 », `vers` 1 en 4.0.3, région 0). Révision de ce dépôt : `c2a50be` et les changements de cette note. Statut : exécuté sur l'hôte et en émulation ; rien n'a été essayé sur matériel. Date : 2 novembre 2026.

## Besoin

L'installeur complet de Mamba propose trois choix, décidés par l'utilisateur le 2 novembre 2026 :
- Mamba pour BlueSCSI Wi-Fi, par défaut ;
- Mamba pour une autre carte Ethernet ;
- chaque composant seul.

L'Installer 4.0.3 n'a que deux modes, installation standard et installation personnalisée. Les choix nommés sont donc :
- des **ensembles** en tête de la liste personnalisée ;
- et, pour l'installation standard, **l'ensemble qu'elle installe**.

Les scripts de System 7.5 d'Apple listent déjà des ensembles de ce genre, par exemple « Minimal System for this Macintosh ».

## Clés du kit

```yaml
easy-install: Everything          # facultatif : l'installation standard n'installe que cet ensemble
bundles:                          # facultatif : en tête de l'installation personnalisée
  - name: Everything
    description: Everything: Readme, Wi-Fi and Note Pad.  # première ligne de l'installation standard
    about: { text: ... }          # fiche, comme celle d'un paquet
    packages: [Wi-Fi, Note Pad, Readme]
```

InstallerScript refuse :
- un ensemble qui nomme un paquet absent, ou un nom porté par plusieurs paquets ;
- un ensemble qui porte le nom d'un paquet ou d'un autre ensemble ;
- un paquet nommé deux fois dans un ensemble ;
- une clé `easy-install` qui ne nomme aucun ensemble.

Sans `easy-install`, l'installation standard reste celle d'avant : tous les paquets.

## Ce qu'écrit InstallerScript

**Paquets d'ensemble.**
- Un ensemble est un `inpk` visible, de 2000 + i, qui reprend les parties (`infa`, `inra`) de ses paquets.
- Sa taille est la somme des leurs.
- Il force le redémarrage si l'un d'eux le fait.
- Sa fiche est un `inpc` et un `TEXT` de 2000 + i, avec une icône en 1536 + i.
- Un ensemble qui contient un accessoire de bureau est écrit deux fois, comme le paquet de l'accessoire : 2000 + i pour System 7 et 2500 + i pour System 6.

**Installation personnalisée.**
- Les règles des ensembles viennent avant celles des paquets.
- La règle d'un ensemble réunit les conditions de chacun de ses paquets, sans doublon. Un ensemble n'est donc listé que si chacun de ses paquets le serait : rien de plus récent, sans version ou illisible sur la cible, et un System là où il en faut un.
- Avec un accessoire, deux règles exclusives choisissent la variante selon `kTargetSystem7`.

**Installation standard.**
- Avec `easy-install`, seuls les paquets de l'ensemble ont un groupe de règles, inchangé.
- La description de l'ensemble vient d'abord, dans un groupe à elle.

**Règle de profil 2, révisée.** Jusqu'ici, un atome protégé par version n'appartenait qu'à un seul paquet visible : sinon, masquer le paquet d'un composant plus récent ne protégeait pas ce composant, atteint par l'autre paquet. Un ensemble partage forcément les atomes de ses paquets. La règle devient :

> Un atome protégé peut appartenir à plusieurs paquets visibles s'il existe parmi eux un paquet, le sien, qui remplit trois conditions :
> - les assertions qui le masquent dans le framework 766 masquent aussi chacun des autres ;
> - aucune règle de l'installation standard n'ajoute ces autres paquets ;
> - chacun est ajouté par au moins une règle du framework 766.

`--check` le vérifie sur les octets. Pour un paquet ajouté par plusieurs règles du framework 766, il retient l'intersection de leurs assertions négatives.

Le contrat du § 3 du plan est donc tenu : un composant plus récent sur la cible masque son paquet et chaque ensemble qui le contient. Les autres paquets restent proposés un par un.

## Essais sur l'hôte

`ctest --test-dir build` : 5 tests sur 5. Le test `disk` échoue environ une fois sur 25, sans lien avec ce changement ; il passe aux trois passages suivants.

Le test `script` vérifie :
- les parties des ensembles et leur variante pour System 6 ;
- la fiche d'un ensemble ;
- l'ordre de la liste personnalisée : ensembles d'abord, variantes pour System 6 comprises ;
- les quatre conditions de l'ensemble « Both » ;
- l'installation standard limitée à l'ensemble, après sa description ;
- `--check` ;
- quatre kits fautifs refusés ;
- un script fautif refusé, où l'installation standard ajoute un ensemble (règle 2).

Le cas fautif d'avant, un atome dans deux paquets visibles dont l'un n'est ajouté par aucune règle, reste refusé.

## Essais sous Snow

Kit « Bundle Test », hors du dépôt :
- **paquets :** Wi-Fi (Wi-Fi DA 1.4), Note Pad (7.0), et deux fichiers texte à la racine, Readme et Extra, en version 1.0 ;
- **ensembles :** « Everything » (Wi-Fi, Note Pad, Readme), l'ensemble de l'installation standard, et « Readme and Extra ».

Commandes de la note 23. Sous 6.0.8, avec six fichiers sur le disque, l'Installer est la troisième icône ; il est ouvert par `--double-click 255,141,55000 --double-click 267,168,58000`. Sous 7.0.1, il est ouvert par `INSTX=166 INSTY=92`. Chaque `snow-runner` sort avec le code 0.

| Cas | Machine, cible | Écran | Cible après |
| --- | --- | --- | --- |
| personnalisée, premier élément coché | Plus, 6.0.8 neuve | « Everything » avec son bouton « i », « Readme and Extra », puis Wi-Fi, Note Pad, Readme, Extra ; taille 50 K (capture) | Wi-Fi et Note Pad dans le System (`DRVR` 22 et 21), Readme à la racine |
| personnalisée, premier élément coché | SE/30, 7.0.1 neuve | même liste | Wi-Fi et Note Pad dans Apple Menu Items, Readme à la racine |
| personnalisée, premier élément coché | SE/30, 7.0.1 où Wi-Fi 1.5 est installé | « Readme and Extra », Note Pad, Readme, Extra : « Everything » et Wi-Fi masqués (capture) | Readme et Extra ; Wi-Fi 1.5 gardé |
| standard | Plus, 6.0.8 neuve | la description de l'ensemble, puis Wi-Fi, Note Pad (voir ci-dessous) | Wi-Fi, Note Pad et Readme ; pas Extra |
| standard, description changée | Plus, 6.0.8 neuve | « Everything: Readme, Wi-Fi and Note Pad. », Wi-Fi, Note Pad, Readme (capture) | non relue |

**Texte de l'installation standard.** Avec la description « Everything: Wi-Fi, Note Pad and Readme », la ligne « Readme » n'apparaît pas, bien que Readme soit installé. La description se termine par « Readme » et un retour chariot, exactement la ligne de Readme. Une fois la description changée, la ligne réapparaît. L'Installer 4.0.3 n'ajoute donc pas un texte déjà contenu dans la zone, retour chariot compris. Constaté en émulation, sur un cas ; le schéma le signale.

![Installation personnalisée sous System 6.0.8 : les ensembles en tête, puis les paquets.](captures/24-liste-personnalisee-608.png)

*Installation personnalisée sous System 6.0.8 : les ensembles en tête, puis les paquets.*

![Installation personnalisée sous System 7.0.1, Wi-Fi 1.5 sur la cible : l'ensemble qui contient Wi-Fi et le paquet Wi-Fi ne sont pas listés.](captures/24-ensemble-masque-701.png)

*Installation personnalisée sous System 7.0.1, Wi-Fi 1.5 sur la cible : l'ensemble qui contient Wi-Fi et le paquet Wi-Fi ne sont pas listés.*

![Installation standard réduite à l'ensemble « Everything », sa description en tête.](captures/24-installation-standard-608.png)

*Installation standard réduite à l'ensemble « Everything », sa description en tête.*

## Limites

- **Ensemble masqué en entier.** Un ensemble disparaît dès qu'un seul de ses composants est plus récent sur la cible : on installe alors les autres un par un. L'Installer ne permet pas de retirer un atome d'un paquet selon la cible.
- **Non essayés :**
  - un ensemble avec des ressources du System ou des suppressions ;
  - System 6.0.7, 7.5.3 et 8.1 ;
  - le matériel.
- **Banc.** L'installation standard du cas de la description changée n'a été suivie qu'à l'écran.

## Révisions

| Date | Révision |
| --- | --- |
| 2 novembre 2026 | Rédaction. |
