# retro68_makeinstaller

Outillage pour Retro68 qui produit des installeurs Macintosh classiques (System 6.0.7 et plus récent) : un script de l'Installer d'Apple généré depuis des sources Rez, et une image disque contenant l'Installer, le script et les fichiers à installer.

État : étude faite ; sémantique de l'Installer 4.0.3 vérifiée sous émulation sur Plus et SE/30, de System 6.0.7 à 7.0.1 (étape A2, [note 11](notes/11-paquets-dialogue-et-invc.md)) ; couche fichier en C++17 (étape A3, [note 13](notes/13-couche-fichier-macbinary-hfs.md)) ; contrat de protection approuvé et vérifié (étape A0, [note 12](notes/12-contrat-a0-meme-version-et-sans-vers.md), [registre de provenance](PROVENANCE.md)) ; InstallerScript et MakeInstaller à venir. Plan : [PLAN.md](PLAN.md).

| Dossier | Contenu |
| --- | --- |
| [notes](notes/) | études et essais déjà menés, avec leur méthode et leurs limites ; sources et liens dans la [note 01](notes/01-references.md) |
| [common](common/), [tests](tests/) | couche commune des outils en C++17 (MacBinary II, MacRoman, volumes HFS par libhfs) et ses tests |
| [InstallerScript](InstallerScript/), [schema](schema/), [examples](examples/) | lecture et validation des kits en YAML, leur JSON Schema, un kit d'exemple |
| [prototypes](prototypes/) | outils Python d'étude : codec des scripts, MacBinary, décompression `dcmp` 2 et 3, téléchargement depuis discmaster, banc d'installation sous Snow (`install-test/`, avec des fonctions `invc` et de règle en C pour Retro68) |

Aucun binaire d'Apple n'est destiné à être publié : l'Installer est fourni par l'utilisateur.
