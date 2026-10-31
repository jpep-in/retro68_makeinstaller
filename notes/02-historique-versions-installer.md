# 02 · Historique des versions de l'Installer

Statut : constaté dans les fichiers (ressources `vers` des CD et disquettes français) et dans la documentation d'Apple.

## Objet

Situer chaque version de l'Installer d'Apple, le type de ses scripts, le System qui l'emploie et l'évolution du format, pour choisir la cible de MakeInstaller.

## Méthode

Parcours des installeurs du CD français « Systèmes 1.0->7.6.1 » (fichiers `APPL` de creator `bbkr`, `bjbc`, `cfbj`, `kajr`, et documents de ces types), de NSI 1.4.5, de DaynaPORT 7.5.3, des disquettes de System 7.1.1 Pro et de la mise à jour 3.0 ; lecture de la ressource `vers` 1.

## Versions relevées

| Installer | Type et creator des scripts | Livré avec | Format du script |
| --- | --- | --- | --- |
| 3.0.1 | `cfbj` | System 6.0.7 | Easy Install par default maps (`indm`), sans règles |
| 3.1 | `cfbj` | non trouvé | `infr` et `inrl` remplacent `indm` |
| 3.2 | `bjbc` | System 7.0 et 7.0.1 | règles ; `invs`, `indo` |
| 3.3 | `bbkr` | non trouvé | ajoute `inff` et `inaa` format 1 |
| 3.4 | `bbkr` | System 7.1, DaynaPORT 7.5.3 | même format que 3.3 ; reconnaît le dossier Fonts de 7.1 |
| 3.4.3 | `bbkr` | Network Software Installer 1.4.5 | même format |
| 3.4.4 | `bbkr` | 7.5.3, « Compatibilité DOS » | même format |
| 4.0 | `kajr` | mise à jour 3.0 de System 7.1 | nouveau format ; archives en tomes |
| 4.0.3 | `kajr` | System 7.5, 7.5.1, 7.5.3, compléments 7.6.1 | idem |
| 4.0.5 | `kajr` | mise à jour 7.5.5 | idem |
| 4.0.6 | `kajr` | Mac OS 7.6 et 7.6.1 | idem |

## Compatibilité documentée

- **Technical Note PT11** (Installer 3.2) : la 3.2 fonctionne à partir de System 4.2 ; la 3.0.1 et la 3.1 utilisaient le creator `cfbj`, ce qui faisait parfois lancer la mauvaise version ; la 3.2 est recommandée pour les scripts valables sous System 6.0.x et 7.0 ; la redistribution exigeait une licence d'Apple Software Licensing.
- **Notes de version de la 3.4** : compatible avec les scripts 3.3 ; corrige notamment le remplacement d'une ressource compressée par une ressource non compressée (défaut de la 3.3), l'installation de 7.1 depuis un système antérieur à 7.0, la gestion mémoire ; ScriptCheck 3.4b2 doit être utilisé.
- **Read Me de NSI 1.4.5** : l'installeur fonctionne sous System 6.0.5 ou plus récent et sous System 7, avec l'Installer 3.4.3 qu'il fournit.
- **Notes de version de la 4.0.3** : la 4.0.3 propose d'ouvrir malgré tout un script dont la ressource `invs` réclame une version antérieure de l'Installer ; l'installation personnalisée a des cases à cocher parent et enfant. Aucune configuration minimale n'y est donnée.

## Enseignements

- L'Installer 3.0.1 de System 6.0.7 ne lit pas les scripts `bjbc` ni `bbkr` et n'a pas de règles : il ne convient pas.
- Le format `bbkr` (3.3 et 3.4.x) est le plus récent qui soit documenté par le SDK 3.4 et couvert par le codec ([note 03](03-format-scripts-3x-codec.md)).
- L'Installer 4.0.x tourne sous System 6.0.8 et ouvre les scripts 3.4 ([note 04](04-installer-4-sous-system-6.md)).

## Limites

- Les versions 3.1 et 3.3 n'ont pas été trouvées sur les supports disponibles.
- Les éditions lues sont françaises, plus l'international 7.1.

## Révisions

| Date | Révision |
| --- | --- |
| 30 octobre 2026 | Rédaction. |
