# Feuille de route de MakeInstaller

Les étapes A0 à A6 couvrent le contrat, la génération du script, le disque et l’exemple Retro68. Le [kit de Mamba v0.7.0](https://github.com/jpep-in/mamba/releases/tag/v0.7.0) a été publié. Les essais sur Macintosh réels restent ouverts en A7. La préparation du dépôt public et l’intégration à Retro68 sont suivies en A8.

Le [plan technique](PLAN.md) décrit les décisions, le [contrat de protection](PLAN.md#3-contrat-de-protection) et les risques. Les [notes](notes/README.md) donnent les protocoles et les résultats.

Chaque étape a un critère de sortie. Chaque case cochée renvoie à sa preuve.

## Étude (faite)

- [x] Format 3.x relu à l'octet près sur huit scripts ([note 03](notes/03-format-scripts-3x-codec.md))
- [x] Versions de l'Installer ([note 02](notes/02-historique-versions-installer.md)) ; Installer 4.x ouvert sous System 6.0.8 ([note 02](notes/02-historique-versions-installer.md))
- [x] Recherche des fichiers, dossiers spéciaux, dates ([note 04](notes/04-script-sources-et-versions.md))
- [x] Retro68 ([note 06](notes/06-retro68-outils-et-nommage.md))

## A0 · Contrat

- [x] Contrat de protection de la [section 3](PLAN.md#3-contrat-de-protection), cases « à décider » tranchées par l'utilisateur le 31 octobre 2026 et vérifiées sous Snow ([note 10](notes/10-contrat-a0-meme-version-et-sans-vers.md))
- [x] Registre de provenance : pour chaque fichier du projet, sources consultées, éléments de format repris, licence ([PROVENANCE.md](PROVENANCE.md))
- Sortie : contrat écrit et approuvé. Atteinte le 31 octobre 2026.

## A1 · Preuve avec l'Installer d'Apple

- [x] Script 3.4 neuf (codec et Rez) installé par les Installer 3.4.3 et 4.0.3 sous System 6.0.8 ; installation personnalisée à cases à cocher sous 4.0.3 ([note 07](notes/07-premieres-installations-et-dates.md))
- [x] **A1-4x** : codec étendu au format 4, relu sur les scripts 4.0 et 4.0.3 du corpus ; script 4.x neuf installé par l'Installer 4.0.3 ; décision par la ressource `vers` ; framework 766 qui masque un paquet à jour ([note 08](notes/08-format-4-et-comparaison-par-version.md))
- [x] Scripts du format 4 sans `invs`, sous l'Installer 4.0 et la 4.0.3 : mêmes résultats, sauf les dates des fichiers installés ([note 22](notes/22-installer-4-0-memoire-et-disque-sans-system.md)) ; la 3.4 et la 3.4.3 ne sont pas essayées, le Finder ne leur ouvrant pas nos scripts (creator `kajr`, le leur est `bbkr`).
- Sortie : installation réelle d'un script 4.x neuf, cible relue.

## A2 · Sémantique

- [x] Matrice : version cible absente, plus ancienne, égale, plus récente, sans `vers`, illisible ; Easy et Custom ; `useVersProcToCompare` ; framework 766 qui masque un paquet ([note 08](notes/08-format-4-et-comparaison-par-version.md), [note 09](notes/09-paquets-dialogue-et-invc.md))
- Piste écartée en A0. Un fichier existant sans `vers` reste intact. Le repli sur la date (`useSrcCrDateToCompare`) n’a donc pas été testé au format 4 ([note 10](notes/10-contrat-a0-meme-version-et-sans-vers.md)).
- [x] Paquet parent contenant un composant ancien et un composant récent ; atome partagé par deux paquets ; suppressions associées ; dialogue « Newer, Older or Cancel » déclenché et ses trois réponses ([note 09](notes/09-paquets-dialogue-et-invc.md))
- [x] `invc` qui échoue : version maximale renvoyée, cible conservée, paquet retiré par la règle ; `invc` et fonction de règle liés par Retro68 ([note 09](notes/09-paquets-dialogue-et-invc.md))
- [x] Réinstallation, cible sans System, `infs` en cible, System 6.0.7 et 6.0.8 sur Plus, 6.0.8 et 7.0.1 sur SE/30 ([note 09](notes/09-paquets-dialogue-et-invc.md))
- [x] System 7.0.1 complet, 7.5.3 et Mac OS 8.1 sur un banc allégé, dossiers spéciaux, redémarrage après une installation dans le System actif ([note 16](notes/16-ressources-du-system.md), [note 17](notes/17-dossiers-speciaux-et-system-7.md)) ; System 7.1 écarté par l'utilisateur.
- [x] Reste d'« Installer Temp » sous 6.0.7 vérifié depuis le vrai Finder : aucun ([note 22](notes/22-installer-4-0-memoire-et-disque-sans-system.md)).
- Sortie : résultats conformes au contrat A0, ou contrat révisé. Contrat révisé le 31 octobre 2026 ([§ 3](PLAN.md#3-contrat-de-protection)).

## A3 · Couche fichier

- [x] Lecteur MacBinary II validé, copie des forks bruts et métadonnées par libhfs, dates brutes, noms MacRoman et collation HFS ([note 11](notes/11-couche-fichier-macbinary-hfs.md))
- Sortie : aucune perte sur les fichiers copiés, vérifiée par relecture octet par octet et par hfsutils. Atteinte le 31 octobre 2026 ; dossiers et image partitionnée reportés en A5.

## A4 · InstallerScript

- [x] Kit en YAML : lecture par yaml-cpp, validation contre le schéma, erreurs avec ligne et colonne ([note 12](notes/12-kit-yaml-et-schema.md))
- [x] Traduction en `.r` : IDs, règles du contrat (frameworks 765, standard et 766, garde `checkFileRsrcForkExists`), constantes des sources ; `InstallerScriptTypes.r` pour P1, comme moteur interne ; types identiques aux octets de 5 355 ressources d'Apple, cas du contrat A0 rejoués sous Snow depuis un kit en YAML ([note 13](notes/13-generation-du-script.md))
- [x] Contrôles du script compilé : ressources gardées par Rez, références, règles du profil lisibles dans les octets ; option `--check` ([note 13](notes/13-generation-du-script.md))
- [x] Écran d'accueil facultatif, noir et blanc et couleur, essayé de System 6.0.8 à Mac OS 8.1 ([note 19](notes/19-ecran-d-accueil.md))
- [x] Fiche d'un paquet en installation personnalisée, `inpc`, essayée sur Plus en 6.0.8 et SE/30 en 7.0.1 ([note 20](notes/20-fiche-d-un-paquet.md))
- [x] `min-system` vérifié sur le System de la cible ; `insz` étudié, non écrit faute de formule ([note 21](notes/21-version-minimale-du-system.md))
- [x] Ensembles de paquets nommés en tête de l'installation personnalisée, ensemble de l'installation standard ; règle 2 révisée ; essayés sur Plus en 6.0.8 et SE/30 en 7.0.1 ([note 24](notes/24-ensembles-de-paquets.md))
- [x] Fichier exigé avant toute installation, paquet écarté par la présence d'un fichier ; règle 4 assouplie ([note 25](notes/25-conditions-sur-la-cible.md))
- [x] Messages d'exclusion groupés après les lignes de l'installation standard, étiquette d'un fichier, description vide, version de la fiche reprise du composant ([note 26](notes/26-disque-range-et-messages.md))
- Sortie : gabarits identiques aux octets d'Apple ; le kit de A1-4x, décrit en YAML, produit un script qui s'installe sous Snow avec le même résultat. Atteinte le 31 octobre 2026, avec les cas du contrat A0 à la place de ceux de A1-4x, qu'ils remplacent (note 13).

## A5 · MakeInstaller

- [x] Volume et image partitionnée ; tailles fixes et automatiques ; relecture et publication atomique ; concordance du script et des sources ([note 14](notes/14-disque-de-distribution.md))
- [x] Disque rangé : dossier des sources, documents, dossiers vides, rangées d'icônes, fenêtres ouvertes par icône, `hasBundle` des fichiers placés ([note 26](notes/26-disque-range-et-messages.md))
- [x] Dossier rempli depuis une image disque (brute, Disk Copy 4.2, partitionnée ou en MacBinary), renommage, disposition du premier niveau, fichier de dépendances ([note 27](notes/27-dossier-rempli-depuis-une-image.md))
- Sortie : le volume de A1-4x reproduit par l'outil et installé sous Snow. Atteinte le 31 octobre 2026 avec les cas du contrat A0 : disque écrit par MakeInstaller, Installer lancé depuis le vrai Finder (note 14).

## A6 · CMake et exemple

- [x] `add_installer()`, mode strict, exemple avec une application propre ([note 15](notes/15-add-installer-et-exemple.md))
- [x] Outils facultatifs, choix des disques (`DISKS`), module copié à côté des outils, disques réécrits d'après leur fichier de dépendances ; installeur de Mamba construit par CMake ([note 27](notes/27-dossier-rempli-depuis-une-image.md))
- Sortie : construction propre puis incrémentale correcte, sans corpus d'Apple. Atteinte le 1er novembre 2026 : script construit et reconstruit sans fichier d'Apple, disques avec un faux Installer, sous Make et Ninja ; avec l'Installer du corpus, l'exemple s'installe et se lance sous Snow (note 15).

## A7 · Ressources du System et kit Mamba

- [x] P2 : `inra` format 1, `invc` 68000, suppression par nom, `forceRestart`, ressources possédées ; matrice cible inactive puis disque de démarrage, System absent, disque plein ([note 16](notes/16-ressources-du-system.md))
- [x] P3, kit de Mamba : driver DaynaPORT (`DRVR` 62, suppression de `.ENET0` par nom puis copie par ID, procédure reprise de Dayna), shell Ethernet, EtherTalk Phase 2, MacTCP, Wi-Fi DA 1.4 et Mamba ; Wi-Fi DA dans le System sous System 6 et dans le menu Pomme sous System 7 ([note 23](notes/23-accessoires-de-bureau.md)). Décidé le 2 novembre 2026 : AppleTalk et Network restent aux Network Software Installer d'Apple (1.4.5 pour System 6, 1.5.1 pour System 7), livrés tels quels, car leur mise à jour retouche les `ROv#` par du code d'Apple ; le kit de Mamba les exige sous System 6 et s'écarte d'Open Transport ([note 25](notes/25-conditions-sur-la-cible.md), [note 26](notes/26-disque-range-et-messages.md)).
- [x] Installeur complet publié le 14 décembre 2026 avec [Mamba v0.7.0](https://github.com/jpep-in/mamba/releases/tag/v0.7.0). CMake construit `MambaInstaller.hda` à partir du [kit de Mamba](https://github.com/jpep-in/mamba/blob/v0.7.0/installer/kit.yaml). Le 16 décembre, la lecture de [l’archive publiée](https://github.com/jpep-in/mamba/releases/download/v0.7.0/mamba-0.7.0-installer-and-binaries.zip) a confirmé la présence de cette image (4 243 456 octets), de `Mamba.bin`, de `LICENSE.txt` et de `README.txt`. Les CRC des quatre fichiers sont valides.
- [ ] P3, reste : manifeste des composants (empreinte, type, creator, emplacement de la version, Systems admis, dépendances, redémarrage) ; noms localisés (le tableau de bord Network porte 22 noms dans NSI).
- [x] Banc réseau de Mamba après installation, sous émulation, sur Plus en 6.0.8 et SE/30 en 7.0.1 ([note 25](notes/25-conditions-sur-la-cible.md)).
- [ ] Installation sur un Plus et un SE/30 réels, avec BlueSCSI.
- Sortie : réseau fonctionnel après installation, aucun composant plus récent remplacé.

## A8 · Publication

- [x] Licence du projet indiquée dans les [README anglais](README.md#license) et [français](README.fr.md#licence), avec le [registre de provenance](PROVENANCE.md).
- [x] Conserver les [captures des essais](PROVENANCE.md#captures-décran) dans les notes et les README.
- [ ] Vérifier les notices et contrôler le contenu des archives avant publication.
- [ ] Installation des outils et de `add_installer.cmake` dans la toolchain Retro68, pour qu'un projet n'ait plus à donner `CMAKE_MODULE_PATH` ni `MAKEINSTALLER_TOOLS`.
- [x] Schéma des kits versionné : `schema/v1/`, version dans son `$id` et son `$comment`, affichée par InstallerScript ; version mineure pour une clé facultative ajoutée, majeure pour un motif resserré, une clé retirée, renommée ou rendue obligatoire ; pas de clé de version dans le kit tant qu'InstallerScript ne lit qu'un format ([note 27](notes/27-dossier-rempli-depuis-une-image.md)).
- [ ] Schéma installé avec les outils, pour que l'éditeur et InstallerScript valident pareil hors connexion : avec l'installation des outils dans la toolchain.
- [ ] Contributions C1 et C2 à Retro68 ; discussion avec le mainteneur sur une intégration.
- Sortie : dépôt public avec exemple propre, preuves reproductibles, limites affichées.
