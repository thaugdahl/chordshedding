#ifndef CHORDMODEL_H_4QN8BT2R
#define CHORDMODEL_H_4QN8BT2R

#include <cstdint>
#include <string_view>
#include <vector>

struct ChordType {
    std::string_view name;
    std::vector<int> intervals; // semitones from root, root position, ascending
};

extern const ChordType CHORD_TYPES[];
extern const int CHORD_TYPE_COUNT;

// Returns MIDI note numbers for the chord.
//
// Inversion n shifts the bottom n notes up by one octave, cycling them to
// the top.  For k-note chord and inversion n (0 <= n < k):
//   note[j] = tonic_midi + intervals[(j+n) % k] + 12 * ((j+n) / k)
//
// Example: C major [0,4,7], tonic=60, inversion=1 -> [64, 67, 72] = E4 G4 C5
std::vector<uint8_t> buildChord(const ChordType &chord, uint8_t tonic_midi, int inversion);

#endif /* end of include guard: CHORDMODEL_H_4QN8BT2R */
