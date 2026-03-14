#ifndef CHORDBUILDERWINDOW_H_M2X7JN5A
#define CHORDBUILDERWINDOW_H_M2X7JN5A

#include <array>
#include <random>
#include <string>

class NoteTracker;

class ChordBuilderWindow {
public:
    void draw(const NoteTracker &noteTracker, bool hasMidiInput);

    const std::array<bool, 12> &getExpectedPitchClasses() const;
    const std::array<bool, 128> &getRecommendedNotes() const;
    bool getShowRecommendedNotes() const;
    std::string getChordLabel() const;

private:
    int selectedTonic = 0;
    int selectedChordType = 0;
    int selectedInversion = 0;
    bool randomizeTonic = true;
    bool randomizeChordType = true;
    bool randomizeInversion = false;
    bool chordWasCorrect = false;
    bool showRecommendedNotes = false;
    std::array<bool, 12> expectedPitchClasses{};
    std::array<bool, 128> recommendedNotes{};
    std::mt19937 rng{std::random_device{}()};
};

#endif /* end of include guard: CHORDBUILDERWINDOW_H_M2X7JN5A */
