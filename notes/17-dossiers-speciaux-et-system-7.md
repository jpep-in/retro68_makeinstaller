# 17 · Dossiers spéciaux, de System 7 à Mac OS 8.1

[English](en/17-special-folders.md) · [Index des notes](README.md)

Hôte : macOS, toolchain Retro68 locale (Rez, libhfs, hfsutils), QEMU 11.1.0. Bancs : Snow v1.5.0 par `snow-runner` du dépôt Mamba (révision `6c3ac65`) ; SE/30 avec la mémoire par défaut de Snow, ROM `97221136` et ROM vidéo de la matrice de Mamba ; Macintosh Plus de 4 Mo, ROM `4D1F8172`, pour les essais sous System 6.0.8 ; QEMU, machine `q800` (Quadra 800, 68040) de 128 Mo, ROM `F1ACAD13`, pour Mac OS 8.1. Installer 4.0.3 français (System 7.5) du corpus de l'utilisateur. Révision du projet : `431a428` et les changements que décrit cette note. Statut : exécuté en émulation ; rien n'a été essayé sur matériel. Date : 1er novembre 2026.

## Objet

Le System Folder change avec System 7 : les extensions, tableaux de bord et préférences y ont leurs dossiers, dont le nom dépend de la langue du System. Un kit désigne ces dossiers par leur rôle (`extensions`, `control-panels`…), et InstallerScript les écrit `special-extn`, `special-ctrl`… sans aucune ressource `fld#` dans le script. Il fallait vérifier que l'Installer place lui-même chaque fichier dans le bon dossier, sous le bon nom, puis repasser sous System 7 les essais des notes 10 à 16, faits jusqu'ici sous System 6.0.8.

## Ce que dit le guide

Constaté dans les sources : le « Installer 4.0.3 Technical Guide », section « Installing into Special Folders », ramène les dossiers spéciaux au System Folder quand la cible porte un System antérieur à 7.0. Pour les nommer, l'Installer cherche le type du dossier dans une ressource `fld#`, dans cet ordre : script, System de la cible, Installer, System actif. Le guide conseille de ne pas mettre de `fld#` dans le script, pour que les System localisés soient servis.

Le guide de l'Installer 3.4 dit autre chose : sans `fld#` dans le script, tous les dossiers spéciaux vont au System Folder. La [note 04](04-script-sources-et-versions.md) le rapportait ; il ne vaut pas pour l'Installer 4.0.3.

Les ressources `fld#` 0 lues dans les System des images essayées :

| System | `vers` 1 | Extensions | Tableaux de bord | Préférences | Menu Pomme | Démarrage |
| --- | --- | --- | --- | --- | --- | --- |
| 6.0.8, 6.0.7 | région 0 | pas de `fld#` | | | | |
| 7.0.1 | région 0 | Extensions | Control Panels | Preferences | Apple Menu Items | Startup Items |
| 7.5.3 | région 0 | Extensions | Control Panels | Preferences | Apple Menu Items | Startup Items |
| Mac OS 8.1 | `F3-8.1`, région 1 | Extensions | Tableaux de bord | Préférences | Dossier Menu Pomme | Ouverture au démarrage |
| Installer 4.0.3 français | `F1-4.0.3`, région 1 | Extensions | Tableaux de bord | Préférences | Dossier Menu Pomme | Démarrage |

Le nom du dossier de démarrage distingue les deux sources possibles pour une cible en Mac OS 8.1 : « Ouverture au démarrage » vient du System, « Démarrage » viendrait de l'Installer.

## Banc

Images : System 7.0.1 et 7.5.3 de la matrice de Mamba (volume « Macintosh HD ») ; Mac OS 8.1 français de l'utilisateur, préparé pour Basilisk II (volume « Mac HD 8 », dossier « Dossier Système »), copié puis partitionné par `partition-image.py` du dépôt Mamba avec le driver de l'image de System 6.0.8. Snow n'émule pas de 68040 : Mac OS 8.1 n'y sert que de System sur une cible inactive, et démarre sous QEMU.

Outils, dans [prototypes/install-test](../prototypes/install-test/) :

- [mkkit-folders.py](../prototypes/install-test/mkkit-folders.py) construit le kit des dossiers et ses cibles ;
- [mkkit-p2.py](../prototypes/install-test/mkkit-p2.py) prend maintenant le System et le Finder de ses cibles dans une image au choix (`TARGET_SYSTEM`, `TARGET_SYSTEM_FOLDER`), garde le type `zsys` des System 7, et agrandit la cible selon leur taille ;
- [finder-install.sh](../prototypes/install-test/finder-install.sh) mène un cas sous Snow depuis le vrai Finder de System 7 et démonte la cible avant la fin ;
- [qemu-q800.py](../prototypes/install-test/qemu-q800.py) mène la machine `q800` par QMP, au clavier, avec des captures.

