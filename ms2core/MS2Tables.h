#pragma once
// MS2 (ANKS Labs) : banque de tables d'onde MS2 et déformation de phase (WARP), partagées par l'oscillateur MS2 de Surge.
// Code repris de MS2 0.6.x ; GPL-3.0-or-later (voir LICENSE).
#include "TableLab.h"
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>
#include <cmath>

// Déformation de la phase d'un oscillateur ("warp") :
// 0 OFF, 1 BEND+, 2 BEND-, 3 SYNC, 4 MIRROR, 5 ASYM, 6 FLIP, 7 QUANT, 8 PWM, 9 WOBBLE
inline double warpPhase (int mode, float amount, double p) noexcept
{
    if (mode <= 0 || amount <= 0.0001f)
        return p;

    const double w = (double) amount;

    switch (mode)
    {
        case 1:                                  // BEND+ : on s'attarde au début du cycle (courbe puissance, jusqu'à p^5)
            return std::pow (p, 1.0 + 4.0 * w);
        case 2:                                  // BEND- : on s'attarde à la fin du cycle
            return 1.0 - std::pow (1.0 - p, 1.0 + 4.0 * w);
        case 3:                                  // SYNC : le cycle se répète plus vite
        {
            const double t = p * (1.0 + 7.0 * w);
            return t - std::floor (t);
        }
        case 4:                                  // MIRROR : le cycle est replié en miroir
        {
            const double t = p * (1.0 + 3.0 * w);
            const double f = t - std::floor (t);
            return 1.0 - std::abs (2.0 * f - 1.0);
        }
        case 5:                                  // ASYM : la première moitié s'étire, la seconde se comprime
        {
            const double b = 0.5 + 0.45 * w;
            return p < 0.5 ? p * 2.0 * b : b + (p - 0.5) * 2.0 * (1.0 - b);
        }
        case 6:                                  // FLIP : la fin du cycle est lue à l'envers
        {
            const double t = 1.0 - 0.5 * w;
            return p < t ? p : 2.0 * t - p;
        }
        case 7:                                  // QUANT : la phase est quantifiée en marches (son crunchy)
        {
            const double n = 2.0 + 126.0 * (1.0 - w) * (1.0 - w);
            return std::floor (p * n) / n;
        }
        case 8:                                  // PWM : le point milieu du cycle se déplace (largeur d'impulsion)
        {
            const double d = 0.5 - 0.45 * w;
            return p < d ? p * 0.5 / d : 0.5 + (p - d) * 0.5 / (1.0 - d);
        }
        case 9:                                  // WOBBLE : la phase ondule (effet vocal / métallique)
        {
            const double t = p + 0.08 * w * std::sin (p * 4.0 * juce::MathConstants<double>::pi);
            return t - std::floor (t);
        }
        default:
            return p;
    }
}

// Niveau de mip supplémentaire selon le warp : le warp étire le spectre, on retire donc des harmoniques à la source
// pour que le contenu déformé ne dépasse pas Nyquist (réduit le repliement sans suréchantillonner davantage).
inline int warpMipExtra (int mode, float amount) noexcept
{
    if (mode <= 0 || amount <= 0.05f)
        return 0;
    // unites : demi-octaves ; la phase deformee accelere la lecture de la table de ce facteur
    switch (mode)
    {
        case 3:  return (int) std::ceil (2.0f * std::log2 (1.0f + 7.0f * amount));     // SYNC : x(1+7w)
        case 4:  return (int) std::ceil (2.0f * std::log2 (1.0f + 3.0f * amount));     // MIRROR : x(1+3w)
        case 7:  case 6:  return amount > 0.3f ? 2 : 0;                                // QUANT, FLIP : marches et cassures
        case 1:  case 2:  return (int) std::ceil (2.0f * std::log2 (1.0f + 4.0f * amount));   // BEND : pente raide
        default: return 0;
    }
}

