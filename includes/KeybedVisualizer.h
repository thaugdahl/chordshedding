#ifndef KEYBEDVISUALIZER_H_V3R8KP1W
#define KEYBEDVISUALIZER_H_V3R8KP1W

#include <array>
#include <string>
#include <SDL3/SDL.h>

class NoteTracker;

class KeybedVisualizer {
public:
    void draw(SDL_Renderer *renderer,
              const NoteTracker &noteTracker,
              const std::array<bool, 12> &expectedPitchClasses,
              const std::array<bool, 128> &recommendedNotes,
              bool showRecommendedNotes,
              const std::string &chordLabel);

private:
    static constexpr int MIDI_LOW = 36;
    static constexpr int MIDI_HIGH = 84;
    static constexpr int WHITE_COUNT = 29;
    static constexpr bool IS_BLACK[] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};

    void drawNotation(SDL_Renderer *renderer,
                      const NoteTracker &noteTracker,
                      const std::array<bool, 12> &expectedPitchClasses,
                      const std::array<bool, 128> &recommendedNotes,
                      const std::string &chordLabel,
                      int outputWidth,
                      float whiteKeyWidth,
                      float pianoTop);
};

#endif /* end of include guard: KEYBEDVISUALIZER_H_V3R8KP1W */