```bash
python3 -I prototypes/install-test/mkkit-folders.py build "<Installer 4.0.3.bin>" <dossier> sys7 sys7-bare sys7-local sys6
SYSTEM7=<image de Mac OS 8.1> SYSTEM7_FOLDER="Dossier Système" \
    python3 -I prototypes/install-test/mkkit-folders.py build "<Installer 4.0.3.bin>" <dossier> sys7 sys7-bare
TARGET_SYSTEM=<image de System 7.0.1> python3 -I prototypes/install-test/mkkit-p2.py build "<Installer 4.0.3.bin>" <dossier> \
    absent older same newer damaged mixed unreadable taken byname nosystem full
bash prototypes/install-test/finder-install.sh <dossier>/<cas> <dossier>/kit/dist.hda s std
python3 -I prototypes/install-test/mkkit-folders.py read <dossier>/<cas>/run-s/scsi1.img <dossier>/<cas>/run-s
```

Sous 7.0.1, le Finder ouvre le disque du kit d'un double-clic à 25 s, puis l'Installer ; « Lecteur » choisit Cible, « Installer » installe, « Quitter » ferme ; enfin Cible est sélectionnée, retirée par ⌘Y et confirmée. Selon le kit, l'Installer est ailleurs dans la fenêtre : `INSTX=40 INSTY=92` pour les kits du contrat A0 et des ressources. Sous 7.5.3 : `SYSTEM=<image de System 7.5.3> OPEN=keys T0=70000 KITY=210 CIBY=157`. Le mode `custom` passe en installation personnalisée et coche le premier paquet ; le mode `boot` installe sur le disque de démarrage et finit par « Shut Down ».

Sous QEMU, les disques sont des copies ; le System de 8.1 démarre en 60 s environ :

```bash
python3 -I prototypes/install-test/qemu-q800.py <dossier> "<ROM du Quadra 800>" 0=<copie de os81.hda> 2=<copie de dist.hda> -- \
    62:type:folder 64:key:meta_l-o 80:type:o 82:key:shift-tab 86:key:meta_l-o 100:shot:c100 102:key:ret \
    112:shot:c112 114:key:kp_enter 125:shot:c125 130:key:power 135:key:ret 160:quit
```

« folder » et ⌘O ouvrent le disque du kit ; « o » sélectionne « On Disk », ⇧Tab l'élément précédent, l'Installer, que ⌘O lance ; Retour installe, Entrée ferme l'alerte finale ; la touche d'alimentation, puis Retour, éteignent le Macintosh, ce qui arrête QEMU. Pour le kit des ressources : `62:type:test`, `80:type:i`, puis Entrée sur « Redémarrer ».

Chaque `snow-runner` sort avec le code 0, par fin de délai ; QEMU avec le code 0, après l'extinction.

### Mise au point

| Observé | Cause, établie par un essai de contrôle | Suite |
| --- | --- | --- |
| Sous 7.0.1, un dossier vide «  Installer Temp » dans le System Folder de chaque cible, après « Quitter » et le retour au Finder | le même cas, Cible retirée par ⌘Y avant la fin : plus de dossier. La suppression restait dans le cache du volume quand l'émulateur s'arrêtait | `finder-install.sh` retire Cible, ou éteint le Macintosh pour le disque de démarrage |
| Hello encore ouvert, Cible refusée par ⌘Y (« items that are in use ») | sous System 7, un clic sur le bureau ramène le Finder au premier plan au lieu d'arriver à Hello | Hello est fermé par une touche |
| Sous 7.5.3, le double-clic sélectionne le disque du kit sans l'ouvrir ; ⌘O à 47 s ne l'ouvre pas non plus | non établie ; à 70 s, ⌘O ouvre le disque | `OPEN=keys`, à 70 s |
| Sous 8.1, « instal » tapé dans la fenêtre du kit sélectionne « On Disk » | non établie : seule la dernière touche semble compter dans la fenêtre, alors que « folder » sélectionne le disque du kit sur le bureau | « o », puis ⇧Tab |
| Sous 8.1, Retour ne ferme pas l'alerte « L'installation a réussi » | non établie ; Entrée du pavé numérique la ferme | `kp_enter` |
| Dossiers « Pr√©f√©rences » créés par `mkkit-folders.py` sur une cible en 8.1 | les noms accentués passaient à hfsutils en UTF-8 | noms passés en MacRoman |

## Dossiers spéciaux

Le kit compte un paquet de huit fichiers : « In System Folder » (`system-folder`), « In Extensions » et « In Subfolder » (`extensions`, le second avec `path: Test Kit`), « In Control Panels », « In Preferences », « In Apple Menu », « In Startup Items », et « On Disk » (`target-disk`).

