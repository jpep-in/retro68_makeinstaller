# 12 · Kits en YAML validés par un JSON Schema

[English](en/12-yaml-schema.md) · [Index des notes](README.md)

Hôte : macOS, CLion 2025.3.1 ; Apple clang 17.0.0, CMake 4.3.3 ; yaml-cpp 0.9.0 et valijson 1.1.3 installés par Homebrew. Statut : compilé et exécuté sur l'hôte ; complétion essayée dans CLion par l'utilisateur. Date : 31 octobre 2026. Étape A4 de [ROADMAP.md](../ROADMAP.md), première partie.

## Objet

Remplacer l'écriture à la main d'un `.r` de script, avec ses numéros de ressources et ses règles, par la description de ce qu'on installe, dans un format que l'éditeur complète et vérifie sans extension, et que l'outil valide avec la même définition.

## Choix du format

| Format | Complétion et aide dans CLion, sans extension | Le fichier désigne son schéma | Lecture par l'outil |
| --- | --- | --- | --- |
| Langage propre au projet | non | — | analyseur à écrire |
| XML + XSD | oui | oui | libxml2, livrée avec macOS, qui valide aussi |
| JSON + JSON Schema | oui | oui (`$schema`) | lecteur à ajouter ; pas de commentaires |
| TOML + JSON Schema | oui | non : association à régler dans l'IDE | lecteur à ajouter |
| **YAML + JSON Schema** | **oui** | **oui** : `# yaml-language-server: $schema=…` | yaml-cpp et valijson |

Constaté dans les plugins intégrés à CLion 2025.3.1 : les plugins YAML et TOML complètent et documentent depuis un JSON Schema, et le plugin JSON reconnaît dans un YAML les commentaires `# yaml-language-server: $schema=…` et `# $schema: …` ; aucune directive équivalente n'a été trouvée pour TOML. L'utilisateur a choisi YAML, plus courant aujourd'hui qu'XML, après essai de l'échantillon dans CLion. Une première version de CLion ne proposait pas la clé `name` dans un nouvel élément de liste ; le défaut a disparu avec la mise à jour.

## Le schéma et l'exemple

- [schema/v1/macinstaller.schema.json](../schema/v1/macinstaller.schema.json) (JSON Schema draft-07) : nom du kit, System minimal, paquets ; pour chaque paquet, description, redémarrage, fichiers à copier (nom Macintosh, source MacBinary, dossier, sous-dossiers) et fichiers à supprimer. Le dossier se choisit dans une liste fermée (`extensions`, `control-panels`, `application`…). Chaque champ porte une description, affichée comme aide par l'éditeur. Les versions sont des chaînes : un `7.0` sans guillemets est signalé.
- [examples/sample/kit.yaml](../examples/sample/kit.yaml) : un kit d'exemple.

## Lecture et validation

[InstallerScript/kit.cpp](../InstallerScript/kit.cpp) lit le kit avec yaml-cpp et le valide avec valijson contre le schéma, intégré à l'outil à la construction : l'outil et l'éditeur emploient toujours la même définition. Chaque erreur commence par `fichier:ligne:colonne`, celle de la valeur en cause, tirée du chemin JSON Pointer de valijson. Les noms et les textes passent ensuite en MacRoman, avec le même repérage en cas de caractère impossible.

Points du code :

- l'adaptateur YAML de valijson voit toute valeur simple comme du texte : la validation se fait en types souples, qui acceptent `true` et `false` comme booléens et refusent `yes`, comme YAML 1.2 ;
- valijson signale aussi chaque objet et chaque liste englobants (« Failed to validate item #0 in array ») ; seule la première erreur de la chaîne est gardée.

```bash
brew install yaml-cpp valijson
cmake -S . -B build -DRETRO68_TOOLCHAIN=<toolchain Retro68>
cmake --build build && ctest --test-dir build --output-on-failure
build/InstallerScript examples/sample/kit.yaml
```

CMake trouve les paquets de Homebrew sans option. Compilation sans avertissement ; `ctest` : 1 test sur 1 réussi.

| Faute dans le kit | Message |
| --- | --- |
| `folder: extention` | `kit.yaml:6:43: folder: Failed to match against any enum values.` |
| `source` absent | `kit.yaml:6:9: Missing required property 'source'.` |
| clé inconnue `reboot` | `kit.yaml:4:5: Object contains a property that could not be validated … 'reboot'.` |
| `restart: yes` | `kit.yaml:5:14: restart: Value type not permitted by 'type' constraint.` |
| nom avec un caractère japonais | `kit.yaml:4:11: "Café 日" has a character that MacRoman cannot represent` |
| syntaxe YAML cassée | `kit.yaml:2:1: end of sequence flow not found` |

Ces cas sont vérifiés par le test unitaire, avec la ligne et la colonne attendues. Une colonne volontairement fausse dans le test le fait échouer. Les colonnes attendues ont été calculées à part, sur le texte du kit.

## Enseignements

- **Constaté sur l'hôte.** CLion complète, documente et vérifie un kit YAML à partir du schéma désigné dans son premier commentaire, sans extension.
- **Exécuté sur l'hôte.** Le même schéma, intégré à InstallerScript, refuse les mêmes fautes, avec leur emplacement dans le fichier.
- **Exécuté sur l'hôte.** Les deux dépendances ajoutées (yaml-cpp, MIT ; valijson, BSD-2) s'installent par Homebrew et se trouvent sans réglage.

## Limites

- ~~InstallerScript lit et valide seulement~~ : la traduction en script, avec le contrat de protection, est faite depuis ([note 13](13-generation-du-script.md)) ; l'outil demande alors `-o SCRIPT.bin`.
- Les messages sont ceux de valijson, en anglais technique ; la liste des valeurs permises n'est pas rappelée (l'éditeur la montre).
- Un `7.0` sans guillemets est accepté par l'outil comme le texte `7.0`, alors que l'éditeur le signale.
- Paquets Linux de yaml-cpp et valijson non vérifiés ; VS Code demande l'extension YAML de Red Hat.

## Révisions

| Date | Révision |
| --- | --- |
| 31 octobre 2026 | Rédaction. |
| 31 octobre 2026 | Renvoi vers la note 13 : InstallerScript écrit maintenant le script et demande `-o`. |
| 4 novembre 2026 | Schéma déplacé dans `schema/v1/`, à sa version 1.0. |
