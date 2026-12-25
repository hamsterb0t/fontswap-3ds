# Fonctionnement de FontSwap

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · **Français** · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Cette page explique ce que FontSwap fait à l'intérieur de la console. Vous n'en avez pas besoin pour utiliser l'application. Pour cela, consultez le [guide](../tutorial/fr.md).

## 1. Le problème

Une 3DS a une seule **police partagée**. Au démarrage de la console, un module système (NS) décompresse la police de la région de la console, depuis la mémoire interne (NAND) vers un bloc fixe de la mémoire vive. Le menu HOME et presque tous les jeux affichent leur texte avec cet unique exemplaire.

Il existe quatre polices de ce type :

| Nom court | Région | Caractères principaux |
|---|---|---|
| `std` | Japon, États-Unis, Europe, Australie | latins, kana, kanji japonais |
| `kr` | Corée | latins, hangul |
| `cn` | Chine | latins, chinois simplifié |
| `tw` | Taïwan | latins, chinois traditionnel |

Un jeu coréen sur une console américaine demande des caractères hangul. La police `std` n'en a pas, et le jeu affiche des carrés.

FontSwap met la bonne police dans ce bloc de mémoire vive juste avant le démarrage du jeu, puis remet la police de la console pour le menu HOME. La NAND est seulement lue. Après un redémarrage, NS remplit de nouveau le bloc : il ne reste donc rien de la modification.

## 2. Les composants

| Composant | Emplacement | Rôle |
|---|---|---|
| Plugin | `luma/plugins/default.3gx` | s'exécute au démarrage de chaque jeu, choisit la police et l'écrit |
| Application | `3ds/fontswap.3dsx` | crée une fois les fichiers de police, crée les fichiers de région, contient les réglages |
| Fichiers de police | `3ds/fontswap/fonts/` | créés sur votre console à partir de ses propres polices |