| Démarrage | Cible | Dossiers sur la cible avant | Résultat |
| --- | --- | --- | --- |
| 7.0.1, SE/30 | System 7.0.1 | les dossiers du System | chaque fichier dans son dossier ; « Test Kit » créé dans Extensions |
| 7.0.1 | System 7.0.1 | aucun | dossiers créés sous les noms anglais du System de la cible, pas sous les noms français de l'Installer |
| 7.0.1 | System 7.0.1 dont la `fld#` donne d'autres noms : « Extensions (cible) », « Tableaux (cible) »… | aucun | dossiers créés sous ces noms |
| 7.0.1 | Mac OS 8.1 français | les dossiers du System | chaque fichier dans son dossier français |
| 7.0.1 | Mac OS 8.1 français | aucun | « Dossier Menu Pomme », **« Ouverture au démarrage »**, « Préférences », « Tableaux de bord » et « Extensions » créés |
| 7.0.1 | System 6.0.8 | — | tous les fichiers dans le System Folder, et « Test Kit » aussi |
| 6.0.8, Plus | System 7.0.1 | les dossiers du System | chaque fichier dans son dossier |
| 6.0.8, Plus | System 6.0.8 | — | tous dans le System Folder |
| 7.0.1 | disque de démarrage | les dossiers du System | chaque fichier dans son dossier ; aucun redémarrage demandé |
| 7.5.3, SE/30 | System 7.5.3, avec ou sans dossiers | | chaque fichier dans son dossier, créé au besoin sous son nom anglais |
| 7.5.3 | disque de démarrage | les dossiers du System | alerte : l'installation sur le disque de démarrage demande de quitter les autres applications (capture) ; « Continuer », puis chaque fichier dans son dossier |
| Mac OS 8.1, `q800` | disque de démarrage | les dossiers du System | le Finder quitte sans alerte ; chaque fichier dans son dossier français (capture) |

« On Disk » est à la racine dans tous les cas. Une fois le volume démonté ou le Macintosh éteint, aucune cible ne garde «  Installer Temp ».

![Sous 7.5.3, l'Installer demande de quitter les autres applications avant d'écrire sur le disque de démarrage.](captures/17-autres-applications.png)

*Sous 7.5.3, l'Installer demande de quitter les autres applications avant d'écrire sur le disque de démarrage.*

