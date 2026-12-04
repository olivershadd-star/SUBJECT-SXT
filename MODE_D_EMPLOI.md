# MS0 — Mode d'emploi

*MS0 par ANKS Labs, version 0.3.x. Tout tient sur une seule page. Ce document suit l'écran de haut en bas, puis détaille la modulation et les LFO.*

---

## 1. En deux minutes

1. Ouvre MS0 (application autonome ou plugin dans Ableton).
2. Clique sur le nom du preset en haut (ou sur `<` `>`) pour choisir un son. Les presets sont rangés par catégorie.
3. Joue : clavier MIDI, ou bouton **CLAVIER** en haut pour afficher les touches à l'écran (souris, ou touches d'ordinateur `A Z E R T…` / `Q S D F G…`).
4. Tourne un potard : tout est en direct. Le son change tout de suite.
5. Pour faire bouger un réglage tout seul : **glisse une pastille de la zone MODULATEURS sur un potard** (voir §9).

---

## 2. L'écran d'un coup d'œil

```
┌────────────────────────────────────────────────────────────────────────────┐
│ MS0  [<] [ nom du preset ] [>]  CLAVIER   VOLUME ———   P M G   QUALITÉ     │  EN-TÊTE
├──────────────────────┬──────────────────────┬──────────────────────────────┤
│ OSCILLATEUR A        │ OSCILLATEUR B        │ MIXEUR / FM / BRUIT          │  RANGÉE 1
├──────────────────────┴───────────┬──────────┴───────────┬──────────────────┤
│ FILTRES                          │ UNISON / VOIX        │ INSERT / TIMBRE  │  RANGÉE 2
├──────────────────────────────────┴──────────────────────┴──────────────────┤
│ MODULATEURS  (pastilles + onglets    │ EFFETS / SORTIE                     │  RANGÉE 3
│ ENVELOPPES · LFO · JEU · SEQ)        │ (CHORUS · DELAY · REVERB · PHASER)  │
└──────────────────────────────────────┴─────────────────────────────────────┘
```

Le son circule ainsi : **Oscillateurs A + B + bruit + sub → Filtres → Insert (distorsion) → Effets → Sortie**.

---

## 3. En-tête

| Élément | Rôle |
|---|---|
| `<` `>` et nom du preset | Preset précédent / suivant. Clic sur le nom : menu par catégories. |
| **CLAVIER** | Affiche ou cache le clavier à l'écran (affiché d'office dans l'application autonome). |
| **VOLUME** | Volume général. |
| **P / M / G** | Taille de la fenêtre : petite, moyenne, grande (mémorisée). On peut aussi tirer le coin de la fenêtre. |
| **QUALITÉ** | ECO (léger pour le processeur), NORMAL, HAUTE (plus propre sur les aigus, la FM et la distorsion, plus gourmand). |

---

## 4. Oscillateurs A et B

Chaque oscillateur lit une **table d'onde** : une série de 32 formes d'onde qui se fondent l'une dans l'autre.

- **Bouton de table** (grand bouton avec le nom) : choisis la table. Menu par familles (BASIQUE, SPECTRE, ORGUE, VOCAL, PEIGNE, FM, PLIS, SYNC, DIGITAL, RESO, INDUS), plus les tables AKWF.
- **Menu WARP** (à droite du bouton) : déformation de l'onde. OFF, BEND+, BEND−, SYNC, MIRROR, ASYM, FLIP, QUANT, PWM, WOBBLE.
- **Dessin** : la forme d'onde en cours, avec la position choisie en surbrillance.
- **POSITION** : où l'on se trouve dans la table (de la 1re à la 32e forme). C'est le potard qui fait « bouger le timbre ».
- **WARP** : quantité de déformation du menu WARP.
- **OCTAVE**, **ACCORD** (en centièmes de demi-ton, ±100) : hauteur.
- **NIVEAU** : volume de l'oscillateur. **B est à zéro au départ** : monte NIVEAU pour l'entendre.

---

## 5. Mixeur / FM / Bruit

