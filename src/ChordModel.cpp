#include "ChordModel.h"

const ChordType CHORD_TYPES[] = {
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

const int CHORD_TYPE_COUNT = (int)(sizeof(CHORD_TYPES) / sizeof(CHORD_TYPES[0]));

std::vector<uint8_t> buildChord(const ChordType &chord, uint8_t tonicMidi, int inversion) {

    int noteCount = (int)chord.intervals.size();
    if (noteCount == 0) return {};

    inversion = inversion % noteCount;
    std::vector<uint8_t> notes;

    notes.reserve(noteCount);
    for (int j = 0; j < noteCount; j++) {
        int idx = (j + inversion) % noteCount;
        int octave_shift = (j + inversion) / noteCount;
        notes.push_back(static_cast<uint8_t>(tonicMidi + chord.intervals[idx] + 12 * octave_shift));
    }
    return notes;
}
