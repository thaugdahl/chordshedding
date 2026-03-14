#ifndef KEYBEDVISUALIZER_H_V3R8KP1W
#define KEYBEDVISUALIZER_H_V3R8KP1W

#include <array>

class NoteTracker;

class KeybedVisualizer {
public:
    void draw(const NoteTracker &noteTracker,
              const std::array<bool, 12> &expectedPCs,
              const std::array<bool, 128> &recommendedNotes,
              bool showRecommendedNotes);

private:
    static constexpr int MIDI_LOW = 36;
    static constexpr int MIDI_HIGH = 84;
    static constexpr int WHITE_COUNT = 29;
    static constexpr bool IS_BLACK[] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
};

#endif /* end of include guard: KEYBEDVISUALIZER_H_V3R8KP1W */
