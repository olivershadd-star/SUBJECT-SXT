# MS0 — ANKS Labs (dépôt privé)

Synthé à table d'onde, clone de la structure de Massive X : une page, modulation par glisser-déposer.
VST3 et application autonome (Windows 64 bits).

- **Oscillateurs** : 2 oscillateurs, 41 tables de 32 formes (11 familles) + AKWF + 2 emplacements personnels.
- **Modulation** : glisse une source (LFO, enveloppe, macro, SEQ…) sur un potard ; clic droit pour régler ou retirer.
- **Séquenceur** (onglet SEQ) : 16 pas × 4 mesures, 8 motifs ; par pas : note, vélocité, durée, probabilité, glissé, voie MOD (source de modulation « SEQ »).
- **Clavier** à l'écran (bouton CLAVIER, affiché d'office en application autonome) ; REC enregistre ce que tu joues dans le séquenceur.
- **Taille** : boutons P / M / G dans l'en-tête (la taille est mémorisée).

Téléchargement : onglet *Releases* → `MS0-vX-Windows.zip` (voir `LISEZ-MOI.txt` dedans).

## Version 0.3.0 — consommation CPU

Le son ne change pas ; le moteur calcule moins pour le même résultat. Mesures sur la même machine, avant/après (voir les notes de la version).

- Lecture des tables d'ondes réécrite (4 points voisins lus d'un coup) et résolue une seule fois par échantillon pour toutes les voix d'unisson.
- Tables aiguës plus petites (mémoire ÷ 2,5) et calcul des tables réparti sur les cœurs : le plugin démarre environ 4 fois plus vite.
- Étages de drive/distorsion inactifs : plus aucun calcul (l'historique du suréchantillonnage est rejoué à l'activation, résultat identique au bit près).
- Coefficients du filtre recalculés un échantillon sur deux ; recherche des paramètres par nom supprimée du calcul audio.
- Voix tenues devenues silencieuses (sustain à 0) libérées ; limiteur de sortie sauté dans le silence numérique.
