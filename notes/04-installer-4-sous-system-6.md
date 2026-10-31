# 04 · Installer 4 sous System 6

Banc : Snow v1.5.0 par `snow-runner` du dépôt Mamba (révision `6c3ac65`), Macintosh Plus de 4 Mo, ROM `4D1F8172` (Mac Plus v3), System 6.0.8 en anglais (image `system608-mamba.img` du banc, sans Responder). Statut : exécuté en émulation ; aucune installation n'a été lancée ; rien n'a été essayé sur matériel.

## Objet

Savoir si l'Installer 4, dont l'installation personnalisée a des cases à cocher, fonctionne sous System 6, et s'il ouvre des scripts au format 3.4.

## Méthode

Le script `scripts/snow-bench.sh` de Mamba copie une image de base, remplace le Finder par l'application donnée et dépose les fichiers de `MAMBA_EXTENSIONS` dans le System Folder. L'Installer démarre donc à la place du Finder, avec son script à côté de lui. Les clics et les captures sont donnés en millisecondes de temps émulé.

```bash
MAMBA_EXTENSIONS=<script.bin> MAMBA_SECONDS=75 scripts/snow-bench.sh <Installer.bin> \
    --click 406,296,40000 --drag 134,63,134,84,52000 --screenshot-at 70000
```

`--click 406,296` vise le bouton « Continuer » de l'écran d'accueil ; `--drag 134,63,134,84` ouvre le menu « Installation standard » et choisit l'entrée suivante, « Installation personnalisée ». Les applications et scripts viennent du corpus local ([note 01](01-references.md)). Les fichiers d'un volume HFS+ ont été convertis en MacBinary par [prototypes/macbinary.py](../prototypes/macbinary.py) ; un premier essai a échoué parce que les octets de version 122 et 123 de l'en-tête étaient écrits après le calcul du CRC, ce que le prototype corrige.

## Résultats

Code de sortie de `snow-bench.sh` : 2 dans tous les cas (fin par délai, attendue en l'absence de marqueur).

| Installer | Script | Observé |
| --- | --- | --- |
| 3.4.3 (témoin) | NSI 1.4.5 (3.4) | écran d'accueil « Welcome to the Network Software Installer » |
| 4.0 | mise à jour 3.0, 800 Ko (4.0) | écran d'accueil ; fenêtre principale : « Mise à jour système Macintosh 3.0 ne s'applique qu'aux versions 7.1, 7.1.1 et 7.1.2 », disque cible « System 6.0.8 », 180 Ko libres ; installation personnalisée : liste à cases à cocher avec un bouton d'information par paquet |
| 4.0.3 | System 7.5 (4.0.3) | écran d'accueil « Bienvenue sur Système 7.5 » |
| 4.0.3 | NSI 1.4.5 (3.4) | fenêtre principale : « Click Install to place • AppleTalk version 58.1.4 », disque « System 6.0.8 » |

Avec 4.0.3 et le script de NSI, trois autres lancements n'ont pas dépassé l'écran d'accueil : son bouton restait grisé, curseur en montre, à 60, 100 et 105 s. Le temps de chargement de ce script de 2 289 ressources varie d'un lancement à l'autre sous Snow.

Dans la note NT-01 de Mamba, l'Installer 3.4 de DaynaPORT avait déjà installé le driver SCSI/Link et AppleTalk 58 sur ce même Plus en System 6.0.8, depuis un second disque SCSI.

## Enseignements

- **Exécuté en émulation.** L'Installer 4.0 et 4.0.3 démarrent sous System 6.0.8 sur un 68000 et évaluent les règles de leur script (version du System, disque cible).
- **Exécuté en émulation.** L'installation personnalisée de l'Installer 4.0 présente des cases à cocher.
- **Exécuté en émulation.** L'Installer 4.0.3 ouvre un script 3.4 (`bbkr`) et en évalue les règles.
- **Proposé.** Un script au format 3.4, livré avec l'Installer 4.0.3, réunirait un format documenté et l'interface à cases à cocher.

## Limites

- L'installation personnalisée d'un script 3.4 sous l'Installer 4.0.3 n'a pas été capturée.
- Aucune installation n'a été lancée ; le comportement des drapeaux et des règles pendant l'écriture n'est pas observé.
- System 6.0.7, l'SE/30 et le matériel réel n'ont pas été essayés.

## Révisions

| Date | Révision |
| --- | --- |
| 30 octobre 2026 | Rédaction. |
