# 21 · Version minimale du System, et `insz`

[English](en/21-minimum-system-version.md) · [Index des notes](README.md)

Hôte : macOS, toolchain Retro68 locale (Rez, libhfs, hfsutils). Banc de la [note 17](17-dossiers-speciaux-et-system-7.md) : Snow v1.5.0, SE/30 en System 7.0.1 anglais, depuis le vrai Finder. Installer 4.0.3 français (System 7.5) du corpus de l'utilisateur. Révision du projet : `b604efd` et les changements que décrit cette note. Statut : compilé et exécuté sur l'hôte ; vérification exécutée en émulation ; rien n'a été essayé sur matériel. Date : 1er novembre 2026.

## Objet

Le kit déclarait déjà son System minimal (`min-system`), mais le script ne le vérifiait pas : InstallerScript ne faisait qu'avertir ([note 13](13-generation-du-script.md), question 9 de [PLAN.md](../PLAN.md)). Le kit de Mamba mettra des ressources dans le System : il faut refuser une cible trop ancienne. La même passe examine `insz`, que le guide recommande pour les scripts de plus de 10 Ko ([note 18](18-inventaire-du-format-4.md)).

## Quel System vérifier

Deux clauses le pourraient. `checkGestalt` sur le sélecteur `sysv` lit le System actif. `checkFileVersion` sur `special-macs:System` lit la ressource `vers` 1 du System de la cible. La note 17 a établi que c'est le System de la cible qui décide de l'installation : démarré en 6.0.8, l'Installer remplit une cible en 7.0.1. C'est donc le System de la cible qu'on vérifie.

Une cible sans System reste acceptée : un kit peut installer une application sur un disque de données.

## Script

`min-system: "6.0.8"` devient une version `vers` de diffusion finale, `$06088000`. Le schéma n'accepte plus qu'une version que `vers` peut porter : un ou deux chiffres, puis jusqu'à deux « .chiffre ». InstallerScript ajoute au script :

- l'`intf` 1 du System de la cible, `special-macs:System`, déjà écrit pour les ressources du System ;
- dans le framework global 765, deux faits :
  - `kTargetSystem` : le System a un fork de ressources, donc il existe ;
  - `kTargetSystemFits` : sa version est celle-là ou plus récente, lue par `checkFileVersion` après la garde `checkFileRsrcForkExists` ;
- dans l'installation standard, un premier ensemble de règles : si `kTargetSystem` et non `kTargetSystemFits`, la clause `reportVolError` affiche « <kit> needs System 6.0.8 or later on the target disk. » ;
- en tête de l'ensemble de chaque paquet, la même condition sans action : la règle tient, l'ensemble s'arrête, et aucun paquet n'est ajouté ;
- dans l'installation personnalisée, la même règle avec `reportVolError`.

Selon le guide, `reportVolError` montre une icône d'avertissement et grise le bouton « Installer », sans empêcher de changer de disque. Le guide conseille de l'appeler depuis le framework standard ou personnalisé plutôt que du global, où il ne grise pas toujours le bouton.

L'avertissement « min-system is not checked yet » disparaît. Le contrôle du script compilé accepte `reportVolError`. Sa règle 4 refuse toujours de lire la version d'un fichier qu'aucun atome ne compare, sauf celle du System de la cible, reconnue au chemin de son `intf`.

## Tests sur l'hôte

`tests/check-script.py`, sur un kit qui exige 6.0.8 :
- l'`intf` du System, les deux faits et la version lue ;
- le message et sa règle, en installation standard et personnalisée ;
- la règle silencieuse en tête de chaque paquet ;
- l'absence d'avertissement, et le contrôle `--check` réussi.

Une version comme `"7.10"` est refusée par le schéma. Deux scripts écrits à la main encadrent l'exemption de la règle 4 : lire la version du System passe, lire celle d'un autre fichier sans atome est refusé. `ctest` : 5 tests sur 5 réussis.

## Essai en émulation

Le kit « Payload Kit » du contrat A0, avec `min-system: "6.0.8"`, passe par InstallerScript et MakeInstaller. L'Installer est lancé depuis le disque de distribution, comme dans la note 17. Les cibles portent le System et le Finder de chaque image, ou rien.

| Cible | Installation standard | Résultat |
| --- | --- | --- |
| System 6.0.7 | icône d'avertissement et le seul message « Payload Kit needs System 6.0.8 or later on the target disk. » ; « Installer » grisé (capture) | rien d'écrit |
| System 6.0.7, installation personnalisée | le même message à la place de la liste ; « Installer » grisé | rien d'écrit |
| System 6.0.8 | « Payload 2.0 », « Notes » | Payload et Notes installés |
| System 7.0.1 | « Payload 2.0 », « Notes » | Payload et Notes installés |
| aucun System | « Payload 2.0 », « Notes » | Payload et Notes installés |

Chaque `snow-runner` sort avec le code 0, par fin de délai.

![Cible en System 6.0.7 pour un kit qui demande 6.0.8 : le message, et le bouton Installer grisé.](captures/21-system-trop-ancien.png)

*Cible en System 6.0.7 pour un kit qui demande 6.0.8 : le message, et le bouton Installer grisé.*

## `insz`

Constaté dans les sources : `insz` 1 donne en octets la taille du sous-tas où l'Installer charge les ressources du script. Sans elle, l'Installer la surestime, ce qui peut demander une partition plus grande. ScriptCheck la calcule sur une liste de types de script, sans que le guide donne la formule.

Les deux scripts 4.x du corpus en portent une :

| Script | `insz` | Ressources des types comptés | Somme de leurs tailles | Écart par ressource |
| --- | --- | --- | --- | --- |
| System 7.5 français | 250 076 | 1 592 | 147 304 | 64,6 octets |
| System Update 3.0 français | 16 488 | 132 | 7 396 | 68,9 octets |

Aucun en-tête de bloc fixe ne rend compte des deux valeurs, avec 8, 12 ou 16 octets par bloc alignés sur 4 : la formule n'est pas retrouvée. Une valeur sous-estimée risquerait un manque de mémoire. Sans `insz`, l'estimation de l'Installer a suffi au script de 24,9 Ko de la note 16 sur un Plus de 4 Mo. Décision proposée : ne pas écrire d'`insz` tant que la formule n'est pas connue ou mesurée.

## Limites

- La version lue est la `vers` 1 du fichier System. Une mise à jour qui ne la change pas, comme un « Tune-Up », n'est pas distinguée.
- Le System actif n'est pas vérifié : un kit dont un composant dépend du System qui tourne pendant l'installation demanderait `checkGestalt`.
- Essai sur SE/30 en System 7.0.1 seulement, une fois par cas. Les textes du message, en anglais comme les autres messages d'InstallerScript, ne sont pas localisés.
- `insz` : deux scripts seulement, sans ScriptCheck pour comparer.

## Révisions

| Date | Révision |
| --- | --- |
| 1er novembre 2026 | Rédaction. |
