#include "KeybedVisualizer.h"
#include "NoteTracker.h"
#include <imgui.h>


static constexpr auto RECOMMENDED_NOTE_COLOR = IM_COL32(240, 220, 60, 255);
static constexpr auto WHITE_KEY_COLOR = IM_COL32(255,255,255,255);
static constexpr auto BLACK_KEY_COLOR = IM_COL32(20,20,20,255);
static constexpr auto INVALID_NOTE_COLOR = IM_COL32(230, 80, 80, 255);
static constexpr auto VALID_NOTE_COLOR = IM_COL32(64, 230, 64, 255);

void KeybedVisualizer::draw(const NoteTracker &noteTracker,
                            const std::array<bool, 12> &expectedPCs,
                            const std::array<bool, 128> &recommendedNotes,
                            bool showRecommendedNotes) {

    auto *drawList = ImGui::GetBackgroundDrawList();
    ImVec2 viewportSize = ImGui::GetMainViewport()->Size;

    const float pianoHeight = 120.0f;
    const float blackKeyHeight = 75.0f;
    const float pianoTop = viewportSize.y - pianoHeight;

    const float whiteKeyWidth = viewportSize.x / WHITE_COUNT;
    const float blackKeyWidth = whiteKeyWidth * 0.6f;

    // First draw white keys, then draw black over the white keys
    int whiteKeyIndex = 0;
    for (int midi = MIDI_LOW; midi <= MIDI_HIGH; midi++) {
        int pitchClass = midi % 12;
        if (IS_BLACK[pitchClass]) continue;

        float keyLeft = whiteKeyIndex * whiteKeyWidth;
        ImU32 keyColor = WHITE_KEY_COLOR;

        bool held = noteTracker.isNoteDown(midi);
        bool expected = expectedPCs[pitchClass];

        if (held && expected)
            keyColor = VALID_NOTE_COLOR;
        else if (held && !expected)
            keyColor = INVALID_NOTE_COLOR;
        else if (!held && recommendedNotes[midi] && showRecommendedNotes)
            keyColor = RECOMMENDED_NOTE_COLOR;

        drawList->AddRectFilled({keyLeft, pianoTop}, {keyLeft + whiteKeyWidth - 1, viewportSize.y}, keyColor);
        drawList->AddRect({keyLeft, pianoTop}, {keyLeft + whiteKeyWidth - 1, viewportSize.y}, IM_COL32(0, 0, 0, 255));
        whiteKeyIndex++;
    }

    // Black keys
    whiteKeyIndex = 0;
    for (int midi = MIDI_LOW; midi <= MIDI_HIGH; midi++) {
        int pitchClass = midi % 12;
        if (!IS_BLACK[pitchClass]) { whiteKeyIndex++; continue; }

        float keyLeft = whiteKeyIndex * whiteKeyWidth - blackKeyWidth / 2.0f;
        ImU32 keyColor = BLACK_KEY_COLOR;

        bool held = noteTracker.isNoteDown(midi);
        bool expected = expectedPCs[pitchClass];

        if (held && expected)
            keyColor = VALID_NOTE_COLOR;
        else if (held && !expected)
            keyColor = INVALID_NOTE_COLOR;
        else if (!held && recommendedNotes[midi] && showRecommendedNotes)
            keyColor = RECOMMENDED_NOTE_COLOR;

        drawList->AddRectFilled({keyLeft, pianoTop}, {keyLeft + blackKeyWidth, pianoTop + blackKeyHeight}, keyColor);
        drawList->AddRect({keyLeft, pianoTop}, {keyLeft + blackKeyWidth, pianoTop + blackKeyHeight}, IM_COL32(0, 0, 0, 255));
    }
}
