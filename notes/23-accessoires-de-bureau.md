# 23 · Accessoires de bureau selon le System de la cible

[English](en/23-desk-accessories.md) · [Index des notes](README.md)

Hôte : macOS, toolchain Retro68 locale (Rez, libhfs, hfsutils, `m68k-apple-macos-gcc`). Banc des notes 16 et 17 : Snow v1.5.0 par `snow-runner` du dépôt Mamba, révision `c1023ed`. Machines :
- Macintosh Plus de 4 Mo, ROM `4D1F8172`, System 6.0.8 anglais avec son vrai Finder ;
- SE/30 de 8 Mo, System 7.0.1 anglais.

Installer 4.0.3 français du corpus. Révision de ce dépôt : `5bdc897` et les changements de cette note. Statut : exécuté sur l'hôte et en émulation ; rien n'a été essayé sur matériel. Date : 2 novembre 2026.

## Problème

Avant System 7, un accessoire de bureau n'est pas un fichier : c'est une ressource `DRVR` du fichier System, avec les ressources qu'elle possède, que Font/DA Mover copie depuis une valise. À partir de System 7, la valise elle-même va dans le dossier Apple Menu Items. Le guide de l'Installer 4.0.3 décrit les deux installations, « Installing Desk Accessories » :
- un `inra` qui copie le `DRVR` par nom, avec l'ID cible 0, avant System 7 ;
- un `infa` ordinaire vers le menu Pomme à partir de System 7.

L'Installer ne choisit pas entre les deux. Essai du 1er novembre 2026, avec la valise de Note Pad rangée dans `special-amnu` :
- **cible en 7.0.1 :** la valise va dans Apple Menu Items ;
- **cible en 6.0.8 :** elle est simplement posée dans le System Folder ; le System n'est pas modifié et le menu Pomme ne montre pas Note Pad, même au démarrage sur ce disque.

Le kit de Mamba installe Wi-Fi DA 1.4 (joshua stein, licence ISC) sur les deux familles de System. L'utilisateur a demandé le 2 novembre 2026 :
- un aiguillage automatique, sans clé de kit ;
- une lecture de version générique, valable pour tout accessoire de bureau.

## Où un accessoire de bureau garde sa version

Le `DRVR` d'un accessoire de bureau ne porte pas toujours de version. Celui de Wi-Fi DA a quatre octets nuls après son nom. THINK C réserve 32 octets au nom, et le code commence à l'offset `$32`.

Une fois l'accessoire copié dans le System, sa valise n'existe plus : la `vers` 1 de la valise reste dehors, et doit rester dehors, puisque la `vers` 1 du System est celle du System. Les dates ne servent pas non plus : une ressource n'a pas de date, et celles du fichier System changent à chaque écriture.

En revanche, les ressources que possède le `DRVR` (Inside Macintosh I-109) le suivent dans le System, quel que soit l'outil qui l'installe. Elles prennent alors les IDs de son nouveau numéro. Constaté sur les deux accessoires disponibles :

| Accessoire | `vers` 1 de la valise | Version parmi les ressources possédées |
| --- | --- | --- |
| Note Pad 7.0 (System 7.0.1) | aucune ; `vers` 2 en 7.0.1 | une `vers` possédée, -15999 (sous-indice 1) : `$07008000` |
| Wi-Fi DA 1.4 | `$01408000`, texte « 1.4 » | pas de `vers` ; le texte « v1.4 » au début de la `dast` -16000 (sous-indice 0), version à l'octet 2 |

InstallerScript cherche donc la version d'un accessoire parmi les ressources possédées par son `DRVR`, dans cet ordre :

1. une seule `vers` possédée : sa valeur ;
2. sinon, le texte court de la `vers` 1 de la valise, cherché dans toutes les ressources possédées, quel que soit leur type.
   - Le texte doit se relire en la valeur de cette `vers` 1.
   - Il ne doit pas être précédé d'un chiffre ni d'un point.
   - Il doit apparaître une seule fois.
   - InstallerScript retient l'endroit : type, sous-indice, offset.
3. sinon, aucune version : un avertissement dit que l'accessoire ne sera installé que là où il est absent.

Le texte se lit comme une `vers` le range :
- un ou deux chiffres, un point, un chiffre ;
- éventuellement un point et un chiffre ;
- éventuellement `d`, `a` ou `b` suivi d'un ou deux chiffres.

« 1.10 » et « 1.4.1.2 » ne se lisent pas, plutôt que d'être pris pour moins.

## Ce qu'écrit InstallerScript

**Détection.** Un fichier de `files` destiné à `apple-menu-items` est un accessoire de bureau quand sa source contient un `DRVR` dont le nom commence par un octet nul, la marque des accessoires de bureau. Il n'y a pas de nouvelle clé.

