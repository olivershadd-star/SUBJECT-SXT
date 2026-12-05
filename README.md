# MS2 — ANKS Labs

[![Télécharger la dernière version](https://img.shields.io/badge/T%C3%A9l%C3%A9charger-derni%C3%A8re%20version-2ea44f?style=for-the-badge)](https://github.com/olivershadd-star/MS2/releases/latest)

**Lien direct : https://github.com/olivershadd-star/MS2/releases/latest**
(c'est toujours la dernière version ; sur la page, descends jusqu'à « Assets »)

**Mode d'emploi : [MODE_D_EMPLOI.md](MODE_D_EMPLOI.md)** (toute l'interface, les LFO et la modulation expliqués)

## Installer en 3 étapes

Dans « Assets » tu trouves deux fichiers :

| Fichier | À quoi ça sert |
|---|---|
| `MS2-Standalone-vX.exe` | **L'application autonome** : tu la télécharges et tu la lances, rien à installer. Idéal pour tester sans Ableton. |
| `MS2-vX-Windows.zip` | Le **plugin VST3** pour Ableton (+ l'application autonome + un LISEZ-MOI). |

**Application autonome** : télécharge `MS2-Standalone-vX.exe`, double-clique dessus. Au premier lancement : menu *Options > Audio/MIDI*, choisis ta sortie audio. Onglet **SEQ** → bouton **PLAY**.

**Plugin dans Ableton** :
1. Télécharge `MS2-vX-Windows.zip`, clic droit → *Extraire tout*.
2. Copie le dossier `MS2.vst3` dans `C:\Program Files\Common Files\VST3`.
3. Dans Ableton : *Préférences > Plug-ins > Rescan*. MS2 est dans *Plug-ins > VST3 > ANKS Labs*.

## Ce que c'est

Synthé à table d'onde, clone de la structure de Massive X : une page, modulation par glisser-déposer. VST3 et application autonome (Windows 64 bits).

- **Oscillateurs** : 3 oscillateurs (A, B, C), chacun avec **3 tables** que le potard **MORPH** balaie ; 41 tables de 32 formes (11 familles) + AKWF + 2 emplacements personnels.
- **Modulation** : glisse une source (LFO, enveloppe, macro, SEQ…) sur un potard ; clic droit pour régler ou retirer.
- **Séquenceur** (onglet SEQ) : 16 pas × 4 mesures, 8 motifs ; par pas : note, vélocité, durée, probabilité, glissé, voie MOD (source de modulation « SEQ »).
- **Clavier** à l'écran (bouton CLAVIER, affiché d'office en application autonome) ; REC enregistre ce que tu joues dans le séquenceur.
- **Taille** : boutons P / M / G dans l'en-tête (la taille est mémorisée).

## Dernière version : 0.5.1

**Le projet s'appelle maintenant MS2** (ancien MS0) : mêmes réglages et même son que la 0.5.0, seul le nom change (plugin « MS2 » dans Ableton, application `MS2-Standalone`). Dans Ableton, MS2 apparaît comme un nouveau plugin : l'ancien « MS0 » peut être désinstallé.

### Version 0.5.0

**Trois oscillateurs, et un potard pour balayer les tables** (la fenêtre est plus large : 1560 × 780 en grande taille ; boutons P / M / G pour la réduire).

- **Oscillateur C** : un troisième oscillateur complet (table, POSITION, WARP, OCTAVE, ACCORD, NIVEAU). Il est à zéro au départ.
- **MORPH** : chaque oscillateur (A, B, C) a maintenant **trois tables** (boutons 1, 2, 3). Le potard MORPH passe de l'une à l'autre : 0 % = table 1, 50 % = table 2, 100 % = table 3, avec un fondu entre elles. Plus besoin du menu déroulant pour changer de table en jouant, et MORPH reçoit les sources de modulation (LFO, enveloppe, macro…) comme les autres potards.
- **6 nouvelles cibles de modulation** : MORPH A / B / C, POSITION C, NIVEAU C, WARP C (glisser-déposer ou onglet ROUTES).
- **Les sons existants ne changent pas** : les 51 presets d'usine sortent exactement les mêmes échantillons qu'avant (vérifié à l'identique, échantillon par échantillon).
- Mode d'emploi mis à jour : `MODE_D_EMPLOI.md`.

### Version 0.4.1

- **Onglet LFO** : quatre colonnes titrées, la forme de chaque LFO dessinée avec un point qui court à la bonne vitesse, VITESSE grisé quand la synchro est active.
- **Onglet ROUTES** : les 12 branchements de modulation en une liste (source, cible, quantité, suppression), avec accès à la hauteur et au volume (vibrato, trémolo).
- **Onglet DESSIN** : dessine toi-même la courbe d'un LFO à la souris.
- **MES FICHIERS** : charge tes propres .wav / .flac comme tables d'onde (menu des tables, ou glisser-déposer sur un oscillateur).

### Version 0.3.0 : consommation CPU

Le son ne change pas ; le moteur calcule moins pour le même résultat (environ 40 % de CPU en moins en moyenne, jusqu'à la moitié dans les cas lourds ; démarrage 4 fois plus rapide).

- Lecture des tables d'ondes réécrite et résolue une seule fois par échantillon pour toutes les voix d'unisson.
- Tables aiguës plus petites (mémoire ÷ 2,5), calcul des tables réparti sur les cœurs.
- Étages de drive/distorsion inactifs : plus aucun calcul.
- Coefficients du filtre recalculés un échantillon sur deux ; recherche des paramètres par nom supprimée de la boucle audio.
- Voix tenues devenues silencieuses libérées ; limiteur de sortie sauté dans le silence numérique.

*Dépôt privé. Le code est dans le dossier `Source`.*