Le plugin utilise le chargeur de plugins de [Luma3DS](https://github.com/LumaTeam/Luma3DS). Luma3DS charge `default.3gx` dans chaque jeu et l'exécute **avant** la première instruction du jeu. Quand le plugin a terminé, le jeu démarre et trouve la bonne police, comme si elle avait toujours été là.

## 3. À quoi ressemble un fichier de police

```
en-tête     hauteur d'une ligne, et emplacement des autres parties
feuilles    images de tous les caractères dans des cases égales, 16 niveaux de gris
CWDH        la largeur du caractère de chaque case
CMAP        quel caractère se trouve dans quelle case
```

Pour afficher « A », un programme cherche la case de « A » dans CMAP et sa largeur dans CWDH, puis copie la case depuis la feuille. Dans la mémoire vive, les parties sont reliées par des adresses, et le bloc peut contenir 3 350 400 octets de police. Deux polices complètes n'y tiennent pas.

## 4. Ce qui se passe au démarrage d'un jeu

1. Le plugin demande à Luma3DS le title ID du programme dans lequel il s'exécute. Il ne continue que pour les jeux et les démos.
2. Il cherche le bloc et vérifie que celui-ci contient vraiment une police. Si quoi que ce soit semble anormal, il n'écrit rien.
3. Il lit la région de la console dans le bloc lui-même (un numéro y indique laquelle des quatre polices a été chargée au démarrage). Il ne la demande pas au système, car Luma3DS pourrait répondre par la région du jeu (voir la section 8).
4. Il lit la région du jeu dans le fichier d'icône du jeu, qui contient une liste des régions autorisées.
5. Il choisit la police. La première règle qui convient est appliquée :
   1. une police que vous avez choisie pour ce jeu
   2. un préréglage qui désigne ce jeu
   3. une police que vous avez choisie pour la région du jeu
   4. un préréglage pour la région du jeu
   5. la région indiquée dans le fichier de région du jeu, `locale.txt`
   6. la région indiquée dans l'icône du jeu
   7. la police de la console
6. Si cette police est déjà dans le bloc, rien n'est écrit. Pour le savoir, FontSwap laisse une petite marque (`FSWP` et le nom de la police) dans un endroit inutilisé du bloc.
7. Sinon, il écrit la police, et le jeu démarre.

Les jeux qui fonctionnent dans toutes les régions reçoivent la police de la console. Ce qui a été décidé est noté dans `3ds/fontswap/plugin.log`.

## 5. Une police pour deux programmes

Le menu HOME continue de tourner derrière le jeu et utilise le même bloc. Un simple échange de polices pose donc un problème : le menu HOME retient le texte qu'il a déjà mis en page sous forme de **positions de cases**, et non de caractères. Si on met une autre police, les mêmes cases contiennent d'autres caractères, et le menu HOME affiche les mauvais.

Pour les jeux coréens sur les consoles japonaises, américaines et européennes, l'application crée donc une police spéciale, `dual_std_kr.bcfnt` :

- Au départ, c'est une copie exacte de la police `std`. Chaque caractère conservé garde sa case : le texte déjà mis en page par le menu HOME reste donc correct.
- Les caractères coréens vont dans les cases vides et dans celles de kanji rares. L'ordre est fixe : d'abord les kanji absents de la liste standard japonaise des kanji courants (JIS niveau 1), et des kanji courants seulement si cela ne suffit pas. Les kana et les lettres grecques et russes sont partagés.
- Elle a **deux listes** (CMAP) pour les mêmes images. La liste HOME contient les caractères `std`, ainsi que le hangul. La liste du jeu contient les caractères et les largeurs de la police coréenne : le texte du jeu a donc la largeur prévue par ses créateurs.

```
                  ┌─ liste HOME ───→ caractères std + hangul
les mêmes cases ──┤
                  └─ liste du jeu ─→ caractères et largeurs de la police coréenne
```

Pour passer du menu HOME au jeu et inversement, il suffit alors de changer deux nombres dans l'en-tête, au lieu d'écrire 3 Mo. Si un jeu américain ou européen suit un jeu coréen, la police peut rester, car ces jeux n'utilisent pas les kanji rares.

Pour toutes les autres combinaisons, par exemple un jeu chinois sur une console américaine, le plugin écrit la police complète de la région du jeu, puis de nouveau celle de la console quand le menu HOME s'ouvre ou que le jeu se termine.

**Police unifiée** (un réglage) utilise `uni_std_kr.bcfnt`. Cette police contient les caractères `std` et le hangul avec une seule liste, et conserve davantage de kanji. Elle est écrite une fois après le démarrage de la console, puis n'est plus jamais changée.

## 6. Écrire pendant que d'autres lisent

Le menu HOME peut chercher un caractère à tout moment, même au milieu d'une écriture. S'il suivait une adresse à moitié écrite, il planterait. C'est vraiment arrivé sur une New 3DS avec une ancienne version. Le plugin travaille maintenant dans cet ordre :

1. Laisser la marque « pas terminé » dans le bloc. Si la console est éteinte ou si le jeu est arrêté de force à ce moment, la prochaine exécution sait qu'il faut recommencer l'écriture.
2. Écrire les nouvelles tables (CWDH et CMAP) à un endroit que personne ne lit, et compléter leurs adresses.
3. Faire pointer l'en-tête vers les nouvelles tables, en une seule fois.
4. Attendre 60 ms, plus que la durée de n'importe quelle recherche, avant d'écraser les anciennes tables.
5. Écrire les images. Dans le pire des cas, un caractère s'affiche mal pendant un instant, mais rien ne peut planter.
6. Remplacer la marque par le nom de la police.

Si la lecture du fichier de police échoue en cours de route, la police de la console est remise en place.

**Comment le plugin accède au bloc.** Pour les jeux, le bloc est en lecture seule. Luma3DS ouvre aux plugins une fenêtre sur la mémoire physique, et le bloc se trouve toujours au début de la partie réservée au système. Le plugin écrit à travers cette fenêtre. L'espace d'adressage du jeu reste exactement tel qu'il était, et c'est important : avec une ancienne version qui le modifiait, un jeu s'est arrêté dès son démarrage.

## 7. Retour à la police de la console

Luma3DS prévient le plugin quand le menu HOME s'ouvre, quand le jeu reprend et quand il se termine. Un deuxième petit thread attend ces messages et change la police à chaque fois. Luma3DS les déduit des appels du jeu lui-même : le message « le jeu reprend » peut donc arriver un peu trop tôt. Avec la police de la section 5, c'est sans conséquence. Avec un échange complet, le menu HOME peut afficher de mauvais caractères pendant un instant.

## 8. Fichiers de région

Certains jeux demandent sa région à la console au démarrage et s'arrêtent si ce n'est pas la leur. Luma3DS peut donner une autre réponse à un jeu précis, s'il existe un fichier `luma/titles/<title ID>/locale.txt` qui contient par exemple `KOR KO`. **Créer les fichiers de région** écrit ce fichier pour les jeux installés d'une autre région. Il utilise la langue de votre console si les jeux de cette région la proposent. Les fichiers déjà présents ne sont jamais modifiés. Luma3DS ne les lit que si **Enable game patching** est activé.

## 9. Pourquoi les polices sont créées sur votre console

Les polices appartiennent à Nintendo : le téléchargement n'en contient donc aucune. Mais une console garde aussi dans sa NAND des polices d'autres régions, sous forme de données système ordinaires qu'une application a le droit d'ouvrir. Une police absente est laissée de côté. **Créer les fichiers de police** les décompresse, crée les polices spéciales et enregistre le tout sur la carte SD. Chaque fichier ne reçoit son nom qu'une fois complet : un fichier à moitié écrit n'est donc jamais utilisé. Si une police nécessaire manque sur la console, l'application demande d'abord votre accord, puis installe celle d'origine depuis le serveur de mise à jour de Nintendo (Wi-Fi requis). C'est le seul cas où elle écrit dans la mémoire de la console. Une police déjà présente n'est remplacée que si vous le choisissez : quand la police coréenne de la console n'est pas celle d'origine (par exemple une police coréenne et japonaise combinée), l'application propose de **restaurer la police d'origine** ou de **garder la police actuelle** pour créer les fichiers. Après la restauration, redémarrez la console.

Le même code existe pour PC (`tools/inplace.py`). Les tests comparent les deux, et sur une console coréenne les fichiers étaient identiques, octet par octet.

## 10. Limites

- Seule la police partagée est échangée. Un jeu qui apporte sa propre police n'en a pas besoin, et on ne peut rien faire pour un jeu qui attend des caractères qu'aucune police ne contient.
- Luma3DS n'exécute qu'un seul plugin par jeu. Si un jeu a le sien dans `luma/plugins/<title ID>/`, FontSwap ne s'y exécute pas.
- Les émulateurs n'ont pas de fenêtre sur la mémoire physique. Le plugin accède alors au bloc d'une autre façon, et les messages sur le menu HOME n'y existent pas.
- Ce qui a été testé sur une vraie console, et ce qui ne l'a pas été, est indiqué dans le [README](../../README.md#what-has-been-tested).

## Où le trouver dans le code source

| Sujet | Fichier |
|---|---|
| démarrage d'un jeu, écriture, menu HOME | `plugin/source/main.c` |
| choix de la police | `src/fontrule.c`, `src/fontrule_ex.c` |
| création des polices | `app/source/fontmake.c`, la même chose pour PC dans `tools/inplace.py` |
| fichiers de région | `app/source/main.c` |
