# 10 · Contrat A0 : même version, fichier sans `vers`, framework global

[English](en/10-protection-rules.md) · [Index des notes](README.md)

Banc : Snow v1.5.0 par `snow-runner` du dépôt Mamba (révision `6c3ac65`), lancé par [snow-install.sh](../prototypes/install-test/snow-install.sh) ; Macintosh Plus de 4 Mo, ROM `4D1F8172`, System 6.0.8 en anglais (volume « System 6.0.8 ») ; Installer 4.0.3 français (System 7.5) du corpus. Statut : exécuté sur l'hôte et en émulation ; rien n'a été essayé sur matériel. Date : 31 octobre 2026. Étape A0 de [ROADMAP.md](../ROADMAP.md).

## Objet

L'utilisateur a tranché le 31 octobre 2026 les deux cas que la [note 09](09-paquets-dialogue-et-invc.md) laissait ouverts :

- en installation personnalisée, un composant de même version est proposé pour réparation ; seul un composant strictement plus récent est masqué ;
- un fichier présent sans ressource `vers` n'est pas touché : paquet non ajouté, message à l'écran.

La note vérifie que ces décisions s'écrivent avec les clauses standard de l'Installer 4.0.3, sans code, et qu'elles donnent le résultat voulu en installation standard et personnalisée.

## Méthode

Cas `policy` de [mkkit-a2.py](../prototypes/install-test/mkkit-a2.py) : deux paquets, « Payload » (version source 2.0, atome `$E093` comparé par `vers` 1) et « Notes » (sans version, toujours proposé). La cible contient, selon le cas, un « Payload » de contenu « OLD… », de date 2000, avec ou sans `vers`.

Le framework global 765, évalué avant les deux autres, rassemble les faits sur la cible, dans l'ordre :

| Règle | Clauses | Assertion |
| --- | --- | --- |
| 1500 | `checkFileContainsRsrcByID` (`'vers'` 1) | 3001, `vers` présente |
| 1501 | `checkFileDataForkExists` | 3002, fichier présent |
| 1502 | `checkFileRsrcForkExists` | 3002 |
| 1503 | `checkFileVersion` `$02008001` (source plus un) | 3003, strictement plus récent |
| 1504 | `checkFileVersion` `$02008000` | 3004, à jour |
| 1505 | `checkAnyAssertion` 3002, `checkAnyNonAssertion` 3001 | 3005, présent sans `vers` |

Installation standard (framework 1, `pickFirst`) : si 3005, message « Payload is present without a version: left as it is. » et Notes seul ; sinon si 3004, message « Payload is up to date. » et Notes seul ; sinon Payload et Notes. Installation personnalisée (framework 766, `pickAll`) : Payload si ni 3003 ni 3005, puis Notes.

Chaque essai capture l'écran de l'installation standard, passe en installation personnalisée, capture la liste, coche la première case, clique sur « Installer », puis sur « Quitter » :

```bash
KIT_WORK=<dossier> MKKIT=mkkit-a2.py READ="Payload Notes" \
CLICKS="--screenshot-at 62000 --drag 134,63,134,84,64000 --screenshot-at 72000 --click 38,98,74000 --screenshot-at 76000 --click 406,290,78000 --screenshot-at 90000 --click 377,252,96000 --screenshot-at 106000" \
bash prototypes/install-test/run-cases.sh "<Installer 4.0.3.bin>" c \
    "a0 policy absent" "a1 policy 02008000" "a2 policy 03008000" "a3 policy novers" "a4 policy 01008000"
```

Code de sortie de `snow-runner` : 0 à chaque fois (fin par délai).

## Résultats

| Cas | Payload sur la cible | Écran de l'installation standard | Liste personnalisée | Après installation personnalisée de la première case |
| --- | --- | --- | --- | --- |
| a0 | absent | « Payload 2.0 and Notes » | Payload, Notes | Payload 2.0 installé |
| a1 | `vers` 2.0, contenu « OLD » | « Payload is up to date. » | Payload, Notes | Payload réinstallé (contenu « NEW »), sans dialogue |
| a2 | `vers` 3.0 | « Payload is up to date. » | Notes | Notes installé, Payload 3.0 intact |
| a3 | sans `vers`, sans fork de ressources | « Payload is present without a version: left as it is. » | Notes | Notes installé, contenu de Payload intact ; **fork de ressources créé**, voir ci-dessous |
| a4 | `vers` 1.0 | « Payload 2.0 and Notes » | Payload, Notes | Payload remplacé par 2.0 |

