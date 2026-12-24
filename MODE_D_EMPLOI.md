# MS2 — Mode d'emploi

*MS2 par ANKS Labs, version 1.0.x. Synthé hybride : le moteur de Surge XT, l'oscillateur, le séquenceur, les sons et la page cockpit de MS2.*

---

## 1. En deux minutes

1. Ouvre MS2 dans Ableton (Plug-ins > VST3 > ANKS Labs > MS2) et joue quelques notes.
2. Clique sur le **nom du preset** en haut : les sons sont rangés par catégorie. **HYBRIDE** montre ce que MS2 fait de nouveau avec le moteur Surge.
3. Les flèches `<` `>` passent d'un preset à l'autre ; **VARIER** fait bouger le son (Maj + clic = plus fort).
4. Tourne les potards : on glisse vers le haut ou le bas, **Maj** pour aller finement, **double-clic** pour revenir à la valeur par défaut.
5. Pour faire bouger un potard tout seul : **glisse une pastille** de la zone MODULATION (LFO 1, ENV FILTRE, MACRO 1…) **sur le potard**.

---

## 2. L'écran

| Rangée | Contenu |
|---|---|
| En-tête | presets, VARIER, CLAVIER, page MODULATION / SEQUENCEUR, taille P / M / G, VOLUME |
| 1 | **OSC 1, OSC 2, OSC 3** (le type de chacun se choisit en haut à droite du bloc) et le **MIXEUR / FM** |
| 2 | **FILTRES / SATURATION**, **ENVELOPPES** (volume et filtre), **JEU** |
| 3 | **MODULATION** (12 LFO, sources de modulation) et **EFFETS** — ou le **SEQUENCEUR** |

Le moteur est celui de Surge XT : c'est la « scène A » de Surge qui joue. Tous ses réglages sont aussi visibles par Ableton (automation).

---

## 3. Les oscillateurs

Chaque oscillateur a un **type** (liste en haut à droite du bloc). Le bloc se réorganise selon le type choisi : il montre ses listes de choix puis ses potards, plus **OCTAVE** et **ACCORD**.

| Type | En deux mots |
|---|---|
| **MS2** | les tables d'onde de MS2 (41 tables générées + 16 tables AKWF), **MORPH** sur 3 tables, 10 déformations **WARP**, unisson |
| Classic, Modern | formes analogiques (scie, carré, triangle), sync, sous-oscillateur |
| Wavetable, Window | tables d'onde de Surge (tu peux charger les tiennes avec Surge) |
| Sine, FM2, FM3 | sinus et FM |
| S&H Noise, Alias | bruit échantillonné, sons numériques sales |
| Twist | les moteurs de synthèse du module Plaits (sauf les moteurs de modélisation physique) |

L'entrée audio et l'oscillateur String de Surge (modélisation physique) ne sont pas proposés.

### L'oscillateur MS2

- **Trois listes de tables** : table 1, table 2, table 3. **MORPH** passe de l'une à l'autre : 0 = table 1, 50 % = table 2, 100 % = table 3.
- **POSITION** balaie les formes d'onde à l'intérieur de la table.
- **WARP** (liste) choisit la déformation de phase : BEND+, BEND-, SYNC, MIRROR, ASYM, FLIP, QUANT, PWM, WOBBLE. Le potard **WARP** règle sa quantité.
- **DESACCORD** et **VOIX** : l'unisson (1 à 16 voix).
- Comme tout oscillateur de Surge, il peut être **modulé en FM** par l'oscillateur suivant (MIXEUR / FM).

---

## 4. Mixeur / FM

- **OSC 1, OSC 2, OSC 3, BRUIT** : niveaux. **COULEUR** : couleur du bruit.
- **RING 1x2, RING 2x3** : modulation en anneau entre oscillateurs.
- **FM** et la liste à côté : qui module qui (2 > 1, 3 > 2 > 1, 2 et 3 > 1) et combien.

---

## 5. Filtres et saturation