**Refus.** InstallerScript refuse :
- une valise de plusieurs accessoires ;
- un `DRVR` hors des IDs 0 à 63, qui ne peut rien posséder ;
- un accessoire qui partage son paquet avec un autre fichier, une suppression ou une ressource.

`shortcut:` un accessoire seul dans son paquet évite qu'un atome appartienne aux deux paquets visibles décrits ci-dessous, ce que la règle de profil 2 interdit. Il faudra lever cette limite si un kit a besoin d'un accessoire et d'autres fichiers dans un même paquet.

**Deux paquets par accessoire.**

| Ressource | Rôle |
| --- | --- |
| `inpk` 1000 + n | le paquet pour System 7 : l'`infa` du fichier dans `special-amnu`, comparé par `useVersProcToCompare` avec l'`invc` 3000 + i |
| `inpk` 1500 + n | le paquet pour System 6 : un `inra` 3000 + i, avec `deleteWhenInstalling`, `copy`, `leaveAloneIfNewer` et `tgtRequired`, par nom (sans `byID`), ID cible 0, comparé par le même `invc` ; il force le redémarrage |
| `infn` 3000 + i, `invc` 3000 + i | une copie de `deskAccessoryVersion` |
| `infn` 3500 + i, `inrf` 3500 + 3i à 3502 + 3i | une copie de `checkDeskAccessory` et ses trois questions : version illisible, plus récent, à jour |

Les deux codes portent le même bloc de paramètres, signé `'MIda'`. Il contient :
- la version de la source ;
- le type, le sous-indice et l'offset de la ressource possédée qui porte la version ;
- la place : `vers` possédée, texte, ou aucune ;
- le nom du `DRVR` ;
- le nom du fichier.

**Les deux fonctions 68000** ([functions/resource-functions.c](../functions/resource-functions.c)) :

- `deskAccessoryVersion`, l'`invc` des deux atomes. Le guide dit qu'à son appel, le fichier de ressources courant est le fichier cible : le System pour l'`inra`, la valise pour l'`infa`.
  - La fonction lit `CurMap`, puis demande le nom, le volume et le dossier de ce fichier par `PBGetFCBInfo`.
  - Elle ouvre son fork de ressources en lecture seule, par un chemin à elle, sans le Resource Manager.
  - Elle y cherche le `DRVR` par nom, calcule le premier ID qu'il possède d'après l'ID qu'il porte, et lit la version.
  - Une version illisible donne `$FFFFFFFF`, que l'Installer compare sans signe : la cible est gardée, comme pour les ressources du System ([note 16](16-ressources-du-system.md)).
- `checkDeskAccessory`, la fonction de règle. Elle ouvre le System de la cible et lit sa `vers` 1.
  - **À partir de `$07000000` :** elle cherche le nom du dossier `amnu` dans la `fld#` 0 de ce System, ce qui reprend l'ordre de recherche de l'Installer ([note 17](17-dossiers-speciaux-et-system-7.md)). Elle ouvre la valise de ce nom dans ce dossier.
  - **Avant `$07000000` :** elle lit le System lui-même.
  - Un fichier de ce nom sans l'accessoire compte comme version illisible.

**Règles.**
- Le framework 765 pose `kTargetSystem7`, par `checkFileVersion` sur `special-macs:System` à `$07000000` (la règle 4 admet cette lecture, comme pour `min-system`), puis les trois faits de chaque accessoire.
- En installation standard, l'ensemble d'un accessoire dit, dans l'ordre : pas de System, version illisible, « à jour ». Il ajoute ensuite le paquet 1000 + n si `kTargetSystem7`, sinon le paquet 1500 + n.
- En installation personnalisée, deux règles exclusives listent l'un ou l'autre paquet, si l'accessoire n'est ni plus récent ni illisible.
- `--check` reconnaît les deux codes, octet pour octet hors de leur bloc. Il vérifie la règle 4 : le bloc d'une copie de `checkDeskAccessory` est celui de l'`invc` d'un atome qui copie, et compare la même version.

Contrat pour un accessoire de bureau, sur le modèle du § 3 du plan :

| Situation | Installation standard | Installation personnalisée |
| --- | --- | --- |
| Absent | installé, au bon endroit | proposé |
| Plus ancien | remplacé | proposé |
| Même version | « à jour » | proposé pour réparation |
| Plus récent | conservé, « à jour » | non proposé |
| Présent, version illisible ou introuvable | conservé, message à l'écran | non proposé |

## Essais sur l'hôte

`ctest --test-dir build` passe : 5 tests sur 5.

