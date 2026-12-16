# 08 · Format 4 : codec, installation et comparaison par version

[English](en/08-format-4.md) · [Index des notes](README.md)

Banc : Snow v1.5.0 par `snow-runner` du dépôt Mamba (révision `6c3ac65`), Macintosh Plus de 4 Mo, ROM `4D1F8172`, System 6.0.8 en anglais (volume « System 6.0.8 »), Installer 4.0.3 français (System 7.5) du corpus. Statut : exécuté sur l'hôte et en émulation ; rien n'a été essayé sur matériel. Date : 31 octobre 2026. Étape A1-4x de [ROADMAP.md](../ROADMAP.md).

## Objet

Étendre le codec aux ressources du format 4 (`kajr`), puis vérifier qu'un script 4.x neuf s'installe et que la protection repose sur la ressource `vers` 1, et non sur les dates ; vérifier le framework Custom 766.

## Codec

[prototypes/installer-script.py](../prototypes/installer-script.py) décode maintenant, d'après `InstallerTypes.r` 4.0.3 et le Technical Guide 4.0.3 : `infa` formats 0 et 1, `inra` 0 et 1, `inaa` 0 à 2, `inff` 0 à 2, `indo` 0 et 1, `intf` 0 et 1, `inpc`, `inr#`, `inrm`, `infm`, `inex`, `inpr`, `insp`, `inah`, `invc`, `inrf`, `insz`, et les clauses de règle 22 à 27 (`addCustomItems`, `checkAllNonAssertions`, `checkAnyNonAssertion`, `clearAssertions`, `checkRuleFunction`, `checkGestaltAttributes`). Une ressource compressée par le Resource Manager est signalée comme telle.

```bash
python3 -I prototypes/installer-script.py roundtrip <scripts>/*.bin
```

| Script | Ressources identiques après réencodage | Non décodées |
| --- | --- | --- |
| System 7.5 FR (4.0.3) | 1 523, dont `infa` 325, `intf` 332, `inra` 21, `inrl` 449, `infr` 2, `inff` 12, `inr#`, `inex`, `inpr`, `insz` | 0 |
| Mise à jour 3.0 FR, 800 Ko (4.0) | 131 | 0 |
| Six scripts 3.x | inchangé ([note 03](03-format-scripts-3x-codec.md)) | 0, hors 86 `inpk` compressés de 7.0.1 et 7.1 |

Emploi par Apple (décodage du corpus) : dans le script de 7.5, 192 `infa` format 1 portent `copy useVersProcToCompare leaveAloneIfNewer`, tous avec un `invc` à 0 ; 206 donnent une version source ; les 325 cibles sont des `intf` ; frameworks 1 (installation standard) et 766 (personnalisée), avec `addCustomItems`. Le script 4.0 de la mise à jour 3.0 emploie les mêmes drapeaux, mais des `infs` comme cibles.

## Installation

[prototypes/install-test/mkkit4.py](../prototypes/install-test/mkkit4.py) construit un script `kajr` de six ressources : `infs` source avec la date réelle du fichier, `intf` cible `:Payload`, `infa` format 1 `copy useVersProcToCompare leaveAloneIfNewer rsrcFork dataFork` (`$2093`, version source `02008000`, `invc` 0), `inpk`, règle et framework 1. Le fichier `Payload` (deux forks, ressource `vers` 1 en 2.0, créé le 1er janvier 1995) est produit par Rez. Avec `--custom`, le script ajoute un framework 766 : la règle 1100 pose l'assertion 2000 si `checkFileVersion` trouve la cible en 2.0 ou plus ; la règle 1101 appelle `addCustomItems` seulement si l'assertion 2000 est absente (`checkAnyNonAssertion`).

```bash
KIT_WORK=<dossier> MKKIT=mkkit4.py bash prototypes/install-test/run-cases.sh \
    "<Installer 4.0.3.bin>" 403 \
    "v2 vers 03008000 1990-01-01"
```

Code de sortie de `snow-bench.sh` : 2 à chaque fois (fin par délai, attendue). Installation standard, clic sur « Installer » puis « Quitter ».

| Cas | Fichier existant sur la cible | Attendu si la version décide | Attendu si la date décide | Observé |
| --- | --- | --- | --- | --- |
| v1 | aucun | installé | installé | installé, `vers` 2.0 |
| v2 | `vers` 3.0, créé en 1990 | conservé | remplacé | **conservé** |
| v3 | `vers` 1.0, créé en 2000 | remplacé | conservé | **remplacé** |
| v4 | `vers` 2.0, créé en 1990 | — | — | remplacé (réinstallation) |
| v5 | sans `vers`, créé en 2000 | remplacé (version 0) | conservé | remplacé |

Installation personnalisée avec le framework 766 :

| Cas | Fichier existant | Liste de l'installation personnalisée |
| --- | --- | --- |
| c2 | `vers` 3.0 | vide (capture ci-dessous) |
| c3 | `vers` 1.0 | « Payload », case à cocher (capture ci-dessous) |

![Cas c2 : cible en 3.0, liste de l'installation personnalisée vide.](captures/08-custom-cible-plus-recente.png)

*Cas c2 : cible en 3.0, liste de l'installation personnalisée vide.*

![Cas c3 : cible en 1.0, « Payload » proposé avec sa case à cocher.](captures/08-custom-cible-plus-ancienne.png)

*Cas c3 : cible en 1.0, « Payload » proposé avec sa case à cocher.*

## Enseignements

- **Exécuté en émulation.** Sous System 6.0.8, l'Installer 4.0.3 installe un script 4.x neuf produit par notre chaîne.
- **Exécuté en émulation.** Avec `useVersProcToCompare` et un `invc` à 0, la décision suit la ressource `vers` 1 de la cible, contre la date (cas v2 et v3).
- **Exécuté en émulation.** À version égale, le fichier est remplacé ; sans ressource `vers`, la cible compte comme version 0 et est remplacée, comme le dit le guide.
- **Exécuté en émulation.** Un framework 766 peut retirer de l'installation personnalisée un paquet dont la cible est déjà à jour ; `checkFileVersion` accepte une spécification cible `intf`.
- **Constaté dans les sources.** Un `invc` doit renvoyer 0 en cas d'erreur (Technical Guide, ligne 1604) : une version illisible serait jugée ancienne. Des sous-paquets `showsOnCustom` sont ajoutés automatiquement sous leur parent dans la liste personnalisée (ligne 1671). Ces deux points sont traités dans la révision du plan.

## Limites

- Un seul fichier, un seul paquet ; aucun paquet parent, aucun atome partagé, aucune ressource du System.
- Le dialogue « Newer, Older or Cancel » de l'installation personnalisée n'a pas été déclenché (le paquet était masqué).
- `invs` absent ; `infs` employé comme cible avec l'Installer 4.0.3 non essayé ; System 6.0.7, SE/30 et System 7 non essayés.
- Après remplacement, l'Installer 4.0.3 garde la date de création de l'ancien fichier (comme dans la [note 07](07-premieres-installations-et-dates.md)).

## Révisions

| Date | Révision |
| --- | --- |
| 31 octobre 2026 | Rédaction. |
| 31 octobre 2026 | Les limites sur le paquet parent, l'atome partagé, le dialogue, l'`infs` en cible, System 6.0.7, le SE/30 et System 7.0.1 sont levées par la [note 09](09-paquets-dialogue-et-invc.md), qui vérifie aussi un `invc` réel. `run-cases.sh` passe désormais par `snow-install.sh` ; les essais de cette note ont été faits avec `scripts/snow-bench.sh` de Mamba. |