Deux rangées de potards, plus trois menus (type de bruit, mode FM, mode de phase).

**Rangée du haut**
- **BRUIT** (niveau), **TON** (brillance), **DECAY** (durée) : bruit ajouté au son. Types : BLANC, ROSE, SALE, IMPULSIONS, GRAIN.
- **SUB** : une octave sous le son, pour le poids.
- **CORDE** + **DUREE**, **RESO** + **DUREE** : ajoutent une résonance qui prolonge le son après l'attaque (niveau et durée).

**Rangée du bas**
- **FM** : B fait vibrer la phase de A (modulation de fréquence). **RATIO** règle le rapport de hauteur entre les deux, **ENV FM** fait dépendre la FM de l'enveloppe MOD. Menu FM : TABLE (le modulateur utilise la table de B) ou SINUS (le modulateur est une sinusoïde).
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

C'est le cœur de MS0. Le principe : une **source** (un LFO, une enveloppe, une macro…) pousse un potard de haut en bas, tout le temps.

### Comment faire

1. Dans la zone MODULATEURS, repère les **pastilles** colorées (LFO 1, ENV MOD, MACRO 1…).
2. **Glisse une pastille sur un potard** et lâche. Le potard reçoit un **arc blanc** : il est modulé, à **+50 %** au départ.
3. **Clic droit sur le potard** : le menu montre les sources branchées. Choisis une source pour fixer sa quantité (−100 % à +100 %, un négatif inverse l'effet) ou **Retirer**. « Ajouter une source » permet d'en brancher une autre sans glisser.
4. Relâcher la même pastille sur le même potard remet sa quantité à +50 %.

À savoir :
- On peut brancher **plusieurs sources sur un même potard**. Leurs effets s'additionnent.
- Il y a **12 branchements au maximum** pour tout le synthé. Quand c'est plein, un nouveau glissé ne fait rien et ne prévient pas : retire-en un (clic droit › Retirer).
- L'arc blanc indique seulement « ce potard est modulé » et dans quel sens. Son dessin est indicatif : avec un LFO, le potard bouge des deux côtés de sa position.
- La modulation s'ajoute au réglage du potard. Le potard reste le « centre » autour duquel ça bouge.

### Les 20 potards qui acceptent un glissé

| Zone | Potards |
|---|---|
| Oscillateurs | POSITION A, WARP A, NIVEAU A, POSITION B, WARP B, NIVEAU B |
| Mixeur | BRUIT, FM, RING |
| Filtres | COUPURE, RESO, DRIVE, ENV, COUPURE 2, VOYELLE |
| Unison / Insert | DESACCORD, QUANTITE (distorsion) |
| Modulateurs | QTE MOD (onglet ENVELOPPES), VITESSE du LFO 1, VITESSE du LFO 2 |

Les autres potards (hauteur, volume, effets…) ne se modulent pas par glissé dans cette version.

### Les sources (les pastilles)

| Pastille | Ce que c'est | Bouge… |
|---|---|---|
| **LFO 1, 2, 3, 4** | Quatre oscillateurs lents (§10) | des deux côtés (−1 à +1) |
| **ENV MOD** | Enveloppe de l'onglet ENVELOPPES (MOD) | de 0 à 1 à chaque note |
| **ENV FILTRE** | Enveloppe FILTRE | de 0 à 1 à chaque note |
| **ENV PITCH** | La chute de hauteur du MIXEUR | de 0 à 1, très rapide |
| **DESSIN** | LFO « dessiné » en escalier | voir « limites » en fin de document |
| **ALEA** | Une valeur au hasard tirée à chaque nouvelle note | des deux côtés, fixe pendant la note |
| **MACRO 1 à 4** | Quatre potards à tourner à la main (onglet JEU) | de 0 à 1 |
| **VELOCITE** | La force avec laquelle tu appuies | de 0 à 1 |
| **NOTE** | La hauteur de la note jouée | do du milieu (note MIDI 60, C3 dans Ableton) = 0 ; ±3 octaves = ±1 |
| **MOLETTE** | Molette de modulation du clavier MIDI | de 0 à 1 |
| **AFTERTOUCH** | Pression sur la touche, si ton clavier la gère | de 0 à 1 |
| **SEQ** | La voie **MOD** du séquenceur | de 0 à 1 |

### Ce que fait « 100 % » selon la cible

Une source à pleine course (100 %) déplace la cible de :

| Cible | Effet à 100 % |
|---|---|
| POSITION A / B, WARP, NIVEAU, FM, RING, BRUIT, QUANTITE, DRIVE, VOYELLE | toute la course du potard |
| COUPURE et COUPURE 2 | ±5 octaves |
| RESO | ±4 sur l'échelle de résonance |
| DESACCORD | ±50 centièmes de demi-ton |
| VITESSE d'un LFO | ×8 (ou ÷8 si négatif) |

Un LFO à 50 % fait donc bouger la coupure de ±2,5 octaves autour du réglage du potard.

---

## 10. Les LFO en détail

Un LFO (oscillateur basse fréquence) est un mouvement qui se répète : monter, descendre, monter, descendre. Seul, il ne fait aucun bruit. Il faut le **brancher** sur un potard (§9) pour qu'il serve.

MS0 en a **quatre**. Ils se règlent dans l'onglet **LFO** de la zone MODULATEURS.

### Où est quoi

L'onglet LFO montre **quatre colonnes identiques, de gauche à droite : LFO 1, LFO 2, LFO 3, LFO 4.** (L'écran n'écrit pas leur numéro : c'est l'ordre.) Chaque colonne a :

| Réglage | Rôle |
|---|---|
| **Menu du haut : la forme** | Sinus, Triangle, Saw, Carré, Saw bas, Hasard pas, Hasard lisse |
| **Menu du bas : la synchro** | LIBRE, ou une durée musicale (4 MES, 2 MES, 1 MES, 1/2, 1/4, 1/8, 1/16, 1/32) |
| **VITESSE** | Vitesse en hertz (0,05 à 20 cycles par seconde). **Ne sert que si la synchro est sur LIBRE.** |

La colonne de **LFO 1** a deux potards en plus : **INTENSITE** et **MONTEE** (voir plus bas).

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

### INTENSITE et MONTEE (colonne LFO 1)

- **INTENSITE** : c'est un **branchement déjà fait**, indépendant du glissé. Il envoie **LFO 1 sur POSITION de l'oscillateur A**, de 0 à 100 %. Il est réglé à **20 %** dans le réglage initial (chaque preset a le sien), donc LFO 1 fait déjà bouger le timbre de A avant que tu aies glissé quoi que ce soit. Tu veux un LFO 1 « neutre » avant de le brancher ailleurs ? Mets INTENSITE à zéro.
- **MONTEE** (0 à 6 secondes) : à chaque note, **les quatre LFO** démarrent à zéro et montent progressivement à pleine force sur cette durée. À zéro : pas de montée. Ce potard est dans la colonne LFO 1 mais agit sur LFO 1, 2, 3 et 4.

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

- **Pas de titre « LFO 1 / 2 / 3 / 4 » dans l'onglet LFO** : on les distingue par l'ordre gauche → droite.
- **DESSIN** : la pastille existe, mais il n'y a pas encore d'écran pour dessiner la courbe. Elle joue pour l'instant son réglage de départ : un escalier descendant de 16 pas, à 1 Hz.
- **Hauteur, volume, durée des enveloppes** : ces cibles existent dans le moteur (un preset peut les utiliser) mais aucun potard ne les accepte par glissé. Donc **pas de vibrato ni de trémolo par glissé** pour l'instant.
- **Courbe de la modulation** : le moteur sait faire des courbes (douce, en escalier…) mais le menu clic droit n'offre que la quantité.
- **MES FICHIERS** (tes propres .wav comme tables d'onde) : deux emplacements existent, le chargement n'est pas encore branché dans cette interface.
- **VITESSE de LFO 3 et 4** : non modulable.
- **12 branchements au maximum**, sans message quand c'est plein.
