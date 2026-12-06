# MS2 — Mode d'emploi

*MS2 par ANKS Labs, version 0.6.x. Tout tient sur une seule page. Ce document suit l'écran de haut en bas, puis détaille la modulation et les LFO.*

---

## 1. En deux minutes

1. Ouvre MS2 (application autonome ou plugin dans Ableton).
2. Clique sur le nom du preset en haut (ou sur `<` `>`) pour choisir un son. Les presets sont rangés par catégorie.
3. Joue : clavier MIDI, ou bouton **CLAVIER** en haut pour afficher les touches à l'écran (souris, ou touches d'ordinateur `A Z E R T…` / `Q S D F G…`).
4. Tourne un potard : tout est en direct. Le son change tout de suite.
5. Pour faire bouger un réglage tout seul : **glisse une pastille de la zone MODULATEURS sur un potard** (voir §9).

---

## 2. L'écran d'un coup d'œil

```
┌────────────────────────────────────────────────────────────────────────────┐
│ MS2  [<] [ nom du preset ] [>]  CLAVIER   VOLUME ———   P M G   QUALITÉ     │  EN-TÊTE
├─────────────┬─────────────┬─────────────┬──────────────────────────────────┤
│ OSC A       │ OSC B       │ OSC C       │ MIXEUR / FM / BRUIT              │  RANGÉE 1
├─────────────┴─────────────┴──────┬──────┴───────────────┬──────────────────┤
│ FILTRES                          │ UNISON / VOIX        │ INSERT / TIMBRE  │  RANGÉE 2
├──────────────────────────────────┴───┬──────────────────┴──────────────────┤
│ MODULATEURS  (pastilles + 6 onglets) │ EFFETS / SORTIE                     │  RANGÉE 3
│ ENVELOPPES·LFO·JEU·SEQ·ROUTES·DESSIN │ (CHORUS · DELAY · REVERB · PHASER)  │
└──────────────────────────────────────┴─────────────────────────────────────┘
```

Le son circule ainsi : **Oscillateurs A + B + C + bruit + sub → Filtres → Insert (distorsion) → Effets → Sortie**.

---

## 3. En-tête

| Élément | Rôle |
|---|---|
| `<` `>` et nom du preset | Preset précédent / suivant. Clic sur le nom : menu par catégories, et **MES PRESETS** : tes sons enregistrés, **Enregistrer le son actuel…** et **Ouvrir le dossier des presets**. Le nom affiché est celui du son réellement chargé, y compris quand tu rouvres un projet Ableton. |
| **VARIER** | Fait varier le son en cours, de façon musicale : **clic** = doucement, **Maj + clic** = fortement. Les modules de la vue MOD varient aussi (et parfois, un LFO ou une COURBE de A se branche tout seul). Si le résultat te plaît, enregistre-le (MES PRESETS). |
| **CLAVIER** | Affiche ou cache le clavier à l'écran (affiché d'office dans l'application autonome). |
| **VOLUME** | Volume général. |
| **P / M / G** | Taille de la fenêtre : petite, moyenne, grande (mémorisée). On peut aussi tirer le coin de la fenêtre. La fenêtre est plus large depuis la 0.5 (1560 × 780 en grande) pour loger l'oscillateur C ; si ton écran est petit, reste en P ou M. |
| **QUALITÉ** | ECO (léger pour le processeur), NORMAL, HAUTE (plus propre sur les aigus, la FM et la distorsion, plus gourmand). |

---

## 4. Oscillateurs A, B et C

Chaque oscillateur lit une **table d'onde** : une série de 32 formes d'onde qui se fondent l'une dans l'autre. Et chacun peut en lire **trois à la fois**, que le potard **MORPH** balaie (voir plus bas).

Au départ, seul **A** sonne. **B et C sont à zéro** : monte leur NIVEAU pour les entendre. C s'ajoute simplement au mélange ; FM, RING et AM restent entre B et A (§5).

