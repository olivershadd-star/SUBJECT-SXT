# MS2

**Synthétiseur à tables d'onde, gratuit, à trois oscillateurs.** Plugin **VST3** pour Ableton Live et **application autonome**, pour Windows 64 bits. Par **ANKS Labs**.

[![Télécharger la dernière version](https://img.shields.io/badge/T%C3%A9l%C3%A9charger-derni%C3%A8re%20version-2ea44f?style=for-the-badge)](../../releases/latest)

[Mode d'emploi](MODE_D_EMPLOI.md) · [Installer](#installer-en-3-étapes) · [Premiers pas](#premiers-pas-en-2-minutes) · [Ce qu'il y a dedans](#ce-quil-y-a-dedans) · [Historique](#historique-des-versions)

![MS2 : la page principale, avec les trois oscillateurs](docs/interface.png)

## Ce que c'est

MS2 est un synthétiseur à tables d'onde pensé pour l'électro, la techno et l'industriel : basses, textures, nappes, sons robotiques ou malsains.

- **Trois oscillateurs (A, B, C)**, chacun avec **trois tables** et un potard **MORPH** qui passe de l'une à l'autre : le son se transforme sans jamais toucher au menu.
- **Tout tient sur une seule page** : oscillateurs, mixeur, filtres, unison, distorsion et effets en haut ; la zone de modulation en bas.
- **Chaque oscillateur a sa propre modulation** (bouton **MOD** dans son titre) : un LFO et une **courbe à points que tu dessines**, avec deux cibles chacun (position, morph, warp, niveau, hauteur).
- **On module en glissant** : tu prends une source (un LFO, une enveloppe, une macro…) et tu la déposes sur un potard. Le potard se met à bouger tout seul.
- **57 presets d'usine**, un séquenceur intégré et un clavier à l'écran.
- **Gratuit**, sans banque de sons à acheter. Dans Ableton, il apparaît sous *Plug-ins > VST3 > ANKS Labs*.

> **MS1 ou MS2 ?** MS2 est la suite de [MS1](https://github.com/olivershadd-star/MS1). Même moteur et même organisation de l'écran, mais avec un oscillateur de plus, le potard MORPH et une fenêtre plus large. Les 51 presets d'usine de MS1 sonnent exactement pareil dans MS2, qui en ajoute 6 (catégorie MOUVANT).

## Installer en 3 étapes

Clique sur le bouton vert **Télécharger** en haut de cette page. Dans la liste « Assets » de la dernière version, tu trouves deux fichiers :

| Fichier | À quoi ça sert |
|---|---|
| `MS2-Standalone-vX.exe` | **L'application autonome.** Tu la télécharges, tu la lances, rien à installer. Idéal pour essayer sans Ableton. |
| `MS2-vX-Windows.zip` | Le **plugin VST3** pour Ableton, avec l'application autonome, un LISEZ-MOI et le mode d'emploi. |

**Application autonome**
1. Double-clique sur `MS2-Standalone-vX.exe`.
2. Au premier lancement : menu *Options > Audio/MIDI*, choisis ta sortie audio.
3. Ouvre l'onglet **SEQ** puis clique sur **PLAY** : le séquenceur joue, tu entends le preset. Le clavier à l'écran est déjà affiché.

**Plugin dans Ableton**
1. Télécharge `MS2-vX-Windows.zip`, clic droit, *Extraire tout*.
2. Copie le dossier `MS2.vst3` dans `C:\Program Files\Common Files\VST3`.
3. Dans Ableton : *Préférences > Plug-ins > Rescan*. MS2 est dans *Plug-ins > VST3 > ANKS Labs*.

Si tu avais installé « MS0 » (l'ancien nom de ce projet), tu peux le désinstaller : MS2 apparaît comme un nouveau plugin.

## Premiers pas en 2 minutes

1. **Choisis un preset** : clique sur son nom en haut (menu rangé par catégories) ou utilise les flèches `<` `>`.
2. **Joue une note longue** (clavier MIDI, bouton CLAVIER pour le clavier à l'écran, ou séquenceur).
3. **Essaie MORPH** : sur un oscillateur, choisis une table différente avec chacun des boutons **1**, **2** et **3**, puis tourne **MORPH** de 0 à 100 % en jouant. À 0 % tu entends la table 1, à 50 % la table 2, à 100 % la table 3, avec un fondu entre elles.
4. **Dessine une modulation** : clique sur **MOD** dans le titre d'un oscillateur. Dans la rangée COURBE, choisis **MORPH** en CIBLE 1, puis clique dans le cadre pour poser des points et dessiner la courbe. Elle se rejoue à chaque note.
5. **Fais bouger un potard tout seul** : dans la zone MODULATEURS, glisse la pastille **LFO 1** sur **MORPH** (ou sur **COUPURE**). Le potard reçoit un arc blanc : il est modulé. Clic droit dessus pour régler la quantité ou retirer le branchement.
6. **Pour aller plus loin**, lis le [mode d'emploi](MODE_D_EMPLOI.md) : il suit l'écran de haut en bas et explique les LFO et la modulation pas à pas.

## Ce qu'il y a dedans

| Zone | Contenu |
|---|---|
| **Oscillateurs** | **Trois oscillateurs (A, B, C)**, chacun avec 3 tables et un potard **MORPH** qui les balaie. Chaque table est une suite de 32 formes d'onde qui se fondent l'une dans l'autre. 41 tables en 11 familles (BASIQUE, SPECTRE, ORGUE, VOCAL, PEIGNE, FM, PLIS, SYNC, DIGITAL, RESO, INDUS), 16 tables dérivées d'AKWF, et 2 emplacements pour **tes propres fichiers**. 9 déformations (WARP) par oscillateur. L'oscillateur C est à zéro au départ : tu le montes quand tu en as besoin. |
| **Vue MOD des oscillateurs** | Pour chaque oscillateur : un **LFO** et une **COURBE** à points (jusqu'à 16 points, segments courbés à la souris, en boucle, une fois ou en aller-retour, calée sur le tempo). Deux cibles chacun parmi POSITION, MORPH, WARP, NIVEAU et HAUTEUR. Ces modules ne prennent aucun des 12 branchements. |
| **Mixeur** | FM (B module A), ring, AM, bruit (5 sortes), sub, chute de hauteur au début de la note. |
| **Filtres** | Filtre 1 : 12 types (passe-bas, passe-haut, passe-bande, notch, peigne, échelle, diode, versions « sales », cascade). Filtre 2 : passe-bas, passe-haut, passe-bande, notch ou **formants** (voyelles), en série ou en parallèle. |
| **Unison / voix** | Jusqu'à 7 voix empilées, 8 façons de les répartir (linéaire, octaves, quintes, accords…), mono et glissé. |
| **Insert / timbre** | 5 distorsions (soft, hard, fold, crush, asym) et un timbre qui évolue pendant la note. |
| **Modulation** | 24 sources : 4 LFO, les LFO et COURBES des trois oscillateurs, une courbe **dessinée à la souris**, 3 enveloppes, 4 macros, vélocité, note, molette, aftertouch, hasard, séquenceur. 12 branchements au total, 26 potards qui acceptent le glissé, dont **MORPH A / B / C**, visibles en liste dans l'onglet **ROUTES**. |
| **Séquenceur** | 8 motifs de 1 à 4 mesures. Par pas : note, vélocité, durée, probabilité, glissé, et une voie de modulation. Enregistrement de ce que tu joues. |
| **Effets et sortie** | Chorus, delay (synchro au tempo, ping-pong), reverb, phaser. Compresseur, largeur stéréo, égaliseur de sortie, limiteur. |
| **Presets** | 57 presets d'usine : un « Init » vierge et 56 sons en 12 catégories (basses, leads, pads, techno, indus, plucks, arpèges, textures, drones, vocal, FX, et **MOUVANT** pour la vue MOD). |
| **Confort** | Trois tailles de fenêtre (P, M, G ; 1560 × 780 en grande) et trois niveaux de qualité (ECO, NORMAL, HAUTE) pour ménager le processeur. |

### La modulation en images

**La vue MOD des oscillateurs** : un LFO et une courbe à points pour chaque oscillateur, deux cibles chacun.

![Vue MOD des trois oscillateurs](docs/mod.png)

**Les quatre LFO** : chacun a sa forme, sa vitesse (libre ou calée sur le tempo) et un petit écran qui montre la courbe avec un point qui la parcourt à la bonne vitesse.

![Onglet LFO](docs/lfo.png)

**Les 12 branchements d'un coup** : source, cible, quantité. L'onglet ROUTES affiche le compte (« ROUTES 5/12 »).

![Onglet ROUTES](docs/routes.png)

### Le séquenceur et le clavier

![Séquenceur et clavier](docs/sequenceur.png)

### Charger tes propres tables

Dans le menu des tables, **MES FICHIERS** te laisse charger un fichier audio (.wav, .aif ou .flac) comme table d'onde, ou le glisser directement sur un oscillateur depuis ton explorateur. Le cas courant : des formes d'onde de 2048 échantillons mises bout à bout (le format des tables de Serum). Les détails sont dans le [mode d'emploi](MODE_D_EMPLOI.md).

## À savoir

- Pour l'instant : **Windows 64 bits** uniquement (VST3 et application autonome). Pas de version Mac ni de format AU.
- MS2 est un plugin à part : il s'installe à côté de MS1 sans le remplacer, chacun avec son nom dans Ableton.

## Historique des versions

| Version | Ce qui change |
|---|---|
| **0.6.1** | Le nom du preset en haut est enfin le bon (aussi à la réouverture d'un projet). **MES PRESETS** dans le menu des presets : enregistrer et rouvrir tes sons. Bouton **VARIER** (variation douce, Maj + clic = forte). Courbe en mode **SUR LA MESURE** (calée sur le morceau). Copier / coller une courbe. Les modules de la vue MOD coûtent moins de processeur. Un preset ou un projet d'une version plus ancienne (ou de MS1) ne garde plus des réglages du son précédent. Les 51 anciens presets sortent toujours exactement les mêmes échantillons. |
| **0.6.0** | **Vue MOD** sur chaque oscillateur : un LFO et une **courbe à points** dessinée à la souris (l'automation qui se rejoue à chaque note), deux cibles chacun (POSITION, MORPH, WARP, NIVEAU, HAUTEUR). 6 nouvelles sources dans la matrice (LFO A/B/C, COURBE A/B/C). 6 presets dans la nouvelle catégorie **MOUVANT**. Les 51 anciens presets sortent exactement les mêmes échantillons qu'en 0.5.1. |
| **0.5.1** | Le projet s'appelle désormais **MS2** (ancien nom : MS0). Même son et mêmes réglages que la 0.5.0. |
| **0.5.0** | **Oscillateur C** et potard **MORPH** (3 tables par oscillateur). Fenêtre plus large. 6 nouvelles cibles de modulation : MORPH A / B / C, POSITION C, NIVEAU C, WARP C. Les 51 presets d'usine sortent exactement les mêmes échantillons qu'avant (vérifié échantillon par échantillon). |
| **0.4.1** | Onglet **DESSIN** (dessine toi-même la courbe d'un LFO) et **MES FICHIERS** (tes propres tables d'onde). |
| **0.4.0** | Modulation plus claire : onglet **LFO** retravaillé, onglet **ROUTES** (les 12 branchements en liste), mode d'emploi complet. |
| **0.3.0** | Environ 40 % de processeur en moins pour le même son (jusqu'à la moitié dans les cas lourds), démarrage 4 fois plus rapide. |

## Crédits

- Réalisé par **ANKS Labs**, distribué librement et gratuitement.
- Construit avec [JUCE](https://juce.com).
- Les 16 tables « AKWF » sont dérivées des *Adventure Kid Waveforms* (licence CC0).
