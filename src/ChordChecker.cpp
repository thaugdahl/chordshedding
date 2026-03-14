#include "ChordChecker.h"
#include "NoteTracker.h"

ChordCheckResult checkChord(const std::vector<uint8_t> &chordNotes,
                            const NoteTracker &noteTracker,
                            int tonicPitchClass) {
  ChordCheckResult result;

  for (auto n : chordNotes)
    result.expectedPitchClasses[n % 12] = true;

  int clusterBottom = chordNotes.empty() ? 0 : (int)chordNotes[0];
  std::array<bool, 12> upperPitchClasses{};

  bool tonicPresent = false;

  // Collect all held pitch classes
  for (int i = 0; i < 128; i++) {
    if (!noteTracker.isNoteDown(i))
      continue;
    result.anyHeld = true;
    result.heldPitchClasses[i % 12] = true;

    if (i % 12 == tonicPitchClass) {
      tonicPresent = true;
    }

    if (i > clusterBottom - 12)
      upperPitchClasses[i % 12] = true;
  }

  // Ensure all pitch classes are present. Tonic can be present an
  // octave or more below.
  bool allPresent = true;
  for (auto n : chordNotes)
    if (n % 12 != tonicPitchClass && !upperPitchClasses[n % 12]) {
      allPresent = false;
      break;
    }

  // Ensure that there are no notes outside the requested chord held down.
  bool noExtra = true;
  for (int pitchClass = 0; pitchClass < 12; pitchClass++)
    if (upperPitchClasses[pitchClass] &&
        !result.expectedPitchClasses[pitchClass]) {
      noExtra = false;
      break;
    }

  result.correct = result.anyHeld && allPresent && noExtra && tonicPresent;
  return result;
}
