# 07 · Premières installations réelles et comparaison par dates

[English](en/07-first-installations.md) · [Index des notes](README.md)

Banc : Snow v1.5.0 par `snow-runner` du dépôt Mamba (révision `6c3ac65`), Macintosh Plus de 4 Mo, ROM `4D1F8172`, System 6.0.8 en anglais (image `system608-mamba.img`, volume « System 6.0.8 »), Installer 4.0.3 français (System 7.5) et Installer 3.4.3 (NSI 1.4.5) du corpus. Statut : exécuté en émulation ; rien n'a été essayé sur matériel. Date : 31 octobre 2026.

## Objet

Vérifier deux points : un script neuf produit par notre chaîne s'installe-t-il réellement, et comment l'Installer décide-t-il qu'un fichier existant est « plus récent » ?

## Méthode

[prototypes/install-test](../prototypes/install-test/) :

- `mkkit.py` construit un cas : un fichier `Payload` (`TEXT`/`ttxt`, fork de données seul, date de création du 1er janvier 1995), un script 3.4 de six ressources encodées par le codec puis compilées par le Rez de Retro68 (`-t bbkr -c bbkr`), et un disque cible « Cible » de 800 Ko, vide ou contenant déjà un `Payload` (« OLD… ») d'une date choisie, enveloppé dans une carte de partitions par `scripts/partition-image.py` de Mamba.
- Le script : `infs` source `System 6.0.8:Payload` (date variable, `typeCrNeedNotMatch`), `infs` cible `:Payload`, `infa` `copy leaveAloneIfNewer rsrcFork dataFork` (`$2013`), `inpk` `showsOnCustom dontForceRestart`, une règle `addUserDescription` et `addPackages`, un `infr` `pickFirst`.
- `run-cases.sh` lance `scripts/snow-bench.sh` de Mamba : l'Installer remplace le Finder, le script est dans le System Folder, `Payload` à la racine du disque de démarrage (SCSI 0), la cible en SCSI 1 ; clic sur « Installer » puis sur « Quitter » ; `readtarget.py` relit la cible après l'essai.

```bash
KIT_WORK=<dossier de travail> bash prototypes/install-test/run-cases.sh \
    "<Installer 4.0.3.bin>" 403 \
    "caseB 1995-01-01 existing 2000-01-01"
```

## Résultats

Code de sortie de `snow-bench.sh` : 2 à chaque fois (fin par délai, attendue). Easy Install, drapeau `leaveAloneIfNewer`.

| Cas | Date de la source (`infs`) | Fichier existant sur la cible | Installer 4.0.3 | Installer 3.4.3 |
| --- | --- | --- | --- | --- |
| A | 1995-01-01 | aucun | installé, date 1995 | installé, date 1995 |
| B | 1995-01-01 | créé le 2000-01-01 | conservé | conservé, « No installation was necessary on "Cible" » |
| C | 1995-01-01 | créé le 1990-01-01 | remplacé, **la date reste 1990** | remplacé, date 1995 |
| D | 0 | créé le 1990-01-01 | remplacé, date 1990 | remplacé, date 1995 |
| E | 0 | créé le 2000-01-01 | **remplacé**, date 2000 | **remplacé**, date 1995 |

Autres observations :

- Avec un chemin source `Kit:Payload`, alors que le volume de l'Installer s'appelle « System 6.0.8 », l'Installer 4.0.3 a demandé « Insérez le disque : Kit » ; le fichier, présent à la racine de son propre volume, n'a pas été trouvé. Avec `System 6.0.8:Payload`, il l'est.
- L'Installer choisit seul le disque « Cible » : il n'installe pas sur son propre volume.
- Interrompu avant « Quitter », l'Installer 4.0.3 laisse sur la cible un « Dossier Système » contenant « Installer Temp » ; après « Quitter », rien ne reste.
- Installation personnalisée d'un script 3.4 sous l'Installer 4.0.3 : liste à **cases à cocher** (« Payload »), espace disponible et requis affichés.

## Enseignements

- **Exécuté en émulation.** Un script 3.4 produit par le codec et le Rez de Retro68 est accepté et exécuté par les Installer 3.4.3 et 4.0.3 sous System 6.0.8 : copie réelle du fichier, dans les deux moteurs.
- **Exécuté en émulation.** Avec les scripts 3.x, « plus récent » se juge sur la date de création du fichier cible comparée à la date inscrite dans l'`infs` source, comme le décrit le Technical Guide 4.0.3 (`useSrcCrDateToCompare`).
- **Exécuté en émulation.** Une date 0 dans l'`infs` source supprime la protection : un fichier plus récent est remplacé (cas E). La [note 04](04-script-sources-et-versions.md), qui proposait 0, est corrigée.
- **Exécuté en émulation.** Après un remplacement, l'Installer 4.0.3 garde la date de création de l'ancien fichier, l'Installer 3.4.3 prend celle de la source : les deux moteurs ne laissent pas la cible dans le même état, et sous 4.0.3 un fichier mis à jour paraît toujours ancien à une installation suivante.
- **Exécuté en émulation.** Le nom de disque d'un chemin source doit être celui du volume de l'Installer, ou celui d'un dossier voisin : l'Installer ne « retire » pas un nom de disque différent pour son propre volume.
- **Proposé.** La garantie « ne jamais remplacer une version plus récente » ne peut pas reposer sur `leaveAloneIfNewer` en format 3.x ; elle demande des règles `checkFileVersion` explicites, ou le format 4 (`useVersProcToCompare`, framework Custom 766).

## Limites

- Fichier sans ressource `vers` ni fork de ressources ; aucune ressource installée dans un System.
- Installation personnalisée observée, pas exécutée ; dialogue « Newer, Older or Cancel » non observé.
- `invs` absent du script ; System 6.0.7, SE/30 et System 7 non essayés.
- Clics à instants fixes : les écrans atteints ont été vérifiés par capture pour les cas A et B.

## Révisions

| Date | Révision |
| --- | --- |
| 31 octobre 2026 | Rédaction. |
| 31 octobre 2026 | `run-cases.sh` passe désormais par `snow-install.sh`, propre au projet, et non plus par `scripts/snow-bench.sh` de Mamba ; les essais de cette note ont été faits avec l'ancien lanceur ([note 09](09-paquets-dialogue-et-invc.md), « Méthode »). |