### Fork de ressources créé par les règles

Dans le cas a3, le contenu de Payload est intact, mais la relecture montre un fork de ressources de 286 octets (une carte vide) et une date de modification à 12:00:48 du temps émulé : avant le premier clic, donc pendant l'évaluation des règles. Pour trouver la clause, le framework global est réduit à une seule règle (`--only`), sur la même cible sans `vers` ni fork de ressources. Installation standard seulement, clic sur « Quitter » de la fenêtre principale à 64 s :

```bash
KIT_WORK=<dossier> MKKIT=mkkit-a2.py SECONDS_RUN=90 CLICKS="--screenshot-at 60000 --click 406,253,64000 --screenshot-at 75000" \
bash prototypes/install-test/run-cases.sh "<Installer 4.0.3.bin>" q \
    "g1500 policy novers --only 1500" "g1501 policy novers --only 1501" ...
```

| Règle seule | Clause | Payload après l'essai |
| --- | --- | --- |
| toutes (a3) | — | fork de ressources de 286 octets créé, date de modification changée |
| 1500 | `checkFileContainsRsrcByID` | **fork créé, date changée** |
| 1501 | `checkFileDataForkExists` | intact |
| 1502 | `checkFileRsrcForkExists` | intact |
| 1503 | `checkFileVersion` | **fork créé, date changée** |
| toutes, cible absente (z0) | — | aucun fichier créé |

Une première série sans « Quitter », arrêtée par le délai, ne montrait aucune modification : l'écriture restait dans le cache du volume et n'atteignait pas l'image. Un essai ne se lit donc qu'après la sortie de l'Installer.

Avec `--guard`, les règles 1500, 1503 et 1504 commencent par `checkFileRsrcForkExists` ; une règle s'arrête à sa première clause fausse :

| Cas | Cible | Observé |
| --- | --- | --- |
| h3 | sans `vers` ni fork de ressources | intact (taille, dates) ; message « present without a version » (capture ci-dessous) |
| h1 | `vers` 2.0 | proposé et réinstallé, comme a1 |
| h2 | `vers` 3.0 | masqué, Notes seul installé, comme a2 |

![Cas h3 : fichier sans `vers` laissé tel quel, message de l'installation standard.](captures/10-sans-vers-intact.png)

*Cas h3 : fichier sans `vers` laissé tel quel, message de l'installation standard.*

## Enseignements

- **Exécuté en émulation.** `checkFileContainsRsrcByID` et `checkFileVersion` créent un fork de ressources vide sur un fichier qui n'en a pas, et changent sa date de modification, dès l'évaluation des règles, sans qu'aucune installation n'ait lieu. Elles ne créent pas un fichier absent. Faire précéder ces clauses de `checkFileRsrcForkExists` évite la modification.
- **Exécuté en émulation.** Les deux décisions s'écrivent avec les clauses standard : aucun code n'est nécessaire pour un fichier dont la version est dans `vers` 1.
- **Exécuté en émulation.** Le framework global 765 est évalué avant les frameworks 1 et 766, et ses assertions leur servent.
- **Exécuté en émulation.** `checkFileVersion` compare les quatre octets de la version : `$02008001` n'est pas atteint par une cible en `$02008000` (cas a1), il l'est par `$03008000` (cas a2). « Strictement plus récent » s'écrit donc avec la version source plus un.
- **Exécuté en émulation.** À version égale, l'installation personnalisée réinstalle sans dialogue ; le dialogue de la note 09 ne concerne que les versions plus récentes.

## Limites

- Un seul fichier, Plus en System 6.0.8 seulement.
- Clauses non essayées sur un fichier sans fork de ressources : `checkFileRsrcForkExists` après une autre clause, `checkFileCountryCode`, `checkFileContainsRsrcByName` ; on les suppose aussi capables de créer le fork, et le profil les garde de la même façon.
- Fichier verrouillé ou volume protégé en écriture non essayés.
- `checkFileDataForkExists` n'a été essayé que sur des fichiers dont le fork de données n'est pas vide.

## Révisions

| Date | Révision |
| --- | --- |
| 31 octobre 2026 | Rédaction. |
