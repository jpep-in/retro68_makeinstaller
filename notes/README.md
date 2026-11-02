# Notes

Chaque note consigne une étude ou un essai mené avant le début du projet, avec ce qu'il faut pour le refaire. Le degré de certitude de chaque résultat est indiqué : constaté dans les sources, exécuté sur l'hôte, exécuté en émulation, validé sur matériel. Ce qui n'a pas été exécuté est dit.

Les essais du 30 octobre 2026 ont été menés depuis le dépôt Mamba (révision `6c3ac65`), avec son banc Snow et la toolchain Retro68 locale. Depuis la note 11, le banc d'installation a son propre lanceur ([snow-install.sh](../prototypes/install-test/snow-install.sh)) et n'emploie plus de Mamba que le binaire `snow-runner`, la ROM vidéo du SE/30 et les images de System 6.0.7 et 7.0.1 préparées pour sa matrice.

| Note | Objet |
| --- | --- |
| [01 · Références](01-references.md) | Sources consultées et liens : kits de l'Installer d'Apple, documentation, outils, supports de l'utilisateur |
| [02 · Historique des versions de l'Installer](02-historique-versions-installer.md) | Versions 3.0.1 à 4.0.6, types de fichiers, évolutions du format, compatibilité |
| [03 · Format des scripts 3.x et codec](03-format-scripts-3x-codec.md) | Disposition des ressources de script, aller-retour à l'octet près sur huit scripts réels |
| [04 · Installer 4 sous System 6](04-installer-4-sous-system-6.md) | Essais sous Snow : 3.4.3, 4.0 et 4.0.3 sur un Plus en System 6.0.8, cases à cocher, scripts 3.4 |
| [05 · Script, fichiers sources et versions](05-script-sources-et-versions.md) | Comment l'Installer trouve son script et ses fichiers, dossiers spéciaux, comparaison de versions |
| [06 · Ressources compressées et tomes](06-ressources-compressees-et-tomes.md) | `dcmp` 0, 2 et 3, décompression sous QEMU, structure partielle des tomes de l'Installer 4 |
| [07 · Retro68 : outils, image disque et nommage](07-retro68-outils-et-nommage.md) | Outils de l'hôte, écriture des `.dsk` par Rez, langages, conventions de nommage |
| [08 · Cas d'usage : kit réseau de Mamba](08-cas-usage-kit-reseau-mamba.md) | Composants à installer sous System 6 et 7, versions livrées par chaque System, règles nécessaires |
| [09 · Premières installations et dates](09-premieres-installations-et-dates.md) | Script neuf installé par les Installer 3.4.3 et 4.0.3 sous System 6.0.8 ; comparaison par dates de création ; cases à cocher d'un script 3.4 |
| [10 · Format 4 et comparaison par version](10-format-4-et-comparaison-par-version.md) | Codec étendu au format 4 ; script 4.x installé par l'Installer 4.0.3 ; décision par la ressource `vers` ; framework Custom 766 |
| [11 · Paquets, dialogue de version et `invc`](11-paquets-dialogue-et-invc.md) | Paquet parent, atome partagé, suppressions, dialogue « Plus récent, Plus ancien, Annuler » ; `invc` et fonction de règle liés par Retro68 ; `infs` en cible ; System 6.0.7, SE/30, System 7.0.1 ; dossier « Installer Temp » |
| [12 · Contrat A0 : même version, fichier sans `vers`](12-contrat-a0-meme-version-et-sans-vers.md) | Décisions A0 écrites avec les clauses standard et le framework global 765 ; fork de ressources créé par `checkFileVersion` et `checkFileContainsRsrcByID`, et parade |
| [13 · Couche fichier : MacBinary II et volumes HFS](13-couche-fichier-macbinary-hfs.md) | Lecture MacBinary II validée, copie sans perte sur un volume HFS par libhfs, dates brutes, contre-épreuve hfsutils |
| [14 · Kits en YAML validés par un JSON Schema](14-kit-yaml-et-schema.md) | Choix du format, complétion dans CLion, schéma du kit, lecture par yaml-cpp et validation par valijson avec ligne et colonne |
| [15 · Génération du script](15-generation-du-script.md) | Types Rez vérifiés sur les octets des scripts d'Apple ; script écrit par InstallerScript avec les règles du contrat ; cas du contrat A0 rejoués sous Snow |
| [16 · Disque de distribution](16-disque-de-distribution.md) | MakeInstaller : volume relu et publié, concordance du script, image partitionnée ; installation depuis le vrai Finder sous Snow |
| [17 · Fonction CMake `add_installer()` et exemple](17-add-installer-et-exemple.md) | Script et disques dans la construction d'un projet Retro68, recherche des sources, fichier de dépendances ; constructions incrémentales sous Make et Ninja ; application d'exemple installée et lancée sous Snow |
| [18 · Ressources du System (profil P2)](18-ressources-du-system.md) | Places de version des ressources du kit réseau ; contrat des ressources ; `inra`, fonctions de version et de règle en 68000 compilées par Retro68 ; matrice sous Snow, cible inactive et disque de démarrage |
| [19 · Dossiers spéciaux, de System 7 à Mac OS 8.1](19-dossiers-speciaux-et-system-7.md) | Dossiers trouvés et nommés par l'Installer d'après la `fld#` du System de la cible ; essais repassés sous System 7.0.1, 7.5.3 et Mac OS 8.1 (QEMU `q800`) ; « Installer Cleanup » ; relire une cible après son démontage |
| [20 · Inventaire des ressources de script du format 4](20-inventaire-du-format-4.md) | Les 25 types d'`InstallerTypes.r` 4.0.3, les PICT d'accueil et d'aide, `incd` et les 29 clauses de règle, par catégorie : rôle, part écrite par InstallerScript, clé du kit ; pas d'écran d'accueil aujourd'hui ; pistes |
| [21 · Écran d'accueil](21-ecran-d-accueil.md) | Clé `splash` : PICT « Splash Screen » et « Color Splash Screen » depuis des fichiers PICT ; écrans d'accueil du corpus ; essais sur Plus en 6.0.8, SE/30 en 7.0.1 et Mac OS 8.1 |
| [22 · Fiche d'un paquet](22-fiche-d-un-paquet.md) | Clé `packages[].about` : `inpc`, `TEXT` et icônes ; bouton « i » et fiche de l'installation personnalisée, observés sur SE/30 en 7.0.1 et Plus en 6.0.8 |
| [23 · Version minimale du System, et `insz`](23-version-minimale-du-system.md) | `min-system` vérifié sur le System de la cible par `checkFileVersion` et `reportVolError` ; essai sur cibles 6.0.7, 6.0.8, 7.0.1 et sans System ; `insz` des scripts d'Apple, formule non retrouvée |
| [24 · Questions ouvertes](24-questions-ouvertes.md) | Installer 4.0 contre 4.0.3 sur toute la matrice ; Plus de 1 et 2 Mo (option `--ram`) ; « Installer Temp » sous 6.0.7 ; deux scripts ; destinations : paquet du System Folder écarté d'un disque sans System |
| [25 · Accessoires de bureau selon le System de la cible](25-accessoires-de-bureau.md) | Accessoire reconnu dans `apple-menu-items` : `DRVR` copié par nom dans le System avant System 7, valise dans Apple Menu Items ensuite ; version lue dans une ressource possédée ; renumérotation par l'Installer ; essais sur Plus en 6.0.8 et SE/30 en 7.0.1 |