class WavetableBank
{
public:
    static constexpr int tableSize = 2048;
    static constexpr int numClassic = 41;        // 8 wavetables « classiques » calculées (8 formes d'onde chacune) ...
    static constexpr int numFrames = 32;
    static constexpr int numAkwf = 16;          // ... + 16 wavetables riches (jusqu'à 64 formes d'onde), dérivées d'AKWF (CC0)
    static constexpr int numTables = numClassic + numAkwf;
    static constexpr int numLevels = 20;      // une version limitee en bande par demi-octave
    static constexpr int numUserTables = 2;     // + 2 emplacements pour tes propres fichiers .wav
    static constexpr int totalTables = numTables + numUserTables;
    static constexpr int maxUserFrames = 64;

    WavetableBank();

    static int levelForFrequency (double hz) noexcept;
    static juce::StringArray tableNames();

    // tableIndex : 0..9, position : 0..1 (balaie les formes d'onde), phase : 0..1
    float getSample (int tableIndex, float position, int level, double phase) const noexcept;

    // Lecture en deux temps : la resolution de la table (adresse des deux formes voisines, fondu, taille de la version)
    // est faite UNE fois par echantillon, puis chaque voix d'unisson ne fait que lire sa phase. Resultat identique a getSample.
    struct Reader
    {
        const juce::int16* a = nullptr;      // forme d'onde n  (tables generees / AKWF, en entiers 16 bits)
        const juce::int16* b = nullptr;      // forme d'onde n+1
        const float* fa = nullptr;           // idem pour les tables utilisateur (flottants)
        const float* fb = nullptr;
        double n = 0.0;                      // taille de la version choisie
        int mask = 0;
        float fm = 0.0f;                     // fondu entre les deux formes
        float gain = 0.0f;
    };
    Reader reader (int tableIndex, float position, int level) const noexcept;
    static float read (const Reader& r, double phase) noexcept;

    // Construit une table utilisateur à partir de formes d'onde de 2048 échantillons (numUserFrames à la suite).
    // À appeler depuis le thread de l'interface : la table est préparée à part puis activée d'un coup.
    void setUserTable (int slot, const std::vector<float>& frames, int numUserFrames);

private:
    size_t offsetOf (int t, int frame, int level) const noexcept
    {
        return (size_t) ((t * numFrames + frame) * numLevels + level) * tableSize;
    }

    static float harmonicAmp (int tableIndex, int frame, int harmonic);

    std::shared_ptr<const struct tablelab::GenData> gen;   // 41 tables generees (partagees)
    std::shared_ptr<const struct AkwfData> ak;      // partagé entre toutes les instances du plugin (économie de mémoire)

    struct UserSlot
    {
        std::array<std::vector<float>, 2> buffers;     // double tampon : on prépare l'un pendant que l'autre joue
        std::array<int, 2> frames { 0, 0 };
        std::atomic<int> active { 0 };
    };
    std::array<UserSlot, numUserTables> userSlots;
};

// MORPH : 0 = table 1, 0,5 = table 2, 1 = table 3, fondu entre deux tables voisines
struct MorphPick { int t0, t1; float w; };
inline MorphPick morphPick (int a, int b, int c, float m) noexcept
{
    MorphPick p;
    if (m < 0.5f) { p.t0 = a; p.t1 = b; p.w = m * 2.0f; }
    else          { p.t0 = b; p.t1 = c; p.w = (m - 0.5f) * 2.0f; }
    if (p.w < 0.002f)      { p.t1 = p.t0; p.w = 0.0f; }
    else if (p.w > 0.998f) { p.t0 = p.t1; p.w = 0.0f; }
    if (p.t0 == p.t1) p.w = 0.0f;
    return p;
}

// noms affichés
juce::StringArray ms2WarpModeNames();

// une seule banque pour tout le processus (construite au premier appel)
const WavetableBank& ms2SharedBank();
