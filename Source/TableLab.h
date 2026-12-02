#pragma once
// MS0 : banque de tables d'onde generees par familles (balayages longs).
// Chaque table a 32 formes d'onde ; la position balaie une evolution complete (spectre, voyelles, FM, plis, synchro...).
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <memory>
#include <vector>

namespace tablelab
{
constexpr int numTables = 41;
constexpr int numFrames = 32;
constexpr int numLevels = 20;
constexpr int tableSize = 2048;
constexpr float scale = 1.0f / 16384.0f;        // int16 -> flottant (meme convention que les tables AKWF)

struct Info { const char* name; const char* category; };
const Info& info (int table);
int numCategories();
const char* categoryName (int index);

struct GenData
{
    std::vector<juce::int16> data;               // [table][frame][niveau][echantillon]
    size_t offsetOf (int t, int f, int level) const noexcept
    {
        return (size_t) ((t * numFrames + f) * numLevels + level) * tableSize;
    }
};

// Construit une seule fois pour tout le processus (partage entre les instances).
std::shared_ptr<const GenData> get();
}