![L'Installer 4.0.3 sous Mac OS 8.1, sur le disque de démarrage.](captures/17-installer-mac-os-8.png)

*L'Installer 4.0.3 sous Mac OS 8.1 français, sur le disque de démarrage.*

## Fichiers (contrat A0)

Cas de [mkkit-yaml.py](../prototypes/install-test/mkkit-yaml.py), kit « Payload Kit », cibles sans System :

| Cible | 7.0.1, standard | 7.0.1, personnalisée | 7.5.3, standard |
| --- | --- | --- | --- |
| absent | Payload 2.0 et Notes installés | | |
| sans `vers` | Payload intact, sans fork de ressources ni date changée ; Notes installé | | |
| Payload 1.0 | Payload 2.0 installé ; Notes installé | | idem |
| Payload 2.0 | Payload intact ; Notes installé | Payload proposé et coché : réinstallé | |
| Payload 3.0 | Payload 3.0 intact ; Notes installé | Payload absent de la liste, Notes seul | idem |

Comme sous 6.0.8 (notes 10 et 13), le fichier remplacé garde les dates de la cible.

## Exemple `hello`

L'exemple de la [note 15](15-add-installer-et-exemple.md), reconstruit à la révision `431a428`, s'installe sous 7.0.1 sur une cible vide. La cible relue contient « Hello Folder » et Hello (`APPL`/`MIex`, fork de ressources de 12 586 octets), sans «  Installer Temp ». Hello, lancé depuis Cible, affiche sa fenêtre.

## Ressources du System (profil P2)

Le kit de la [note 16](16-ressources-du-system.md) sur des cibles dont le System Folder porte le System et le Finder de chaque version :

| Cas | 7.0.1 | 7.5.3 | Mac OS 8.1, cible inactive |
| --- | --- | --- | --- |
| absent, older, same, newer, mixed, unreadable, taken, byname | ressources comme sous 6.0.8 ; messages relus pour same, unreadable et taken, les mêmes | absent, newer, mixed : ressources comme sous 6.0.8 | absent, newer, mixed : ressources comme sous 6.0.8 |
| nosystem | « Le logiciel système requis… est absent de "Cible" », rien d'écrit | | |
| full | « 23 Ko requis, 0 Ko disponibles », rien d'écrit | | |
| damaged, personnalisée | `DRVR` 62 réparé, 30 octets | | |
| newer, personnalisée | Pair A, Pair B et Big Header seuls proposés ; les 3.0 conservées | | |

Installation dans le System actif, qui demande un redémarrage :

| System | Avant l'installation | Après « Redémarrer » | Après l'extinction |
| --- | --- | --- | --- |
| 6.0.8, Plus, copie allégée de la note 16 | — | deux démarrages de la ROM dans le journal ; Finder | les neuf ressources ; ni « Installer Temp » ni « Installer Cleanup » |
| 7.0.1, SE/30 | aucune alerte | deux démarrages de la ROM ; Finder | idem |
| 7.5.3, SE/30 | alerte « autres applications », « Continuer » | deux démarrages de la ROM ; Finder | idem |
| Mac OS 8.1, `q800` | le Finder quitte sans alerte ; « Redémarrer » (capture) | écran de démarrage de Mac OS, Finder | idem |

![Sous Mac OS 8.1, l'installation de ressources dans le System actif demande un redémarrage.](captures/17-mac-os-8-redemarrer.png)

*Sous Mac OS 8.1, l'installation de ressources dans le System actif demande un redémarrage.*

## « Installer Temp » et « Installer Cleanup »

La note 16 avait trouvé sous 6.0.8, après le redémarrage, l'ancien System dans « Installer Temp » et un fichier « Installer Cleanup », même après un second démarrage. Ces essais-là arrêtaient l'émulateur sans démonter le disque. Rejoué sur la même copie allégée de System 6.0.8, avec « Shut Down » après le redémarrage, le cas ne laisse plus rien : « Installer Cleanup » fait le ménage au démarrage suivant, mais ce ménage reste dans le cache tant que le volume n'est pas démonté. Il en va de même de 7.0.1 à Mac OS 8.1.

## Enseignements

- **Exécuté en émulation.** L'Installer 4.0.3 place un fichier `special-xxxx` dans le dossier spécial du System de la cible, de System 7.0.1 à Mac OS 8.1, et dans le System Folder quand la cible porte System 6. C'est le System de la cible qui décide, pas le System actif : démarré en 6.0.8, l'Installer remplit les dossiers d'une cible en 7.0.1.
- **Exécuté en émulation.** Le nom d'un dossier vient de la `fld#` du System de la cible : un dossier absent est créé sous ce nom, celui de l'Installer n'est pas employé. Un script sans `fld#`, comme ceux d'InstallerScript, sert donc les System localisés.
- **Exécuté en émulation.** Les contrats des fichiers (A0) et des ressources du System (P2) donnent les mêmes résultats sous 7.0.1, 7.5.3 et Mac OS 8.1 que sous 6.0.8.
- **Exécuté en émulation.** Pour écrire sur le disque de démarrage, l'Installer fait quitter les autres applications : sous 7.5.3 il le demande, sous Mac OS 8.1 il quitte le Finder sans alerte, sous 7.0.1 aucune alerte n'est apparue.
- **Exécuté en émulation.** Après une installation dans le System actif et le redémarrage, « Installer Cleanup » retire « Installer Temp » et se retire lui-même, de 6.0.8 à Mac OS 8.1. Le constat contraire de la note 16 venait du banc.
- **Exécuté en émulation.** Sous émulation, une cible ne se relit qu'après son démontage ou l'extinction : sous System 7, la sortie de l'Installer ne suffit pas.

## Limites

- System 7.1 n'a pas été essayé : l'utilisateur l'a jugé inutile.
- 7.5.3 et Mac OS 8.1 sur un banc allégé : ni personnalisée, ni contrat A0 hors deux cas sous 7.5.3, ni cas unreadable, taken, byname, nosystem et full. Mac OS 8.1 n'a démarré que sous QEMU, au clavier, sans essai de la souris.
- La cible localisée « (cible) » est simulée par une `fld#` réécrite ; seul Mac OS 8.1 est un System localisé réel. Aucun System 7 français n'a été essayé.
- L'application qui provoque l'alerte de 7.5.3 n'est pas établie ; l'image affiche une note de Stickies au démarrage.
- `special-font`, `special-prnt` et les dossiers propres à 7.5 et 8 (« Shutdown Items », « Launcher Items »…) ne sont pas proposés par le schéma et n'ont pas été essayés.
- La place demandée pour une installation dans le System actif n'a été mesurée que sous 6.0.8 (note 16) : les disques de démarrage de ces essais avaient beaucoup de place.
- Chaque cas a tourné une fois, avec des clics ou des touches à instants fixes ; chaque résultat a été vérifié par la relecture du disque après son démontage ou l'extinction.

## Révisions

| Date | Révision |
| --- | --- |
| 1er novembre 2026 | Rédaction. |