- `unit-tests` : lecture du texte de version, cas acceptés et refusés ; `vers` possédée ; premier ID possédé ; blocs `'MIda'` écrits puis relus, code modifié refusé, une fonction prise pour l'autre refusée.
- `script` : kit de deux accessoires construits par Rez, l'un à version en texte dans un `'STR '` possédé, l'autre à `vers` possédée. Le test vérifie :
  - les atomes, les deux paquets et les drapeaux ;
  - les blocs dans les codes et les nombres de règles ;
  - les deux règles exclusives de l'installation personnalisée ;
  - `--check`.

  Il vérifie aussi les avertissements (version écrite deux fois, pas de version) et les refus (accessoire avec un autre fichier, deux accessoires dans une valise). Trois variantes fautives du script sont refusées par `--check` : version d'atome différente, `invc` d'un autre code, question inconnue.

## Essais sous Snow

Kit d'essai « DA Test » de deux paquets, « Wi-Fi » (Wi-Fi DA 1.4) et « Note Pad » (valise de Note Pad 7.0 tirée de System 7.0.1). Deux copies de Wi-Fi DA, en 1.3 et en 1.5, servent aux cas plus ancien et plus récent. Elles ne diffèrent de l'originale que par la `vers` 1 et le texte de la `dast`. Les fichiers restent hors du dépôt.

Commandes, depuis ce dépôt, `$K` étant le dossier d'un cas qui contient `cible.hda` :
- cible 6.0.8 : volume « Cible » à System Folder 6.0.8, Alarm Clock en `DRVR` 12 ;
- cible 7.0.1 : volume « Cible » des notes 17 et 22.

```bash
build/InstallerScript kit.yaml -o "DA Test Script.bin"
build/MakeInstaller kit.yaml --installer "$INSTALLER_403" --script "DA Test Script.bin" -o dist.hda \
    --driver-from boot608.hda
# Plus en 6.0.8, installation standard sur Cible
DIST=dist.hda SECONDS_RUN=200 bash prototypes/install-test/snow-install.sh "$K" - s \
    --double-click 471,180,42000 --double-click 192,146,55000 --double-click 204,175,58000 \
    --screenshot-at 100000 --click 245,285,112000 --screenshot-at 115000 --click 406,290,118000 \
    --screenshot-at 135000 --click 377,252,145000 --drag 185,9,185,123,160000 --screenshot-at 170000
# SE/30 en 7.0.1, installation standard, puis personnalisée
INSTX=40 INSTY=92 bash prototypes/install-test/finder-install.sh "$K" dist.hda s std
INSTX=40 INSTY=92 bash prototypes/install-test/finder-install.sh "$K" dist.hda s custom
```

Sous 6.0.8, la fenêtre du disque du kit s'ouvre d'un démarrage à l'autre à l'une de deux hauteurs. Les premiers passages ne faisaient qu'un double-clic, à `204,170` ou à `192,146`. Trois d'entre eux sont tombés sur le nom de l'icône, ce qui ouvre l'édition du nom, et l'Installer est resté fermé ; ils ont été refaits. Le dernier passage fait les deux doubles-clics ci-dessus, qui couvrent les deux hauteurs : celui qui manque l'icône tombe dans le vide.

Pour l'installation personnalisée sous 6.0.8, la suite des clics après « Lecteur » est :

```text
--drag 134,63,134,84,116000 --click 38,98,124000 --click 406,290,130000 --click 377,252,160000
```

Elle passe en installation personnalisée et coche le premier paquet.

Chaque `snow-runner` sort avec le code 0, par fin de délai. Les cibles sont relues après l'extinction (Shut Down sous 6.0.8, Put Away sous 7.0.1), par hfsutils sur la copie que Snow laisse. Le System est copié en MacBinary et sa carte de ressources est relue.

