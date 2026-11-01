# retro68_makeinstaller

Outillage pour Retro68 qui produit des installeurs Macintosh classiques (System 6.0.7 et plus récent) : un script de l'Installer d'Apple généré depuis la description d'un kit en YAML, et une image disque contenant l'Installer, le script et les fichiers à installer.

État : étude faite ; sémantique de l'Installer 4.0.3 vérifiée sous émulation sur Plus et SE/30, de System 6.0.7 à 7.0.1 (étape A2, [note 11](notes/11-paquets-dialogue-et-invc.md)) ; couche fichier en C++17 (étape A3, [note 13](notes/13-couche-fichier-macbinary-hfs.md)) ; contrat de protection approuvé et vérifié (étape A0, [note 12](notes/12-contrat-a0-meme-version-et-sans-vers.md), [registre de provenance](PROVENANCE.md)) ; InstallerScript écrit, compile et contrôle le script d'un kit (étape A4, [note 15](notes/15-generation-du-script.md)) ; MakeInstaller en fait le disque de distribution, d'où l'on installe depuis le Finder (étape A5, [note 16](notes/16-disque-de-distribution.md)) ; `add_installer()` les relie à la construction d'un projet Retro68, dont une application d'exemple, installée puis lancée depuis le disque cible (étape A6, [note 17](notes/17-add-installer-et-exemple.md)) ; un kit peut aussi installer des ressources dans le System, sans remplacer une version plus récente (étape A7, première partie, [note 18](notes/18-ressources-du-system.md)) ; installations repassées sous System 7.0.1, 7.5.3 et Mac OS 8.1, où l'Installer range chaque fichier dans le dossier spécial du System de la cible, sous le nom de sa langue ([note 19](notes/19-dossiers-speciaux-et-system-7.md)) ; un écran d'accueil facultatif, noir et blanc et couleur ([note 21](notes/21-ecran-d-accueil.md)) ; une fiche par paquet en installation personnalisée ([note 22](notes/22-fiche-d-un-paquet.md)) ; un System minimal vérifié sur le disque cible ([note 23](notes/23-version-minimale-du-system.md)) ; vérifiés sous émulation. Plan : [PLAN.md](PLAN.md).

| Dossier | Contenu |
| --- | --- |
| [notes](notes/) | études et essais déjà menés, avec leur méthode et leurs limites ; sources et liens dans la [note 01](notes/01-references.md) |
| [common](common/), [tests](tests/) | couche commune des outils en C++17 (MacBinary II, MacRoman, volumes HFS par libhfs) et ses tests |
| [InstallerScript](InstallerScript/), [schema](schema/) | kits en YAML : lecture, validation par leur JSON Schema, script de l'Installer écrit en Rez puis compilé |
| [RIncludes](RIncludes/) | types Rez des ressources de script, vérifiés sur les octets des scripts d'Apple |
| [functions](functions/) | code 68000 des scripts, compilé par Retro68 à la construction et intégré à InstallerScript : lecture de la version d'une ressource du System |
| [MakeInstaller](MakeInstaller/) | disque de distribution d'un kit : Installer, script et fichiers sur un volume HFS, en `.dsk` ou en image partitionnée `.hda` |
| [cmake](cmake/), [examples](examples/) | fonction CMake `add_installer()` pour les projets Retro68 ; `hello`, une application et son kit, de la construction à l'installation ; `sample`, un kit qui montre les clés du schéma |
| [prototypes](prototypes/) | outils Python d'étude : codec des scripts, MacBinary, décompression `dcmp` 2 et 3, téléchargement depuis discmaster, banc d'installation sous Snow (`install-test/`, avec des fonctions `invc` et de règle en C pour Retro68) |

Aucun binaire d'Apple n'est destiné à être publié : l'Installer est fourni par l'utilisateur.
