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
        static constexpr const char *INV_NAMES[] = {
            "Root Position", "1st Inversion", "2nd Inversion", "3rd Inversion"};
        int maxInv = (int)CHORD_TYPES[selectedChordType].intervals.size() - 1;
        if (selectedInversion > maxInv) selectedInversion = maxInv;
        ImGui::Combo("Inversion", &selectedInversion, INV_NAMES, maxInv + 1);
    }

    ImGui::Checkbox("Randomize tonic", &randomizeTonic);
    ImGui::SameLine();
    ImGui::Checkbox("Randomize chord type", &randomizeChordType);
    ImGui::SameLine();
    ImGui::Checkbox("Randomize inversion", &randomizeInversion);
    ImGui::Checkbox("Recommended Notes", &showRecommendedNotes);

    uint8_t tonic_midi = static_cast<uint8_t>(48 + selectedTonic);
    auto notes = buildChord(CHORD_TYPES[selectedChordType], tonic_midi, selectedInversion);
    auto check = checkChord(notes, noteTracker, selectedTonic % 12);

    expectedPCs = check.expectedPCs;
    recommendedNotes = {};
    for (auto n : notes) recommendedNotes[n] = true;

    bool anyHeld = check.anyHeld;
    bool correct = check.correct;

    if (correct) chordWasCorrect = true;
    if (chordWasCorrect && !anyHeld) {
        if (randomizeTonic)
            selectedTonic = std::uniform_int_distribution<int>(0, 11)(rng);
        if (randomizeChordType)
            selectedChordType = std::uniform_int_distribution<int>(0, CHORD_TYPE_COUNT - 1)(rng);
        if (randomizeInversion) {
            int maxInv = (int)CHORD_TYPES[selectedChordType].intervals.size() - 1;
            selectedInversion = std::uniform_int_distribution<int>(0, maxInv)(rng);
        } else {
            selectedInversion = 0;
        }
        chordWasCorrect = false;
    }

    static constexpr std::array<std::string_view, 12> NOTE_NAMES_SHARP = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

    static const ImVec4 COL_HIT  = {0.25f, 0.90f, 0.25f, 1.0f};
    static const ImVec4 COL_MISS = {0.65f, 0.65f, 0.65f, 1.0f};

    ImGui::Text("Notes:");
    for (auto note : notes) {
        ImGui::SameLine();
        std::string label = std::string(NOTE_NAMES_SHARP[note % 12]) +
                            std::to_string(note / 12 - 1);
        ImGui::TextColored(check.heldPCs[note % 12] ? COL_HIT : COL_MISS, "%s", label.c_str());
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

const std::array<bool, 12> &ChordBuilderWindow::getExpectedPCs() const {
    return expectedPCs;
}

const std::array<bool, 128> &ChordBuilderWindow::getRecommendedNotes() const {
    return recommendedNotes;
}

bool ChordBuilderWindow::getShowRecommendedNotes() const {
    return showRecommendedNotes;
}
