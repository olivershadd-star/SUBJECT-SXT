# MS2

**Synthétiseur hybride, gratuit et libre : le moteur de Surge XT avec l'oscillateur, le séquenceur, les sons et la page cockpit de MS2.** Plugin **VST3** pour Ableton Live et **application autonome**, pour Windows 64 bits. Par **ANKS Labs**.

[![Télécharger la dernière version](https://img.shields.io/badge/T%C3%A9l%C3%A9charger-derni%C3%A8re%20version-2ea44f?style=for-the-badge)](../../releases/latest)

[Mode d'emploi](MODE_D_EMPLOI.md) · [Installer](#installer-en-3-étapes) · [Ce qu'il y a dedans](#ce-quil-y-a-dedans) · [Historique](#historique-des-versions) · [Licence](#licence-et-crédits)

![MS2 : la page cockpit](docs/cockpit.png)

## Ce que c'est

MS2 est pensé pour l'électro, la techno et l'industriel : basses, textures, nappes, sons robotiques ou malsains. Depuis la version 1.0, il tourne sur le moteur de **Surge XT**, et MS2 s'y fond en pièces natives :

- **L'oscillateur MS2** (41 tables générées + 16 tables AKWF, MORPH sur 3 tables, 10 déformations WARP, unisson) devient un type d'oscillateur du moteur, à côté de Classic, Modern, Wavetable, FM, Twist…
- **Trois oscillateurs**, chacun avec le type de ton choix, **deux filtres** parmi plus de 30 modèles, **plus de 40 saturations**, **12 LFO** (dont MSEG), **4 emplacements d'effets** parmi une trentaine (Nimbus, Combulator, Treemonster, Bonsai, réverbes, delays…).
- **Une seule page « cockpit »** à la MS2 : on module en **glissant une source sur un potard**.
- **Le séquenceur de MS2** (jusqu'à 64 pas, 8 motifs, voie MOD) et le clavier à l'écran.
- **65 presets d'usine** : les 56 sons de MS2 0.6 convertis + 8 sons **HYBRIDE** + Init. Tes anciens projets et presets MS2 se rouvrent (convertis).
- **2 383 presets de Surge XT** choisis pour la techno, l'indus, l'électro, l'EBM, l'ambient et l'IDM (basses, séquences, rythmes, percussions, leads, nappes, atmosphères, textures…), rangés par famille puis par auteur. Ils sonnent comme dans Surge, puisque c'est le même moteur. Sont écartés : les imitations d'instruments acoustiques, la modélisation physique, les sons qui ont besoin d'une entrée audio.
- **Gratuit**, sans banque de sons. Dans Ableton, il apparaît sous *Plug-ins > VST3 > ANKS Labs*.

## Installer en 3 étapes

Clique sur le bouton vert **Télécharger** en haut de cette page. Dans « Assets » :

| Fichier | À quoi ça sert |
|---|---|
| `MS2-Standalone-vX.exe` | **L'application autonome.** Tu la télécharges, tu la lances, rien à installer. |
| `MS2-vX-Windows.zip` | Le **plugin VST3** pour Ableton, avec l'application, un LISEZ-MOI, le mode d'emploi et la licence. |

**Plugin dans Ableton**
1. Télécharge `MS2-vX-Windows.zip`, clic droit, *Extraire tout*.
2. Copie le dossier `MS2.vst3` dans `C:\Program Files\Common Files\VST3`.
3. Dans Ableton : *Préférences > Plug-ins > Rescan*. MS2 est dans *Plug-ins > VST3 > ANKS Labs*.

**Application autonome** : double-clique, puis *Options > Audio/MIDI* pour choisir ta sortie audio. Bouton **CLAVIER** pour jouer avec les touches de l'ordinateur.

## Ce qu'il y a dedans

| Bloc | Contenu |
|---|---|
| **OSC 1 / 2 / 3** | Type au choix (MS2, Classic, Modern, Wavetable, Window, Sine, FM2, FM3, S&H, Alias, Twist). L'oscillateur MS2 : 3 tables + MORPH, POSITION, WARP, unisson. |
| **MIXEUR / FM** | Niveaux, bruit coloré, deux ring mods, FM entre oscillateurs. |
| **FILTRES / SATURATION** | 2 filtres (Ladder, OB-Xd, K35, Diode, Comb, Warp, Tri-pole…), 8 branchements, waveshaper, réinjection. |
| **ENVELOPPES / JEU** | Volume et filtre ; poly / mono, glide, bend, dérive, vélocité, largeur. |
| **MODULATION** | 6 LFO par note + 6 LFO de scène (formes, MSEG, enveloppe…), 28 sources à glisser sur les potards, 8 macros. |
| **EFFETS** | 2 inserts + 2 globaux, une trentaine de types. |
| **SEQUENCEUR** | 16 à 64 pas, 8 motifs, REC, voie MOD. |

Tous les réglages du moteur sont automatisables dans Ableton.

## Historique des versions

| Version | Contenu |
|---|---|
| **1.0.0** | **Refonte hybride** : le moteur devient celui de Surge XT 1.3.4. L'oscillateur MS2 est intégré au moteur ; nouvelle page cockpit (types d'oscillateur, 2 filtres, waveshaper, 12 LFO, 4 effets, sources à glisser) ; séquenceur MS2 conservé ; 56 sons de MS2 0.6 convertis + 8 sons HYBRIDE ; anciens projets et presets convertis au chargement. Licence GPL-3.0. |
| **1.0.1** | **Presets Surge** : 2 383 sons de Surge XT intégrés (menu SURGE > famille > auteur), livrés dans le zip. |
| 0.6.1 | Nom du preset relu, MES PRESETS, VARIER, courbe SUR LA MESURE, copier / coller de courbe. |
| 0.6.0 | Vue MOD sur chaque oscillateur (LFO + courbe à points), presets MOUVANT. |
| 0.5.x | Oscillateur C, MORPH sur 3 tables. Renommage MS0 → MS2. |

Les versions 0.x restent téléchargeables dans *Releases*.

## Licence et crédits

MS2 est un **logiciel libre sous licence GPL-3.0** (fichier [LICENSE](LICENSE)). Son moteur est **Surge XT** (Surge Synth Team, https://github.com/surge-synthesizer/surge), à l'origine créé par Claes Johanson / Vember Audio, avec ses bibliothèques (sst-filters, sst-waveshapers, sst-effects, Mutable Instruments Plaits et Clouds, Airwindows, LuaJIT…). MS2 utilise Surge XT 1.3.4 sans modification, sauf un petit correctif qui ajoute l'oscillateur MS2 ([surge-patch/ms2-surge.patch](surge-patch/ms2-surge.patch)). Tables AKWF : Adventure Kid Waveforms, CC0.

## Compiler soi-même

```
git clone --recursive https://github.com/olivershadd-star/MS2
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target MS2_VST3 MS2_Standalone
```

## Attribution / Paternité

**Aniki Shad / ANKS Labs — MS2.** Si vous réutilisez les contributions originales d'ANKS Labs lorsque la licence le permet, merci de citer leur auteur et [le projet source](https://github.com/olivershadd-star/MS2). Respectez les licences et crédits des tiers. Cette mention ne change pas la licence du dépôt.

If you reuse original ANKS Labs contributions where permitted, please credit **Aniki Shad / ANKS Labs** and link to the original project. Preserve third-party notices and applicable licences. This notice does not grant additional rights or change the project's licence.
