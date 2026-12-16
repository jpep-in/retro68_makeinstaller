# retro68_makeinstaller — consignes pour les agents

Outillage pour Retro68 qui produit des installeurs Macintosh classiques : `InstallerScript` génère le script de l'Installer d'Apple (format 4.x, exécuté par l'Installer 4.0.3) depuis un kit en YAML, en l'écrivant en Rez avec les types de `RIncludes/InstallerScriptTypes.r`, `MakeInstaller` assemble l'Installer, le script et les fichiers dans une image disque, `add_installer()` relie les deux à CMake. Cibles : System 6.0.7 à 7.x, Macintosh Plus et SE/30.

## Priorités

Ne jamais remplacer un composant plus récent ni perdre une donnée de l'utilisateur, puis compatibilité System 6, puis simplicité, puis fonctionnalités. Le contrat de protection est la section 3 de [PLAN.md](PLAN.md) : toute règle de script le respecte.

## Établir un résultat

- Tout résultat porte son degré de certitude : constaté dans les sources, proposé, compilé, exécuté sur l'hôte, exécuté en émulation, validé sur matériel. Ce qui n'a pas été exécuté est dit.
- Un essai significatif est consigné dans une note de [notes](notes/) : commande exacte, code de sortie, machine, System, mémoire, attendu, observé, limites, tableau des révisions.
- Sous émulation, une cible ne se relit qu'après son démontage (« Put Away ») ou l'extinction du Macintosh : avant, ses dernières écritures peuvent rester dans le cache du volume. Sous System 7, la sortie de l'Installer ne suffit pas ; après un redémarrage, le ménage d'« Installer Cleanup » non plus ([note 17](notes/17-dossiers-speciaux-et-system-7.md)).
- Une case de la [feuille de route](ROADMAP.md) n'est cochée qu'avec un lien vers sa preuve. Le code et sa documentation changent ensemble.

## Code

- Lisible et maintenable par un humain. Commentaires utiles seulement : le pourquoi que le code ne montre pas, en une ligne ; une limite connue s'écrit `shortcut: <la limite>, <quand l'améliorer>`.
- Suivre [Ponytail](https://github.com/DietrichGebert/ponytail) (`skills/ponytail/SKILL.md`, niveau « full ») : la plus petite modification complète, rien d'écrit « pour plus tard », pas de dépendance ajoutée pour quelques lignes ; une petite vérification pour toute logique non triviale. Ne jamais retirer une validation d'entrée ni une gestion d'erreur qui évite une perte de données.
- Outils de l'hôte en C++17 avec CMake ; ils dépendent d'une toolchain Retro68 installée (`Rez`, `libhfs`, et `m68k-apple-macos-gcc` pour le code 68000 de [functions](functions/), sans globale ni adresse absolue) et de yaml-cpp et valijson pour les kits. Un kit est un YAML validé par [schema/v1/macinstaller.schema.json](schema/v1/macinstaller.schema.json) : toute nouvelle clé passe d'abord par le schéma. Prototypes d'étude en Python dans [prototypes](prototypes/).
- Construire et tester :

  ```bash
  brew install yaml-cpp valijson   # lecture et validation des kits ; les tests demandent aussi Python 3
  cmake -S . -B build -DRETRO68_TOOLCHAIN=<toolchain Retro68>
  cmake --build build && ctest --test-dir build --output-on-failure
  ```

## Branches et validation

- Partir de `main` à jour et créer une branche de travail par sujet, par défaut `codex/<sujet>`. Ne jamais committer directement sur `main`.
- Faire les commits demandés sur la branche de travail, signés avec la clé SSH configurée, sans ligne `Co-Authored-By`.
- Fusionner dans `main` uniquement sur demande, une fois le travail terminé, relu et validé par les vérifications adaptées. Vérifier la documentation et les preuves des essais avant la fusion.

## Interdits

- Ne pas créer de commit, pousser, publier ni ajouter de remote sans demande explicite.
- Aucun fichier ni aucune ligne d'Apple ou d'un tiers dans le dépôt : documentation, Installer, scripts, Systems, ROM restent dans le dossier local `references/`, ignoré par Git. Seuls les faits du format nécessaires à l'interopérabilité sont repris ; [PROVENANCE.md](PROVENANCE.md) les recense.
- La documentation ne mentionne que ce qui est dans le dépôt ; les sources externes passent par leurs liens publics, dans la [note 01](notes/01-references.md).
- Ne jamais modifier une image disque ouverte par un émulateur ; travailler sur des copies.
- Aucun mot de passe ni secret dans le dépôt ou un journal.

## Langues

Code, identifiants, commentaires, scripts et messages des programmes en anglais. Documentation technique en français. Mettre à jour ensemble [README.md](README.md) (anglais par défaut) et [README.fr.md](README.fr.md), ainsi que les [notes françaises](notes/README.md) et leurs [traductions anglaises](notes/en/README.md). Chaque README renvoie aux notes de sa langue. Termes techniques d'Apple tels qu'Inside Macintosh et les guides de l'Installer les emploient.

## Où trouver le reste

- [Plan technique, décisions et risques](PLAN.md) et [feuille de route A0 à A8](ROADMAP.md).
- Études et essais : [notes](notes/README.md).
- Provenance de chaque fichier : [PROVENANCE.md](PROVENANCE.md).
- Couche commune des outils : [common](common/) ; tests et contre-épreuve hfsutils : [tests](tests/), [note 11](notes/11-couche-fichier-macbinary-hfs.md).
- Script produit par InstallerScript et contrôle des types Rez : [note 13](notes/13-generation-du-script.md). Inventaire des ressources et des clauses du format 4, avec la part prise en charge : [note 18](notes/18-inventaire-du-format-4.md). Écran d'accueil : [note 19](notes/19-ecran-d-accueil.md). Fiche d'un paquet : [note 20](notes/20-fiche-d-un-paquet.md). System minimal et `insz` : [note 21](notes/21-version-minimale-du-system.md). Questions ouvertes du plan (Installer 4.0, mémoire, destinations) : [note 22](notes/22-installer-4-0-memoire-et-disque-sans-system.md). Accessoires de bureau selon le System de la cible : [note 23](notes/23-accessoires-de-bureau.md). Ensembles de paquets et installation standard choisie : [note 24](notes/24-ensembles-de-paquets.md). Fichier exigé et fichier qui écarte un paquet : [note 25](notes/25-conditions-sur-la-cible.md). Disque rangé, messages groupés, version et icône de la fiche : [note 26](notes/26-disque-range-et-messages.md). Dossiers importés depuis une image, schéma v1 et noms des clés : [note 27](notes/27-dossier-rempli-depuis-une-image.md). Guide du développeur : [README.md](README.md) et [README.fr.md](README.fr.md).
- Disque de distribution : [note 14](notes/14-disque-de-distribution.md). Fonction `add_installer()` et exemple Retro68 : [cmake](cmake/add_installer.cmake), [examples/hello](examples/hello/), [note 15](notes/15-add-installer-et-exemple.md).
- Ressources du System (profil P2), fonctions 68000 et matrice sous Snow : [functions](functions/), [note 16](notes/16-ressources-du-system.md).
- Banc d'installation sous Snow, et sous QEMU `q800` pour Mac OS 8 : [prototypes/install-test](prototypes/install-test/), méthode dans les notes 07 à 10, 16 et 17.
