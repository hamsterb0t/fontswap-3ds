# FontSwap pour Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · **Français** · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Une 3DS n'affiche correctement que les caractères de sa propre région. Par exemple, un jeu coréen sur une console américaine peut afficher des carrés vides à la place du texte. FontSwap charge la bonne police quand vous lancez un jeu, puis remet celle de la console quand vous le quittez.

- Fonctionne automatiquement avec chaque jeu
- Détecte la région de chaque jeu : il n'y a rien à régler
- Ne change la police que dans la mémoire vive. Rien n'est écrit dans la mémoire interne de la console (NAND), et un redémarrage remet tout en place
- Les fichiers de police sont créés sur votre console à partir des polices qu'elle contient déjà

## 1. Ce qu'il vous faut

- Une console avec **Luma3DS 13 ou plus récent** (custom firmware). Si vous ne l'avez pas encore, suivez d'abord [3ds.hacks.guide](https://3ds.hacks.guide/)
- Environ 20 Mo libres sur la carte SD

## 2. Copier les fichiers

1. Téléchargez `fontswap-3ds-v1.3.zip` depuis la page Releases et décompressez-le.
2. Éteignez la console et insérez la carte SD dans votre PC.
3. Si `luma/plugins/default.3gx` existe déjà sur la carte SD, renommez-le d'abord. Un seul plugin de ce type peut être utilisé à la fois.
4. Copiez les dossiers `luma` et `3ds` du zip à la racine de la carte SD. Si on vous le demande, fusionnez les dossiers.
5. Remettez la carte SD dans la console. **Maintenez SELECT** enfoncé en allumant la console.
6. Dans le menu Luma3DS, activez **Enable game patching**, puis appuyez sur START pour enregistrer.

## 3. Activer le chargeur de plugins

1. Appuyez en même temps sur **L + Bas sur la croix directionnelle + SELECT**. Le menu Rosalina s'ouvre.
2. Réglez **Plugin Loader** sur **[Enabled]**.
3. Si votre version de Luma3DS propose l'option **Save settings**, choisissez-la pour conserver ce réglage après un redémarrage.
4. Appuyez sur B pour quitter le menu.

## 4. Créer les fichiers de police (une seule fois)

Les polices appartiennent à Nintendo : elles ne sont donc pas incluses dans le téléchargement. L'application crée les fichiers à partir des polices de votre console. Aucun PC n'est nécessaire.

1. Ouvrez le Homebrew Launcher et lancez **FontSwap**.
2. FontSwap crée lui-même les fichiers de police. Attendez le message **Fichiers de police créés**. N'éteignez pas la console. S'il manque une police sur la console, l'application propose de l'installer : touchez **Installer**.
3. Si le bouton **Créer les fichiers de région** est affiché, touchez-le aussi. Les jeux d'autres régions ont besoin de ces petits fichiers pour démarrer correctement.
4. Quand l'écran du haut affiche **Tout est prêt. Rien d'autre à régler.**, appuyez sur START pour quitter.

![Créer les fichiers de police](../images/make-fr.png) ![Tout est prêt. Rien d'autre à régler.](../images/ready-fr.png)

## 5. Jouer

Lancez un jeu, c'est tout. Après avoir installé de nouveaux jeux d'autres régions, ouvrez une nouvelle fois FontSwap et touchez **Créer les fichiers de région** s'il est affiché.

- **Automatique (recommandé)** : chaque jeu reçoit les caractères de sa propre région
- **Police unifiée (toujours la même)** : une seule police coréenne et japonaise, en permanence. Certains caractères japonais rares peuvent manquer. Pas encore testé sur une vraie console, et utilisable uniquement sur les consoles japonaises, américaines et européennes

## 6. Désactiver ou supprimer

Réglez Plugin Loader sur [Disabled] dans le menu Rosalina, ou supprimez `luma/plugins/default.3gx`, puis redémarrez la console. Vous pouvez aussi supprimer le dossier `3ds/fontswap`.

## 7. En cas de problème

**Le texte du jeu ne s'affiche toujours pas**  
Vérifiez que Plugin Loader est sur [Enabled] et que FontSwap affiche « Tout est prêt. Rien d'autre à régler. ».

**Un jeu se bloque au démarrage**  
Ouvrez FontSwap et touchez Créer les fichiers de région. Si le jeu se bloque encore, réglez Plugin Loader sur [Disabled] pour ce jeu. Vérifiez aussi que l'option Enable game patching est activée (maintenez SELECT enfoncé en allumant la console).

**« Outdated plugin loader » s'affiche**  
Mettez Luma3DS à jour vers la dernière version.

**La création des fichiers de police échoue**  
Vérifiez que la carte SD dispose d'assez d'espace libre et n'est pas protégée en écriture, puis réessayez. Si une police nécessaire manque sur la console, l'application demande d'abord votre accord, puis installe celle d'origine depuis le serveur de mise à jour de Nintendo (Wi-Fi requis). C'est le seul cas où elle écrit dans la mémoire de la console. Une police déjà présente n'est remplacée que si vous le choisissez : quand la police coréenne de la console n'est pas celle d'origine (par exemple une police coréenne et japonaise combinée), l'application propose de **restaurer la police d'origine** ou de **garder la police actuelle** pour créer les fichiers. Après la restauration, redémarrez la console.

**Certains menus affichent de mauvais caractères**  
Redémarrez la console. La police d'origine est alors rechargée.

## 8. Consoles testées

Les essais sur de vraies consoles ont été faits uniquement avec :

| Console | Version du système | Luma3DS | Ce qui a été testé |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | Jeux coréens et américains en mode automatique. |
| Ancienne 3DS (Corée) | 11.16.0-42K | 13.5 | Création des fichiers de police avec le bouton de l'application (sur cette console seulement). Aucun jeu n'y a été essayé |
| New 3DS XL (Europe) | 11.17.0-50E | 13.5 | le bouton Créer les fichiers de police fonctionne (retour d'un utilisateur) |

Les essais des deux premières lignes ont été faits avec la version 1.0. La version 1.1 modifie la création des fichiers de police et ce que l'écran affiche en cas d'échec ; cela n'a été essayé que dans un émulateur. La réparation automatique ajoutée dans la version 1.2 n'a été testée que sur PC, pas sur une console.

**Rien d'autre n'a été testé sur une vraie console.** Les autres régions, modèles et versions ont au mieux été essayés dans un émulateur ou par simulation. Faites d'abord une sauvegarde de la carte SD, et ouvrez une issue pour nous dire comment cela s'est passé.