| Cas | Machine, cible | Écran | Cible après |
| --- | --- | --- | --- |
| neuf | Plus, 6.0.8 | « Wi-Fi », « Note Pad » | Note Pad en `DRVR` 21, Wi-Fi en `DRVR` 22 : l'ID 12 de la source est pris par Alarm Clock, qui reste intact. Ressources possédées renumérotées en -15712 et -15680 (`dast`, `STR#`, `DLOG`, `DITL`, `MENU`, `PICT`, `DATA`, `vers` -15711 de Note Pad, icônes, `BNDL`, `FREF`) ; `vers` 1, `FREF` 128 et `wifi` 0 de la valise non copiées. Aucune valise posée dans le System Folder |
| neuf | SE/30, 7.0.1 | sur le disque de démarrage, avant « Lecteur » : « Wi-Fi », « Note Pad is up to date. » (la `vers` possédée du Note Pad de ce System, lue dans son Apple Menu Items) ; sur Cible : « Wi-Fi », « Note Pad » | les deux valises dans Apple Menu Items, System inchangé |
| réinstallation | Plus, 6.0.8 | « Wi-Fi is up to date. », « Note Pad is up to date. » (capture) | inchangée |
| réinstallation | SE/30, 7.0.1 | les deux « up to date » | inchangée |
| 1.3 installé, puis kit 1.4 | Plus, 6.0.8 | « Wi-Fi », « Note Pad » | un seul `DRVR` Wi-Fi, en 1.4 ; l'ancien et sa `dast` supprimés |
| 1.3 installé, puis kit 1.4 | SE/30, 7.0.1 | « Wi-Fi », « Note Pad » | valise 1.4 |
| 1.5 installé, puis kit 1.4 | Plus, 6.0.8 | « Wi-Fi is up to date. », « Note Pad » | Wi-Fi 1.5 gardé ; Note Pad ajouté |
| 1.5 installé, puis kit 1.4 | SE/30, 7.0.1 | « Wi-Fi is up to date. », « Note Pad » | valise 1.5 gardée ; Note Pad ajouté |
| personnalisée, Wi-Fi coché | Plus, 6.0.8 | « Wi-Fi » et « Note Pad » listés une fois ; espace requis 42 Ko, le `DRVR` et ses ressources (capture) | Wi-Fi dans le System seulement |
| personnalisée, Wi-Fi coché | SE/30, 7.0.1 | listés une fois ; espace requis 43 Ko, la valise | Wi-Fi dans Apple Menu Items seulement |

Le System 6.0.8 du cas neuf a ensuite été posé à la place de celui d'une copie du disque de démarrage 6.0.8, car la cible n'a pas de blocs de démarrage. Après démarrage, le menu Pomme montre Note Pad et Wi-Fi (capture). Choisi dans ce menu, Wi-Fi ouvre son menu « Wi-Fi » et sa fenêtre, qui dit « No Device Found » faute de BlueSCSI dans Snow. L'accessoire trouve donc ses ressources sous leurs nouveaux IDs.

![Installation standard sous System 6.0.8, sur une cible où les deux accessoires sont déjà installés.](captures/23-a-jour-608.png)

*Installation standard sous System 6.0.8, sur une cible où les deux accessoires sont déjà installés.*

![Installation personnalisée sous System 6.0.8 : chaque accessoire listé une fois, dans le paquet pour System 6.](captures/23-personnalisee-608.png)

*Installation personnalisée sous System 6.0.8 : chaque accessoire listé une fois, dans le paquet pour System 6.*

![Menu Pomme du System 6.0.8 après installation : Note Pad et Wi-Fi, renumérotés en 21 et 22.](captures/23-menu-pomme-608.png)

*Menu Pomme du System 6.0.8 après installation : Note Pad et Wi-Fi, renumérotés en 21 et 22.*

## Enseignements

- **Constaté en émulation.** L'Installer 4.0.3 renumérote un accessoire copié par nom avec l'ID cible 0, ses ressources possédées comprises, comme le guide l'annonce. Sur le System 6.0.8 d'origine, où l'ID 12 est pris, rien n'est écrasé.
- **Constaté en émulation.** Avec `deleteWhenInstalling`, l'accessoire de même nom et ses ressources possédées sont supprimés avant la copie : aucune ressource de l'ancienne version ne reste.
- **Constaté en émulation.** La version lue dans une ressource possédée fonctionne après renumérotation, dans le System comme dans la valise, et sur le disque de démarrage actif.

## Limites

- Non essayés :
  - System 6.0.7 ;
  - System 7.5.3 et Mac OS 8.1 ;
  - Installer 4.0 ;
  - une cible en System 7 installée depuis un Macintosh démarré en System 6 ;
  - un accessoire déjà présent sous un autre nom ;
  - le matériel.
- **Plus récent sous System 6.** Les règles écartent le paquet, si bien que l'`inra` ne s'est jamais exécuté sur un accessoire plus récent. On ne sait pas si `deleteWhenInstalling` l'emporterait alors sur `leaveAloneIfNewer` ; le cas n'est atteint par aucun chemin du script.
- **Méthode vérifiée sur deux accessoires seulement.** Elle suppose que la version garde la même place d'une version de l'accessoire à la suivante. Si l'auteur la déplace ou la récrit autrement, elle devient illisible et l'accessoire installé est conservé.
- **Accessoire seul dans son paquet** (voir `shortcut:` plus haut).
- **Banc.** Le double-clic sur l'Installer sous 6.0.8 dépend de la position de la fenêtre du disque.

## Révisions

| Date | Révision |
| --- | --- |
| 2 novembre 2026 | Rédaction. |
