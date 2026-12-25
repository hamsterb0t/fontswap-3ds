[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · **Français** · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# FontSwap pour Nintendo 3DS

Une 3DS n'affiche correctement que les caractères de sa propre région. Les jeux d'autres régions peuvent afficher des carrés vides à la place du texte. FontSwap donne automatiquement à chaque jeu une police qui contient ses caractères, puis remet celle de la console.

**[Guide pas à pas](../tutorial/fr.md)** : installation et utilisation, avec des images.

| Premier lancement : touchez **Créer les fichiers de police** | Ensuite : plus rien à faire |
|---|---|
| ![First start](../images/make-fr.png) | ![Ready](../images/ready-fr.png) |

Du texte coréen avec la police d'une console américaine. Il s'agit d'un petit programme de test dans un émulateur, pas d'un jeu :

| Sans FontSwap | Avec FontSwap |
|---|---|
| ![Without FontSwap](../images/without-fontswap.png) | ![With FontSwap](../images/with-fontswap.png) |

## Fonctions

- Lit la région du jeu à son lancement et remplace la police partagée en mémoire
- Rien à régler pour chaque jeu. Des réglages avancés sont disponibles si vous le souhaitez
- Les fichiers de police sont créés **sur votre console**, à partir des polices qu'elle contient déjà. Aucun PC n'est nécessaire
- Rien n'est écrit dans la mémoire interne de la console (NAND). Un redémarrage remet tout en place. Si une police nécessaire manque sur la console, l'application demande d'abord votre accord, puis installe celle d'origine depuis le serveur de mise à jour de Nintendo (Wi-Fi requis). C'est le seul cas où elle écrit dans la mémoire de la console. Une police déjà présente n'est remplacée que si vous le choisissez : quand la police coréenne de la console n'est pas celle d'origine (par exemple une police coréenne et japonaise combinée), l'application propose de **restaurer la police d'origine** ou de **garder la police actuelle** pour créer les fichiers. Après la restauration, redémarrez la console.
- Application en 12 langues

## Installation en bref

1. Il vous faut une console avec [Luma3DS](https://github.com/LumaTeam/Luma3DS) 13 ou plus récent.
2. Téléchargez le zip depuis **Releases** et copiez `luma` et `3ds` à la racine de la carte SD.
3. Allumez la console en maintenant SELECT, activez **Enable game patching** et appuyez sur START.
4. Appuyez sur L + Bas sur la croix directionnelle + SELECT, réglez **Plugin Loader** sur **[Enabled]** et choisissez **Save settings**.
5. Ouvrez **FontSwap** depuis le Homebrew Launcher : il crée lui-même les fichiers de police. Touchez ensuite **Créer les fichiers de région** si ce bouton est affiché.

Si vous avez déjà un autre `luma/plugins/default.3gx`, renommez-le d'abord. Un seul peut être utilisé.

## Ce qui a été testé

| Console | Version du système | Luma3DS | Éléments testés |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | jeux coréens et américains en mode automatique |
| Ancienne 3DS (Corée) | 11.16.0-42K | 13.5 | le bouton **Créer les fichiers de police**. Les fichiers étaient identiques à ceux créés sur un PC. Aucun jeu n'a été essayé sur cette console |
| New 3DS XL (Europe) | 11.17.0-50E | 13.5 | le bouton **Créer les fichiers de police** fonctionne (retour d'un utilisateur) |

Les essais des deux premières lignes ont été faits avec la version 1.0. La version 1.1 modifie la création des fichiers de police et ce que l'écran affiche en cas d'échec ; cela n'a été essayé que dans un émulateur. La réparation automatique ajoutée dans la version 1.2 n'a été testée que sur PC, pas sur une console.

Les textes affichés par l'application ont été révisés après ces tests. Les nouveaux textes n'ont été vérifiés que dans un émulateur.

**Rien d'autre n'a été testé sur une vraie console.** Le bouton **Créer les fichiers de police** sur des consoles américaines, japonaises, chinoises et taïwanaises et le réglage « Police unifiée » n'ont été essayés que dans un émulateur. Les jeux sur les anciens modèles et sur les consoles d'autres régions n'ont été essayés que par simulation. Les autres versions du système ou de Luma3DS n'ont pas été essayées.

Si vous l'essayez sur une autre console, ouvrez une issue pour nous dire comment cela s'est passé.

## Aucun fichier de Nintendo

Ni ce dépôt ni le téléchargement ne contiennent de polices. Merci de ne pas partager les fichiers de police créés sur votre console et de ne pas les joindre à des issues.

## Fonctionnement

Comment fonctionne la police partagée de la 3DS, comment le plugin la remplace pendant que d'autres programmes la lisent, et pourquoi le menu HOME garde ses caractères.

**[Lire les explications](../how-it-works/fr.md)**

## Pour les développeurs

Voir [docs/BUILD.md](../BUILD.md) (en anglais).

| Dossier | Contenu |
|---|---|
| `plugin/` | le plugin qui change la police au lancement d'un jeu |
| `app/` | l'application FontSwap |
| `src/`, `include/` | les règles de choix de la police (communes aux deux) |
| `tools/` | le même outil de création de polices, pour PC, et les outils qui préparent le plugin et l'archive à publier |
| `tests/` | tests à exécuter sur PC |

## Licence

[MIT License](../../LICENSE). Les bibliothèques ont leurs propres licences : [THIRD_PARTY.md](../../THIRD_PARTY.md).

Ceci est un projet de fans non officiel. Il n'est ni créé ni pris en charge par Nintendo. Nintendo 3DS est une marque de Nintendo. Utilisez-le à vos propres risques et gardez une sauvegarde.
