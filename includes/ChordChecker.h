#ifndef CHORDCHECKER_H_W5T3KR8N
#define CHORDCHECKER_H_W5T3KR8N

#include <array>
#include <cstdint>
#include <vector>

class NoteTracker;

struct ChordCheckResult {
    bool anyHeld = false;
    bool correct = false;
    std::array<bool, 12> heldPCs{};
    std::array<bool, 12> expectedPCs{};
};

ChordCheckResult checkChord(const std::vector<uint8_t> &chordNotes,
                            const NoteTracker &noteTracker,
                            int tonicPC);

#endif /* end of include guard: CHORDCHECKER_H_W5T3KR8N */
