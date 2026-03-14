#include "ChordChecker.h"
#include "NoteTracker.h"

ChordCheckResult checkChord(const std::vector<uint8_t> &chordNotes,
                            const NoteTracker &noteTracker,
                            int tonicPC) {
    ChordCheckResult result;

    for (auto n : chordNotes) result.expectedPCs[n % 12] = true;

    int clusterBottom = chordNotes.empty() ? 0 : (int)chordNotes[0];
    std::array<bool, 12> upperPCs{};

    for (int i = 0; i < 128; i++) {
        if (!noteTracker.isNoteDown(i)) continue;
        result.anyHeld = true;
        result.heldPCs[i % 12] = true;
        if (i > clusterBottom - 12)
            upperPCs[i % 12] = true;
    }

    bool allPresent = true;
    for (auto n : chordNotes)
        if (n % 12 != tonicPC && !upperPCs[n % 12]) { allPresent = false; break; }

    bool noExtra = true;
    for (int pc = 0; pc < 12; pc++)
        if (upperPCs[pc] && !result.expectedPCs[pc]) { noExtra = false; break; }

    result.correct = result.anyHeld && allPresent && noExtra;
    return result;
}
