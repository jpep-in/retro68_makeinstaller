# 08 · Cas d'usage : kit réseau de Mamba

Statut : synthèse des notes NT-01, NT-04 et NT-05 du dépôt Mamba (exécuté en émulation et constaté dans les fichiers).

## Besoin

Un kit pour le BlueSCSI en carte DaynaPORT Wi-Fi qui installe, sur un Macintosh Plus ou SE/30, de quoi utiliser Mamba : driver DaynaPORT, AppleTalk, EtherTalk Phase 2, le tableau de bord Network, MacTCP et l'extension Mamba. Le kit ne remplace jamais un composant plus récent, ne pose que ce qui manque et vérifie la version du System.

## Ce qu'exige MacTCP sous System 6 (NT-04)

Exécuté en émulation (Snow, Plus 4 Mo, System 6.0.8, MacTCP 2.0.6) :

- avec le seul `DRVR` 62 `.ENET0` de DaynaPORT, MacTCP ne propose que LocalTalk ;
- il faut AppleTalk 58 **et** EtherTalk Phase 2 : le LAP Manager d'AppleTalk (`INIT` 18) charge l'`adev` d'EtherTalk, par lequel MacTCP trouve l'Ethernet ;
- le tableau de bord Network n'est pas nécessaire au banc : le choix d'EtherTalk est dans la PRAM ; sur un vrai Macintosh, il reste le moyen ordinaire de le faire ;
- MacTCP fonctionne sur EtherTalk avec AppleTalk inactif dans le Chooser.

Sous System 7.5.3 avec Open Transport, le `DRVR` 62 suffit (NT-03).

## Composants et versions (NT-05)

| Source | AppleTalk | EtherTalk Phase 2 | Network |
| --- | --- | --- | --- |
| Network Software Installer 1.4.5 | 58.1.4 | 2.5.6 | 3.0.2 |
| DaynaPORT Installer 7.5.3 (NSI 1.3) | 58.0.0 | 2.5 | 3.0 |
| System 7.0 et 7.0.1 | 56.0.0 | 2.2.1 | 2.3.0 et 2.3.1 |
| System 7.1 | 57.0.4 | 2.3.1 | 2.3.3 |
| System 7.1.1 Pro | 58.1.0 | 2.5.2 | 3.0.1 |
| System 7.1.2 (LC 630) | 58.1.3 | absent | absent |
| System 7.5 | 58.1.3 | non lu (tome) | non lu (tome) |
| System 7.5.3 | 58.1.5 | 2.5.7 | AppleTalk 1.1 d'Open Transport |
| System 7.5.5 | 58.1.6 | non lu | non lu |
| Mac OS 7.6 et 7.6.1 | 58.1.7 | absent | AppleTalk 1.1 d'Open Transport |

Le paquet « AppleTalk v58.1.4 for System 6 » de NSI pose le fichier « AppleTalk » (drivers `.MPP`, `.ATP`, `.XPP`, `.DSP`, LAP Manager), supprime l'ancien « ADSP », ajoute au System `INIT` 18, `atlk` 1 et 3, `ltlk` 0 à 5, `iopc` 127 et 128, et pose Network et Responder. Les paquets EtherTalk de NSI visent des cartes Apple ; un kit pour DaynaPORT compose lui-même AppleTalk pour System 6, le seul fichier EtherTalk Phase 2 et le `DRVR` 62.

## Règles nécessaires

- Installer AppleTalk 58.1.4 si le fichier « AppleTalk » ou le `.MPP` est plus ancien ; jamais à partir de 7.5.3.
- Installer EtherTalk Phase 2 2.5.6 s'il est absent ou plus ancien.
- Installer Network 3.0.2 s'il est absent ou plus ancien, et pas quand Open Transport est installé.
- Ajouter `DRVR` 62 au System en retirant tout autre `.ENET0`.
- Installer MacTCP 2.0.6 s'il est absent (2.1 en option) et l'extension Mamba.
- Comparer les ressources `vers` des fichiers installés plutôt que la version du System : les mises à jour changent les versions.

## Révisions

| Date | Révision |
| --- | --- |
| 30 octobre 2026 | Rédaction. |
