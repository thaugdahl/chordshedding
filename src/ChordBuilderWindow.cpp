#include "ChordBuilderWindow.h"
#include "ChordChecker.h"
#include "ChordModel.h"
#include "NoteTracker.h"
#include <imgui.h>
#include <string>
#include <string_view>

void ChordBuilderWindow::draw(const NoteTracker &noteTracker, bool hasMidiInput) {
    ImGui::SetNextWindowSize(ImVec2{380, 200}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Chord Builder");

    static constexpr const char *TONIC_NAMES[] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    ImGui::Combo("Tonic", &selectedTonic, TONIC_NAMES, 12);

    {
        const char *chordNames[CHORD_TYPE_COUNT];
        for (int i = 0; i < CHORD_TYPE_COUNT; i++)
            chordNames[i] = CHORD_TYPES[i].name.data();
        ImGui::Combo("Chord", &selectedChordType, chordNames, CHORD_TYPE_COUNT);
    }

    {
        static constexpr const char *INVERSION_NAMES[] = {
            "Root Position", "1st Inversion", "2nd Inversion", "3rd Inversion"};
        int maxInversion = (int)CHORD_TYPES[selectedChordType].intervals.size() - 1;
        if (selectedInversion > maxInversion) selectedInversion = maxInversion;
        ImGui::Combo("Inversion", &selectedInversion, INVERSION_NAMES, maxInversion + 1);
    }

    ImGui::Checkbox("Randomize tonic", &randomizeTonic);
    ImGui::SameLine();
    ImGui::Checkbox("Randomize chord type", &randomizeChordType);
    ImGui::SameLine();
    ImGui::Checkbox("Randomize inversion", &randomizeInversion);
    ImGui::Checkbox("Recommended Notes", &showRecommendedNotes);
    ImGui::SameLine();
    bool skip = ImGui::Button("Next");

    uint8_t tonicMidi = static_cast<uint8_t>(48 + selectedTonic);
    auto notes = buildChord(CHORD_TYPES[selectedChordType], tonicMidi, selectedInversion);
    auto check = checkChord(notes, noteTracker, selectedTonic % 12);

    expectedPitchClasses = check.expectedPitchClasses;
    recommendedNotes = {};
    for (auto n : notes) recommendedNotes[n] = true;

    bool anyHeld = check.anyHeld;
    bool correct = check.correct;

    if (correct) chordWasCorrect = true;
    if ((chordWasCorrect && !anyHeld) || skip) {
        if (randomizeTonic)
            selectedTonic = std::uniform_int_distribution<int>(0, 11)(rng);
        if (randomizeChordType)
            selectedChordType = std::uniform_int_distribution<int>(0, CHORD_TYPE_COUNT - 1)(rng);
        if (randomizeInversion) {
            int maxInversion = (int)CHORD_TYPES[selectedChordType].intervals.size() - 1;
            selectedInversion = std::uniform_int_distribution<int>(0, maxInversion)(rng);
        } else {
            selectedInversion = 0;
        }
        chordWasCorrect = false;
    }

    static constexpr std::array<std::string_view, 12> NOTE_NAMES_SHARP = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

    static const ImVec4 HIT_COLOR  = {0.25f, 0.90f, 0.25f, 1.0f};
    static const ImVec4 MISS_COLOR = {0.65f, 0.65f, 0.65f, 1.0f};

    ImGui::Text("Notes:");
    for (auto note : notes) {
        ImGui::SameLine();
        std::string label = std::string(NOTE_NAMES_SHARP[note % 12]) +
                            std::to_string(note / 12 - 1);
        ImGui::TextColored(check.heldPitchClasses[note % 12] ? HIT_COLOR : MISS_COLOR, "%s", label.c_str());
    }

    ImGui::Spacing();
    if (!hasMidiInput) {
        ImGui::TextDisabled("No MIDI input active");
    } else if (!anyHeld) {
        ImGui::TextDisabled("Play the chord...");
    } else if (correct || chordWasCorrect) {
        ImGui::TextColored({0.25f, 0.90f, 0.25f, 1.0f}, "Correct!");
    } else {
        ImGui::TextColored({0.90f, 0.40f, 0.40f, 1.0f}, "Not quite...");
    }

    ImGui::End();
}

const std::array<bool, 12> &ChordBuilderWindow::getExpectedPitchClasses() const {
    return expectedPitchClasses;
}

const std::array<bool, 128> &ChordBuilderWindow::getRecommendedNotes() const {
    return recommendedNotes;
}

bool ChordBuilderWindow::getShowRecommendedNotes() const {
    return showRecommendedNotes;
}

std::string ChordBuilderWindow::getChordLabel() const {
    static constexpr const char *TONIC_NAMES[] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    static constexpr const char *SHORT_NAMES[] = {
        "", "m", "dim", "aug", "sus2", "sus4",
        "maj7", "7", "m7", "mM7", "dim7", "m7b5"};
    return std::string(TONIC_NAMES[selectedTonic]) + SHORT_NAMES[selectedChordType];
}