- **Trois boutons de table, numérotés 1, 2 et 3** : choisis une table pour chacun. Menu par familles (BASIQUE, SPECTRE, ORGUE, VOCAL, PEIGNE, FM, PLIS, SYNC, DIGITAL, RESO, INDUS), plus les tables AKWF, plus **MES FICHIERS** pour tes propres .wav (voir plus bas).
- **Menu WARP** (sous les boutons de table) : déformation de l'onde. OFF, BEND+, BEND−, SYNC, MIRROR, ASYM, FLIP, QUANT, PWM, WOBBLE.
- **Dessin** : la forme d'onde en cours, avec la position choisie en surbrillance. Les trois repères **1 2 3** en haut à droite s'allument selon la table qui sonne.
- **POSITION** : où l'on se trouve dans la table (de la 1re à la 32e forme). C'est le potard qui fait « bouger le timbre ».
- **MORPH** : balaie les **trois tables** de l'oscillateur. **0 % = table 1**, **50 % = table 2**, **100 % = table 3** ; entre les deux, les tables se fondent l'une dans l'autre. C'est le potard « de table en table », sans menu à ouvrir. POSITION continue de faire bouger le timbre **à l'intérieur** des tables.
- **WARP** : quantité de déformation du menu WARP.
- **OCTAVE**, **ACCORD** (en centièmes de demi-ton, ±100) : hauteur.
- **NIVEAU** : volume de l'oscillateur.

**MORPH, en pratique**
1. Choisis trois tables dans les boutons 1, 2, 3 d'un oscillateur (par exemple une basique, une vocale, une industrielle).
2. Tourne MORPH de 0 à 100 % en jouant : le son passe de l'une à l'autre.
3. Pour que ça bouge tout seul, **glisse une pastille (LFO 1, ENV MOD, MACRO 1…) sur le potard MORPH**.

Si MORPH reste à 0, les boutons 2 et 3 ne servent à rien et le son est exactement celui d'avant. Les presets d'usine sont tous réglés ainsi : ils sonnent comme avant l'arrivée de C.

### Charger tes propres tables (MES FICHIERS)

Deux emplacements, **FICHIER 1** et **FICHIER 2**, reçoivent tes propres fichiers audio.

**Deux façons de charger**
1. Clique sur un des boutons de table (1, 2 ou 3) d'un oscillateur › **MES FICHIERS** › « Charger un fichier… dans l'emplacement 1 (ou 2) ». Choisis ton fichier : la table se sélectionne toute seule sur ce bouton.
2. Ou **glisse le fichier depuis ton explorateur sur OSC A** (il va dans FICHIER 1, bouton 1 de A) **ou sur OSC B ou OSC C** (il va dans FICHIER 2, bouton 1 de B ou de C).

Un même fichier peut servir sur plusieurs boutons : il suffit de le choisir dans « MES FICHIERS » sur chacun.

Ensuite, le nom de ton fichier apparaît sur le bouton de table et dans le menu MES FICHIERS (« FICHIER 1 : mon_fichier »). Un emplacement vide est grisé dans la liste.