- Deux filtres. Pour chacun : **type** (plus de 30 : passe-bas 12 / 24 dB, Ladder, OB-Xd, K35, Diode, Comb, Cutoff Warp, Resonance Warp, Tri-pole…), **variante**, **CUTOFF**, **RESO**, **ENV** (quantité d'enveloppe de filtre), **CLAVIER** (suivi de note).
- La liste en haut à droite choisit le **branchement** des deux filtres (série, parallèle, stéréo, en anneau…).
- La liste en dessous choisit le **waveshaper** (plus de 40 saturations, plis, fuzz…), **DRIVE** règle sa force.
- **BALANCE** : équilibre entre les deux filtres ; **RETOUR** : réinjection (sons qui sifflent ou grondent).

---

## 6. Enveloppes et jeu

- **ENVELOPPES** : en haut le volume, en bas le filtre (ATTAQUE, DECAY, MAINTIEN, RELACHE).
- **JEU** : POLY / MONO (plusieurs modes), GLIDE, BEND (plage du pitch bend), DERIVE (instabilité analogique), VELOCITE, PAN, LARGEUR, HAUTEUR.

---

## 7. Modulation

### Brancher une source

- **Glisse une pastille sur un potard** : la modulation est branchée à 25 %. Un arc blanc autour du potard montre sa course.
- **Clic sur une pastille** : elle est « armée » (allumée). Tant qu'elle l'est, **glisser un potard règle sa quantité de modulation** au lieu de sa valeur (de −100 % à +100 %). **Double-clic** sur le potard : enlève cette modulation. Re-clic sur la pastille pour la désarmer.
- **Clic droit sur un potard** : la liste de ses modulations, avec des quantités toutes prêtes et « Supprimer ».

### Les sources

| Pastilles | Ce que c'est |
|---|---|
| LFO 1 à 6 | LFO par note (chaque note a le sien) |
| S-LFO 1 à 6 | LFO de scène (un seul pour toutes les notes) |
| ENV AMP, ENV FILTRE | les deux enveloppes |
| VELOCITE, NOTE, MOLETTE, AFTERTOUCH, ALEA, ALTERNE | jeu et hasard |
| MACRO 1 à 7 | les macros (automatisables dans Ableton) |
| SEQ MOD | la voie MOD du séquenceur |

### Régler un LFO

Choisis le LFO avec les boutons **LFO 1 … LFO 6, S1 … S6**. Tu règles : la **forme** (sinus, triangle, carré, rampe, bruit, S&H, enveloppe, step seq, **MSEG**, formule), le **déclenchement** (à chaque note, libre, au hasard), **unipolaire** ou non, **VITESSE**, **QUANTITE**, **FORME** (déformation), **PHASE**, puis son enveloppe (DELAI, ATTAQUE, TENUE, DECAY, MAINTIEN, RELACHE).

Les sons convertis depuis MS2 0.x utilisent des **MSEG** pour les anciennes courbes de la vue MOD. Dans cette version, la page cockpit ne contient pas encore d'éditeur de MSEG point par point.

---

## 8. Effets

Quatre emplacements : **INSERT 1**, **INSERT 2** (sur le son du synthé) et **GLOBAL 1**, **GLOBAL 2** (à la fin). Pour chacun : la liste du type (Delay, Reverb 1 et 2, Spring Reverb, Phaser, Flanger, Chorus, Ensemble, Rotary, Distortion, Waveshaper, Bonsai, Tape, EQ, Exciter, Frequency Shifter, Ring Mod, Resonator, Combulator, Nimbus, Treemonster, Neuron, Airwindows…) puis ses réglages.

---

## 9. Séquenceur

Bouton **SEQUENCEUR** en haut. La grille fait jusqu'à 4 mesures de 16 pas.

- **Clic** sur un pas : l'allume ou l'éteint. **Glisser vers le haut / le bas** (ou molette) : change la note. **Clic droit** : efface.
- **PLAY** lance la lecture (calée sur Ableton quand il joue, sinon sur son tempo libre). **REC** : les notes jouées s'écrivent sur le pas le plus proche.
- **1 à 4 MES** : longueur ; **1/8, 1/16, 1/32** : vitesse ; **1 à 8** : les 8 motifs ; **<< >>** : décale le motif.
- **GATE** : durée des notes ; **TEMPO** : tempo libre (quand Ableton ne joue pas).
- La voie **MOD** du séquenceur pilote la source **SEQ MOD** (macro 8).

---

## 10. Presets, VARIER, compatibilité

- **SURGE** (dans le menu des presets) : 2 383 sons de Surge XT, rangés par **famille** (BASSES, SÉQUENCES / ARPÈGES, RYTHMES, PERCUSSIONS, LEADS, NAPPES, ATMOSPHÈRES / AMBIENT, FX / TEXTURES, PLUCKS, ACCORDS, EXPÉRIMENTAL, CLAVIERS, POLYSYNTHS) puis par **auteur**. Les flèches `<` `>` continuent dans ces sons après ceux de MS2. Certains utilisent les deux scènes de Surge (deux sons superposés) : ils jouent normalement, mais le cockpit ne montre que le premier. Ils sont dans le dossier `MS2.vst3\Contents\Resources\Presets Surge` : l'application autonome les trouve si elle est posée à côté du dossier MS2.vst3, ou si le VST3 est installé.
- **MES PRESETS** (dans le menu des presets) : enregistrer le son actuel, rouvrir tes sons, ouvrir le dossier (Documents\ANKS Labs\MS2\Presets).
- Les presets que tu avais enregistrés avec MS2 0.x (fichiers `.mspreset`) apparaissent aussi dans MES PRESETS : ils sont **convertis** au chargement.
- Les **projets Ableton** faits avec MS2 0.x se rouvrent : le son est converti vers le nouveau moteur. Il ne sera pas identique au son d'origine (filtres et mixage différents) ; il est dans le même esprit.
- Les 56 sons d'usine de MS2 0.6 sont présents, convertis, et 8 sons **HYBRIDE** s'y ajoutent.

---

## 11. Licence et crédits

MS2 est un logiciel libre sous licence **GPL-3.0**. Son moteur est celui de **Surge XT**, créé par Claes Johanson (Vember Audio) et développé par la Surge Synth Team (https://github.com/surge-synthesizer/surge), avec les bibliothèques sst-filters, sst-waveshapers, sst-effects, Mutable Instruments (Plaits, Clouds), Airwindows et d'autres listées dans le dépôt de Surge. Les tables AKWF (Adventure Kid Waveforms) sont sous licence CC0.
