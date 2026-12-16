# 05 · Ressources compressées et tomes

[English](en/05-compressed-resources-and-tomes.md) · [Index des notes](README.md)

Statut : exécuté sur l'hôte et sous QEMU ; la décompression des tomes n'a pas abouti.

## Ressources compressées

Les System 7.0 à 7.5.5 et les scripts système d'Apple contiennent des ressources compressées. Observé : elles commencent par `A8 9F 65 72`, suivi d'une longueur d'en-tête (`$0012`), d'une version d'en-tête (8 ou 9), d'un octet d'attributs (1), puis de la longueur décompressée sur 4 octets.

- **Version 8** (scripts système de 7.0.1 et 7.1) : octet de tampon de travail, octet de tampon d'expansion, ID du décompresseur sur 2 octets (0 : `dcmp` 0), 2 octets inutilisés. Non décodé.
- **Version 9** : ID du décompresseur sur 2 octets, puis 4 octets de paramètres.
  - `dcmp` 2 (System 7.0 à 7.1) : un mot inutilisé, la taille de table moins un, un octet de drapeaux (bit 0 : table propre au flux, bit 1 : données marquées). Décodé par [prototypes/dcmp2.py](../prototypes/dcmp2.py). Dans les données marquées, chaque octet de marque annonce huit éléments, bit de poids fort en premier : un bit à 1 lit un indice d'un octet dans la table de mots, un bit à 0 un mot littéral. Sans table propre, la table par défaut est celle de la ressource `dcmp` 2 du System 7.1, 512 octets à l'offset `$D6` ; l'offset a été retrouvé en comparant le résultat au `.MPP` non compressé de 7.5.3.
  - `dcmp` 3 (System 7.5 à 7.5.5) : décompresseur LZ et Huffman de 7 696 octets de code 68000. Il n'est pas reconstitué : [prototypes/dcmp3-qemu.py](../prototypes/dcmp3-qemu.py) exécute le code d'Apple tel quel sur un 68040 nu émulé par `qemu-system-m68k`. Convention d'appel déduite du désassemblage : point d'entrée à l'offset `$20`, résultat sur un mot, trois paramètres longs en ordre Pascal (source = ressource + 18, destination, en-tête de la ressource).

Validation : le nom `.MPP` doit réapparaître à l'offset `$12` du driver décompressé, suivi d'une version et de sa chaîne. Résultats revérifiés sur le corpus : `.MPP` de 7.1 → 57.0.4, de 7.5 → 58.1.3.

Pour MakeInstaller, ces décompresseurs ne servent qu'à lire des fichiers d'Apple ; les scripts et fichiers produits n'ont pas à être compressés.

## Tomes de l'Installer 4

Les installeurs de 7.5, 7.5.1, 7.5.3, 7.5.5 et 7.6 rangent leurs fichiers dans des archives de type `idcp` et de creator `kakc` (« Installation 2ème partie », « Tome d'installation »…). Observé dans « Installation 6ème partie » de 7.5 :

- en-tête : `6B 63 00 01 00 00 00 10 00 00 07 FA 00 00 80 00`, puis un nombre d'entrées vraisemblable (`$24`) ;
- une entrée de 128 octets par fichier, à `$80 × k` : nom en chaîne Pascal à `+$2A`, type à `+$4A`, creator à `+$4E`, dates, puis pour le fork de données et le fork de ressources la longueur, un offset, la taille compressée et une somme de contrôle (fork de ressources à `+$70`) ;
- exemple : EtherTalk Phase 2 (`adev`/`et20`), fork de ressources de 15 250 octets, offset `$4D67`, 7 589 octets compressés.

Les données ne se décompressent pas avec `dcmp` 3 (essai sous QEMU). Le SDK 4.0.3 contient InstaCompOne, l'outil de compression et de découpage ; son guide est à lire avant toute autre tentative.

## Révisions

| Date | Révision |
| --- | --- |
| 30 octobre 2026 | Rédaction. |