**Quels fichiers**
- Formats : .wav, .aif, .aiff, .flac. Les fichiers stéréo sont mélangés en mono.
- Le cas courant : un fichier fait de **formes d'onde de 2048 échantillons mises bout à bout** (le format des tables de Serum). POSITION parcourt alors ces formes. MS2 cherche d'abord 2048 échantillons par forme, puis 1024, 4096, 512, 8192 et 256. Au-delà de 64 formes, MS2 en garde 64 réparties sur la longueur.
- Un fichier court (jusqu'à 16 384 échantillons) qui ne tombe pas sur ces longueurs est lu comme **une seule forme d'onde** (un seul cycle).
- Un fichier plus long qui n'est pas un multiple de ces tailles est refusé, avec un message qui l'explique. Maximum : 4 millions d'échantillons.

Le **chemin du fichier est mémorisé** avec le preset ou le projet Ableton : si tu déplaces ou supprimes le fichier, MS2 garde ce qui est déjà chargé mais ne pourra plus le recharger à l'ouverture suivante.

### La vue MOD : un LFO et une courbe pour chaque oscillateur

Dans le titre de chaque oscillateur, deux boutons : **SON** (la vue normale : tables, WARP, potards) et **MOD**. En vue **MOD**, le bloc affiche la modulation **propre à cet oscillateur**. Elle ne prend aucun des 12 branchements de la matrice. Quand un module est branché, le bouton devient **MOD \***, et les potards qu'il fait bouger reçoivent l'arc blanc habituel.

Chaque oscillateur a deux modules, et chaque module a **deux cibles**, chacune avec sa propre quantité :

| Cible | Ce qui bouge | À 100 % |
|---|---|---|
| **POSITION** | la position dans la table | toute la course |
| **MORPH** | le passage table 1 → 2 → 3 | toute la course |
| **WARP** | la quantité de déformation | toute la course |
| **NIVEAU** | le volume de l'oscillateur | de 0 à plein |
| **HAUTEUR** | la hauteur de cet oscillateur seulement | ±12 demi-tons (1 % ≈ 1/8 de demi-ton : pour un vibrato, reste sous 5 %) |

Les quantités vont de −100 % à +100 %. En négatif, la modulation part dans l'autre sens. Glisse la barre **QTE** de gauche à droite ; double-clic = remet à zéro. Quand tu choisis une cible, la quantité passe d'office à 50 % pour que tu l'entendes tout de suite.

**Le LFO** (rangée du haut)
- **FORME** : les 7 formes des LFO de l'onglet LFO (sinus, triangle, scie, carré, scie descendante, hasard par pas, hasard lissé).
- **SYNC** : LIBRE (la barre **VITESSE** règle les Hz) ou calé sur le tempo (4 mesures à 1/32).
- Il bouge des deux côtés (−1 à +1) : avec 50 % sur MORPH réglé à 50 %, MORPH oscille entre 25 % et 75 %.

**La COURBE** (rangée du bas) : une automation que tu dessines, rejouée à chaque note.
- **Clic dans le cadre** : ajoute un point (16 au maximum).
- **Glisser un point** : le déplace. Le premier point reste au début, le dernier à la fin.
- **Double-clic sur un point** : l'enlève.
- **La petite poignée ronde au milieu de chaque segment** : tire-la vers le haut ou le bas pour **courber** le segment (attaque rapide, chute douce…). Double-clic dessus : le segment redevient droit.
- **Maj enfoncé** en glissant : les points s'aimantent sur la grille (16 cases en largeur).
- **Clic droit** : des formes toutes prêtes (rampes, triangle, chute, marches, pompe en 4 coups, hasard…), et **Copier cette courbe**, **Coller**, **Copier vers la courbe A / B / C**.
- **DUREE** : la durée d'un passage, calée sur le tempo (de 4 mesures à 1/32), ou **LIBRE** : la barre DUREE règle alors les secondes.
- **MODE** : **BOUCLE** (recommence sans fin), **UNE FOIS** (joue une fois au début de la note puis reste sur le dernier point : une enveloppe à ta forme), **ALLER-RETOUR** (avance puis revient), **SUR LA MESURE** (la courbe suit la position du morceau dans Ableton au lieu de repartir à chaque note : une pompe en 1 MES tombe toujours sur les temps, quelle que soit la note jouée ; quand Ableton est à l'arrêt, une horloge interne prend le relais).
- La courbe va de 0 (en bas) à 1 (en haut) : elle **ajoute** à la valeur du potard, elle ne la remplace pas. Avec une quantité négative, elle retranche.
- Le point blanc qui parcourt la courbe montre la vitesse. Chaque note, elle, repart du début de la courbe.

Les courbes sont enregistrées avec le preset et avec ton projet Ableton. Les points eux-mêmes ne s'automatisent pas dans Ableton, mais tout le reste oui : vitesse, durée, cibles et quantités.

**Aller plus loin** : les six modules existent aussi en pastilles (**LFO A, B, C** et **COURBE A, B, C**) dans la zone MODULATEURS. Tu peux donc envoyer la courbe de A sur la coupure du filtre, par exemple, comme n'importe quelle source.

Pour entendre tout ça, ouvre les presets de la catégorie **MOUVANT**.

---

## 5. Mixeur / FM / Bruit

Deux rangées de potards, plus trois menus (type de bruit, mode FM, mode de phase).

**Rangée du haut**
- **BRUIT** (niveau), **TON** (brillance), **DECAY** (durée) : bruit ajouté au son. Types : BLANC, ROSE, SALE, IMPULSIONS, GRAIN.
- **SUB** : une octave sous le son, pour le poids.
- **CORDE** + **DUREE**, **RESO** + **DUREE** : ajoutent une résonance qui prolonge le son après l'attaque (niveau et durée).

**Rangée du bas**
- **FM** : B fait vibrer la phase de A (modulation de fréquence ; l'oscillateur C n'y participe pas). **RATIO** règle le rapport de hauteur entre les deux, **ENV FM** fait dépendre la FM de l'enveloppe MOD. Menu FM : TABLE (le modulateur utilise la table de B, MORPH de B compris) ou SINUS (le modulateur est une sinusoïde).
- **RING** : multiplication A × B (sons métalliques). **AM** : modulation d'amplitude de A par B.
- **ENV PITCH** + **DUREE** : la hauteur démarre plus haut (ou plus bas) puis retombe vite. Pour les kicks et les « pew ».
- **PHASE** : phase de départ. Menu de phase : ALEATOIRE (chaque note est un peu différente), FIXE (toujours pareil), LIBRE.

---

## 6. Filtres

**Filtre 1** (toujours actif)
- Menu de type : LP 12, LP 24 (passe-bas), HP (passe-haut), BP (passe-bande), NOTCH, COMB (peigne), ECHELLE, DIODE, SALE LP / BP / HP, CASCADE.
- **COUPURE** : fréquence du filtre. **RESO** : résonance. **DRIVE** : saturation dans le filtre.
- **ENV** : de combien l'enveloppe FILTRE ouvre ou ferme le filtre (négatif = inverse). **CLAVIER** : le filtre suit la note jouée.

**Filtre 2** (à régler à droite)
- Menu de type : OFF (éteint), LP 12, HP, BP, NOTCH, FORMANTS (voyelles). Menu de mode : SERIE (après le filtre 1) ou PARALLELE.
- **COUPURE 2**, **RESO 2**, **MIX 2**, **VOYELLE** (utile en mode FORMANTS).

La petite courbe affiche la forme du filtre 1.

---

## 7. Unison / Voix

- **Menu de mode** : comment les voix d'unison sont réparties (LINEAIRE, EXPO, SUPER, OCTAVES, QUINTES, MINEUR, MAJEUR, CLUSTER).
- **VOIX** : nombre de voix empilées par note (1 à 7). **DESACCORD** : écart entre elles. **STEREO** : étalement gauche/droite. **BLEND** : niveau des voix latérales par rapport à la voix centrale.
- **MONO** : une seule note à la fois. **GLIDE** : glissé de hauteur entre deux notes.

---

## 8. Insert / Timbre

- **Menu de type** : SOFT, HARD, FOLD, CRUSH, ASYM (types de distorsion).
- **QUANTITE** : force de la distorsion. **MIX** : dosage avec le son d'origine.
- **TIMBRE** : quantité d'un timbre qui évolue pendant la note : le son démarre brillant puis s'assombrit. **DUREE** : temps que ça prend. **FIN** : la brillance où il se stabilise, en octaves au-dessus de la note jouée.

---

## 9. Modulation : faire bouger les potards tout seuls

C'est le cœur de MS2. Le principe : une **source** (un LFO, une enveloppe, une macro…) pousse un potard de haut en bas, tout le temps.

### Comment faire

1. Dans la zone MODULATEURS, repère les **pastilles** colorées (LFO 1, ENV MOD, MACRO 1…).
2. **Glisse une pastille sur un potard** et lâche. Le potard reçoit un **arc blanc** : il est modulé, à **+50 %** au départ.
3. **Clic droit sur le potard** : le menu montre les sources branchées. Choisis une source pour fixer sa quantité (−100 % à +100 %, un négatif inverse l'effet) ou **Retirer**. « Ajouter une source » permet d'en brancher une autre sans glisser.
4. Relâcher la même pastille sur le même potard remet sa quantité à +50 %.
5. Pour **voir et régler tous les branchements d'un coup**, ouvre l'onglet **ROUTES** (§11).

À savoir :
- On peut brancher **plusieurs sources sur un même potard**. Leurs effets s'additionnent.
- Il y a **12 branchements au maximum** pour tout le synthé. L'onglet affiche le compte (« ROUTES 5/12 »). Quand c'est plein, un nouveau glissé ne branche rien et un message rouge s'affiche en haut de la zone MODULATEURS : retire-en un (bouton **x** de l'onglet ROUTES, ou clic droit › Retirer).
- L'arc blanc indique seulement « ce potard est modulé » et dans quel sens. Son dessin est indicatif : avec un LFO, le potard bouge des deux côtés de sa position.
- La modulation s'ajoute au réglage du potard. Le potard reste le « centre » autour duquel ça bouge.

### Les 26 potards qui acceptent un glissé

| Zone | Potards |
|---|---|
| Oscillateurs | POSITION, MORPH, WARP et NIVEAU de A, B et C (POSITION de A, B, C ; MORPH A, B, C ; WARP A, B, C ; NIVEAU A, B, C) |
| Mixeur | BRUIT, FM, RING |
| Filtres | COUPURE, RESO, DRIVE, ENV, COUPURE 2, VOYELLE |
| Unison / Insert | DESACCORD, QUANTITE (distorsion) |
| Modulateurs | QTE MOD (onglet ENVELOPPES), VITESSE du LFO 1, VITESSE du LFO 2 |

Les autres réglages (hauteur, volume, effets…) ne reçoivent pas de glissé. Pour la **hauteur** (vibrato) et le **volume** (trémolo), passe par l'onglet **ROUTES** : la cible peut y être n'importe quel réglage du moteur.

### Les sources (les pastilles)

| Pastille | Ce que c'est | Bouge… |
|---|---|---|
| **LFO 1, 2, 3, 4** | Quatre oscillateurs lents (§10) | des deux côtés (−1 à +1) |
| **ENV MOD** | Enveloppe de l'onglet ENVELOPPES (MOD) | de 0 à 1 à chaque note |
| **ENV FILTRE** | Enveloppe FILTRE | de 0 à 1 à chaque note |
| **ENV PITCH** | La chute de hauteur du MIXEUR | de 0 à 1, très rapide |
| **DESSIN** | Une courbe en escalier que tu dessines (onglet DESSIN) | des deux côtés (−1 à +1) |
| **ALEA** | Une valeur au hasard tirée à chaque nouvelle note | des deux côtés, fixe pendant la note |
| **MACRO 1 à 4** | Quatre potards à tourner à la main (onglet JEU) | de 0 à 1 |
| **VELOCITE** | La force avec laquelle tu appuies | de 0 à 1 |
| **NOTE** | La hauteur de la note jouée | do du milieu (note MIDI 60, C3 dans Ableton) = 0 ; ±3 octaves = ±1 |
| **MOLETTE** | Molette de modulation du clavier MIDI | de 0 à 1 |
| **AFTERTOUCH** | Pression sur la touche, si ton clavier la gère | de 0 à 1 |
| **SEQ** | La voie **MOD** du séquenceur | de 0 à 1 |
| **LFO A, B, C** | Le LFO de la vue MOD de chaque oscillateur (§4) | des deux côtés (−1 à +1) |
| **COURBE A, B, C** | La courbe de la vue MOD de chaque oscillateur (§4) | de 0 à 1, selon ta courbe |

### Ce que fait « 100 % » selon la cible

Une source à pleine course (100 %) déplace la cible de :

| Cible | Effet à 100 % |
|---|---|
| POSITION, MORPH, WARP, NIVEAU (A, B, C), FM, RING, BRUIT, QUANTITE, DRIVE, VOYELLE | toute la course du potard |
| COUPURE et COUPURE 2 | ±5 octaves |
| RESO | ±4 sur l'échelle de résonance |
| DESACCORD | ±50 centièmes de demi-ton |
| VITESSE d'un LFO | ×8 (ou ÷8 si négatif) |
| PITCH HAUTEUR (onglet ROUTES) | ±12 demi-tons (3 % = ±0,36 demi-ton) |
| AMP VOLUME (onglet ROUTES) | ±100 % du volume (50 % = le volume oscille entre ½ et 1,5 fois) |

Un LFO à 50 % fait donc bouger la coupure de ±2,5 octaves autour du réglage du potard.

---

## 10. Les LFO en détail

Un LFO (oscillateur basse fréquence) est un mouvement qui se répète : monter, descendre, monter, descendre. Seul, il ne fait aucun bruit. Il faut le **brancher** sur un potard (§9) pour qu'il serve.

MS2 en a **quatre**. Ils se règlent dans l'onglet **LFO** de la zone MODULATEURS.

### Où est quoi

L'onglet LFO montre **quatre colonnes titrées LFO 1, LFO 2, LFO 3, LFO 4**, puis un bloc **COMMUN** à droite. Chaque colonne a :

| Réglage | Rôle |
|---|---|
| **Menu du haut : la forme** | Sinus, Triangle, Saw, Carré, Saw bas, Hasard pas, Hasard lisse |
| **Menu du bas : la synchro** | LIBRE, ou une durée musicale (4 MES, 2 MES, 1 MES, 1/2, 1/4, 1/8, 1/16, 1/32) |
| **Dessin** | La forme choisie, sur deux cycles (quatre pour les formes « Hasard »). Un **point blanc** la parcourt à la vitesse réglée. En haut à droite : la vitesse en Hz, ou la durée de synchro. |
| **VITESSE** | Vitesse en hertz (0,05 à 20 cycles par seconde). **Grisé et marqué SYNCHRO dès que la synchro n'est plus sur LIBRE** : il ne sert à rien dans ce cas. |

Le dessin est un **aperçu** : les formes « Hasard » y montrent des valeurs d'exemple, et le point ne suit pas une note en particulier (chaque note démarre son propre LFO).

Le bloc **COMMUN** contient **MONTEE** et **INTENSITE** (voir plus bas).

### Les formes

| Forme | Mouvement |
|---|---|
| **Sinus** | Va-et-vient doux. Part du milieu en montant. |
| **Triangle** | Va-et-vient régulier, en pointes. Part du bas en montant. |
| **Saw** | Monte doucement, retombe d'un coup. |
| **Saw bas** | Descend doucement, remonte d'un coup. |
| **Carré** | Saute entre haut et bas. Part en haut. |
| **Hasard pas** | Une nouvelle valeur au hasard à chaque cycle, tenue jusqu'au suivant (escalier). |
| **Hasard lisse** | Comme Hasard pas, mais la valeur glisse doucement vers la suivante. |

### LIBRE ou synchro

- **LIBRE** : la vitesse est celle du potard VITESSE, en hertz. **Chaque nouvelle note démarre son LFO à un endroit différent** du cycle : le son reste vivant, deux notes ne bougent jamais pareil.
- **Une durée musicale** (1/4, 1/8…) : un cycle dure exactement cette valeur, au **tempo** de ton morceau. Dans Ableton, c'est le tempo du projet. En application autonome, c'est le curseur **TEMPO** de l'onglet SEQ. **Chaque note repart au début du cycle** : le mouvement est le même à chaque note. Le potard VITESSE est alors sans effet.

Chaque note joue ses propres LFO : jouer un accord, c'est avoir autant de LFO que de notes.

### MONTEE et INTENSITE (bloc COMMUN)

- **INTENSITE** : c'est un **branchement déjà fait**, indépendant du glissé. Il envoie **LFO 1 sur POSITION de l'oscillateur A**, de 0 à 100 %. Il est réglé à **20 %** dans le réglage initial (chaque preset a le sien), donc LFO 1 fait déjà bouger le timbre de A avant que tu aies glissé quoi que ce soit. Tu veux un LFO 1 « neutre » avant de le brancher ailleurs ? Mets INTENSITE à zéro.
- **MONTEE** (0 à 6 secondes) : à chaque note, **les quatre LFO** démarrent à zéro et montent progressivement à pleine force sur cette durée. À zéro : pas de montée. Ce potard agit sur LFO 1, 2, 3 et 4.

Branchement semblable pour l'enveloppe : **QTE MOD** (onglet ENVELOPPES) envoie ENV MOD sur POSITION de A.

### Moduler la vitesse d'un LFO

Les potards **VITESSE de LFO 1 et LFO 2** acceptent un glissé (§9). Exemple : LFO 2 lent sur la VITESSE de LFO 1, et le premier accélère puis ralentit en boucle. (La VITESSE de LFO 3 et 4 n'est pas modulable.) La modulation agit aussi en synchro.

### Recettes

**Wobble de basse (techno, indus)**
1. Onglet LFO, colonne 1 : forme **Triangle**, synchro **1/8**. Mets **INTENSITE à 0** pour que LFO 1 ne touche que ce que tu décides.
2. Glisse la pastille **LFO 1** sur **COUPURE** (filtre). Clic droit › règle à +50 % ou plus.
3. Monte un peu **RESO**. Le filtre « parle » au rythme du morceau.

**Pas de hasard calés sur le tempo**
1. Colonne 4 : forme **Hasard pas**, synchro **1/16**.
2. Glisse **LFO 4** sur **COUPURE** à +30 %. La coupure saute à une valeur différente à chaque double-croche.

**Respiration lente du timbre**
1. Colonne 3 : forme **Sinus**, synchro **LIBRE**, **VITESSE** très bas (autour de 0,1 Hz).
2. Glisse **LFO 3** sur **POSITION B** (et monte NIVEAU de B).

**Mouvement qui s'installe**
1. Mets **MONTEE** à 2 secondes. Les LFO branchés démarrent à zéro puis prennent de la force.

**Vibrato**
1. Onglet LFO, colonne 2 : forme **Sinus**, synchro **LIBRE**, **VITESSE** vers 5 à 6 Hz.
2. Onglet **ROUTES**, une ligne libre : SOURCE **LFO 2**, CIBLE **PITCH  HAUTEUR**, QUANTITE autour de **3 %** (tu peux taper la valeur). À 100 %, la hauteur bouge de ±12 demi-tons : on reste donc dans les petites valeurs.
3. Pour un vibrato qui s'installe après l'attaque de la note, mets **MONTEE** à 0,5 ou 1 seconde (elle agit sur tous les LFO).

**Trémolo**
1. Même principe, avec la CIBLE **AMP  VOLUME** et une QUANTITE de 20 à 40 %.

**Même mouvement à chaque note**
1. Choisis une synchro (1/4, 1/8…) au lieu de LIBRE : la phase de départ ne change plus d'une note à l'autre.

---

## 11. Les autres onglets de MODULATEURS

### ENVELOPPES
Trois enveloppes, chacune avec le dessin de sa courbe et quatre potards A D S R (attaque, décroissance, niveau tenu, relâchement) :
- **VOLUME** : le volume dans le temps.
- **FILTRE** : sert de source ENV FILTRE ; son dosage se fait avec **ENV** dans FILTRES.
- **MOD** : sert de source ENV MOD ; **QTE MOD** l'envoie sur POSITION de A.

### JEU
- **MACRO 1 à 4** : des potards libres. Glisse une pastille MACRO sur plusieurs potards, puis tourne la macro : tous bougent ensemble.
- **VEL VOL** : combien la vélocité change le volume. **VEL FILTRE** : combien elle ouvre le filtre.
- **NIV CLAVIER** : le niveau monte ou descend selon la note (±6 dB par octave).
- **BEND** : portée de la molette de hauteur, en demi-tons (1 à 24).

### ROUTES (tous les branchements)
L'onglet affiche les **12 branchements possibles**, en deux colonnes de six lignes. Le nom de l'onglet donne le compte : « ROUTES 5/12 ». Chaque ligne a :
- **SOURCE** : une des pastilles (menu).
- **CIBLE** : un réglage du moteur (menu). On y trouve les 26 potards qui acceptent le glissé (dont les cibles **OSC A MORPH**, **OSC B MORPH**, **OSC C POSITION**, **OSC C MORPH**, **OSC C NIVEAU**, **OSC C WARP**), et aussi **PITCH HAUTEUR**, **AMP VOLUME**, **ENV DECAY VOLUME**, **ENV DECAY FILTRE** et **PITCH QTE ENV PITCH**.
- **QUANTITE** : de −100 % à +100 %. Glisse le curseur, ou **clique sur le nombre et tape la valeur** (ex. 3 pour 3 %).
- **x** : supprime la ligne.

Les branchements faits par glissé apparaissent ici, et inversement. Quand tu choisis une source et une cible sur une ligne vide, la quantité se met toute seule à 50 % pour que ça s'entende.

### DESSIN (la courbe que tu dessines)
C'est un cinquième LFO, dont tu dessines toi-même la forme. Sa pastille est **DESSIN**.
- **Cadre** : dessine à la souris. Chaque colonne est une marche ; le haut du cadre = +1, le milieu = 0, le bas = −1. Tire la souris pour tracer en continu. **Clic droit = remet la marche à zéro.**
- Les boutons **RAMPE, SINUS, ALEA, ESCALIER, PLAT** remplissent d'un coup la courbe de départ (ALEA tire de nouvelles valeurs à chaque clic). Retouche-la ensuite à la souris.
- **PAS** : nombre de marches utilisées, de 2 à 32.
- **LISSAGE** : 0 = escalier net, 1 = rampe continue entre les marches.
- **Menu de synchro** et **VITESSE** : comme pour les LFO (§10). VITESSE est grisé quand la synchro est active.
- Le cadre indique la durée d'un cycle et celle d'un pas (« 1 CYCLE = 1.000 s (16 pas de 62.5 ms) »). Une ligne violette le parcourt (ralentie au-delà de 8 Hz pour rester lisible).
- MONTEE ne s'applique pas à DESSIN.

### SEQ (séquenceur)
- **PLAY** : lance le séquenceur. **REC** : enregistre ce que tu joues.
- **TEMPO** (curseur, 40 à 240) : utilisé en application autonome ; dans Ableton, le tempo du projet prend la main.
- **PAS** : durée d'un pas (1/8, 1/16, 1/32). **LONGUEUR** : 1 à 4 mesures. **DUREE NOTE** : longueur des notes.
- **MOTIF 1 à 8** : huit motifs au choix.
- Boutons de voie **NOTE, VELO, DUREE, PROBA, GLISSE, MOD** : choisissent ce que la grille du bas édite.
- **Grille** : la rangée du haut allume ou éteint chaque pas. En dessous, tire vers le haut ou le bas pour régler la valeur du pas dans la voie choisie. **M1 à M4** changent de mesure affichée.
- Voies : NOTE = hauteur, VELO = force, DUREE = longueur du pas, PROBA = chance (en %) que le pas joue, GLISSE = glissé vers le pas suivant, **MOD = valeur envoyée à la source SEQ** (0 à 100 %), que tu peux brancher sur n'importe quel potard.
- **ALEA** remplit la voie au hasard. **VIDER** l'efface. `<` `>` décalent tout. **COPIE / COLLE** recopient un motif.

---

## 12. Effets et sortie

Quatre onglets d'effets, chacun avec son **MIX** (0 = effet absent) :

| Onglet | Réglages |
|---|---|
| **CHORUS** | MIX, VITESSE, PROFOND., DELAI, FEEDBACK |
| **DELAY** | MIX, TEMPS, FEEDBACK, AIGU, GRAVE ; menu de synchro (LIBRE, 1/4, 1/8, 1/8 PT, 1/16, 1/16 T, 1/2) ; mode STEREO ou PING-PONG |
| **REVERB** | MIX, TAILLE, AMORTI, PRE-DELAY, AIGU, GRAVE |
| **PHASER** | MIX, VITESSE, PROFOND., FEEDBACK, CENTRE |

**SORTIE** (en dessous) : **COMP SEUIL**, **RATIO**, **COMP MIX** (compresseur), **LARGEUR** (stéréo), **EQ** (gain de sortie, ±12 dB), **LIMITEUR** (plafond de sortie).

---

## 13. Limites actuelles de cette interface

Pour ne pas te faire chercher ce qui n'est pas encore là :

- **Hauteur et volume** : pas de glissé possible dessus, on les branche par l'onglet **ROUTES**.
- **Courbe de la modulation** : le moteur sait faire des courbes (douce, en escalier…) mais ni le clic droit ni l'onglet ROUTES ne les proposent.
- **VITESSE de LFO 3 et 4** : non modulable.
- **12 branchements au maximum** pour tout le synthé. Les LFO et COURBES de la vue MOD des oscillateurs ne les utilisent pas : ils ont leurs propres cibles.
