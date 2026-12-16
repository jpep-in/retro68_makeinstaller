# 01 · Références

[English](en/01-references.md) · [Index des notes](README.md)

Sources consultées pour l'étude, avec leurs liens. Aucun fichier d'Apple ni de tiers n'est publié dans ce dépôt, et aucune ligne n'en est reprise dans les outils ([registre de provenance](../PROVENANCE.md)). Dans les commandes des notes, les noms entre chevrons (`<Installer 4.0.3.bin>`, `<scripts>`) désignent ces fichiers, en MacBinary, que chacun tire de ses propres supports.

## Kits de développement de l'Installer d'Apple

| Kit | Contenu employé | Source |
| --- | --- | --- |
| Installer 3.4 SDK | « Installer 3.4 Scripting Guide » (17 septembre 1992), « ScriptCheck 3.4b2 Guide », `InstallerTypes.r` (3.3), interfaces et exemples des action atoms, Installer 3.4, ScriptCheck 3.4b2, notes de version | [Apple Developer CD Series, October 1992](https://discmaster.textfiles.com/browse/31883/Apple_Developer_CD_Series_October_1992_The_Hexorcist.iso/Tools%20%26%20Apps/Misc.%20Utilities/Installer%203.4) |
| Installer 4.0.3 SDK | Installer 4.0.3 et sa version de débogage, « Installer 4.0.3 Technical Guide », guide des erreurs, aperçu du SDK, ScriptCheck 4.0.3 et son guide, `InstallerTypes.r` et `ScriptCheckTypes.r` 4.0.3, interfaces des extensions de code, 22 exemples (dont « File Compare by Procedure » et « Install PowerMac »), InstaCompOne 1.0, Installer Debugger 4.0 | [Dev.CD Feb 95, Tool Chest](https://discmaster.textfiles.com/browse/32719/Dev.CD%20Feb%2095/Dev.CD%20Feb%2095.toast/Tool%20Chest/Developer%20Utilities/Installer%204.0.3%20SDK) ; versions texte des documents par la vue « text » de discmaster |

Les deux kits ont été téléchargés le 30 octobre 2026 par [prototypes/discmaster-fetch.py](../prototypes/discmaster-fetch.py).

## Documentation d'Apple en ligne

- [Notes de version de l'Installer 4.0.3](https://discmaster.textfiles.com/view/32719/Dev.CD%20Feb%2095/Dev.CD%20Feb%2095.toast/Tool%20Chest/Developer%20Utilities/Installer%204.0.3%20SDK/Installer%204.0.3/%20Installer%204.0.3%20Release%20Notes).
- [Technical Note PT11, Apple's Multidisk Installer](https://leopard-adc.pepas.com/technotes/pt/pt_11.html) : Installer 3.2, types de scripts `cfbj` et `bjbc`, licence.
- [Technical Note PT520, Installer Q&As](https://leopard-adc.pepas.com/technotes/pt/pt_520.html) : dates, annulation, compression.
- [Inside Macintosh, volume IV](https://vintageapple.org/inside_o/pdf/Inside_Macintosh_Volume_IV_1986.pdf) : File Manager HFS, Resource Manager, format du fork de ressources.
- [Apple II File Type Note $E0/$0005](https://web.archive.org/web/20030514140614/http://web.pdx.edu/~heiss/technotes/ftyp/ftn.e0.0005.html) (mai 1992, copie archivée) : format d'une image de Disk Copy 4.2, lu par MakeInstaller ([note 27](27-dossier-rempli-depuis-une-image.md)).
- « Apple Directions », avril 1994, p. 17 : Installer 4.0 et compatibilité des scripts 3.1 à 3.4.x (non relu).

## Outils

- [Retro68](https://github.com/autc04/Retro68) : Rez, GCC m68k, en-têtes, `add_application()` ; fichiers lus dans la [note 06](06-retro68-outils-et-nommage.md), à la révision [`d773197`](https://github.com/autc04/Retro68/commit/d77319746eb37be026af760c7cde461e552c3585) et sur `master` le 31 octobre 2026.
- [hfsutils et libhfs](https://www.mars.org/home/rob/proj/hfs/), installés avec la toolchain de Retro68.
- [Snow](https://github.com/twvd/snow), émulateur du banc, par `snow-runner` du dépôt Mamba.
- [Mini vMac](https://www.gryphel.com/c/minivmac/start.html) : image de System 6.0.8 du banc.
- [discmaster.textfiles.com](https://discmaster.textfiles.com/) : archive des CD de développement d'Apple.
- [Wi-Fi DA](https://amendhub.com/jcs/wifi_da), accessoire de bureau du BlueSCSI par joshua stein, licence ISC : composant du kit de Mamba, et l'un des deux accessoires de la [note 23](23-accessoires-de-bureau.md).

## Supports de l'utilisateur

Fichiers tirés des supports personnels de l'utilisateur, jamais publiés : scripts et applications Installer 3.0.1 à 4.0.3 (CD des systèmes 1.0 à 7.6.1 en français, CD International 7.1, Network Software Installer 1.4.5, installeur DaynaPORT 7.5.3), fichiers « System » de 7.1 et 7.5 pour les ressources compressées, images de System 6.0.7, 6.0.8 et 7.0.1 pour le banc, ROM du Plus et du SE/30. Les fichiers d'un volume HFS sont copiés par `hcopy -m`, ceux d'un volume HFS+ par [prototypes/macbinary.py](../prototypes/macbinary.py).

## Révisions

| Date | Révision |
| --- | --- |
| 31 octobre 2026 | Rédaction. |
| 2 novembre 2026 | Wi-Fi DA ajouté (note 23). |
| 4 novembre 2026 | File Type Note du format de Disk Copy 4.2 (note 27). |
