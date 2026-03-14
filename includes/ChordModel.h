#ifndef CHORDMODEL_H_4QN8BT2R
#define CHORDMODEL_H_4QN8BT2R

#include <cstdint>
#include <string_view>
#include <vector>

struct ChordType {
    std::string_view name;
    std::vector<int> intervals; // semitones from root, root position, ascending
};

// Intervals are semitones above the root, root-position, lowest-to-highest.
static const ChordType CHORD_TYPES[] = {
    {"Major",         {0, 4, 7}},
    {"Minor",         {0, 3, 7}},
    {"Diminished",    {0, 3, 6}},
    {"Augmented",     {0, 4, 8}},
    {"Sus2",          {0, 2, 7}},
    {"Sus4",          {0, 5, 7}},
    {"Major 7",       {0, 4, 7, 11}},
    {"Dominant 7",    {0, 4, 7, 10}},
    {"Minor 7",       {0, 3, 7, 10}},
    {"Minor/Major 7", {0, 3, 7, 11}},
    {"Diminished 7",  {0, 3, 6,  9}},
    {"Half-dim 7",    {0, 3, 6, 10}},
};

static constexpr int CHORD_TYPE_COUNT = (int)(sizeof(CHORD_TYPES) / sizeof(CHORD_TYPES[0]));

// Returns MIDI note numbers for the chord.
//
// Inversion n shifts the bottom n notes up by one octave, cycling them to
// the top.  For k-note chord and inversion n (0 ≤ n < k):
//   note[j] = tonic_midi + intervals[(j+n) % k] + 12 * ((j+n) / k)
//
// Example: C major [0,4,7], tonic=60, inversion=1 → [64, 67, 72] = E4 G4 C5
inline std::vector<uint8_t> buildChord(const ChordType &chord, uint8_t tonic_midi, int inversion) {
    int k = (int)chord.intervals.size();
    if (k == 0) return {};
    inversion = inversion % k;
    std::vector<uint8_t> notes;
    notes.reserve(k);
    for (int j = 0; j < k; j++) {
        int idx = (j + inversion) % k;
        int octave_shift = (j + inversion) / k;
        notes.push_back(static_cast<uint8_t>(tonic_midi + chord.intervals[idx] + 12 * octave_shift));
    }
    return notes;
}

#endif /* end of include guard: CHORDMODEL_H_4QN8BT2R */
