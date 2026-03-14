#include "KeybedVisualizer.h"
#include "NoteTracker.h"
#include <cmath>

struct Color { Uint8 r, g, b, a; };

static constexpr Color RECOMMENDED_NOTE_COLOR = {240, 220, 60, 255};
static constexpr Color WHITE_KEY_COLOR = {255, 255, 255, 255};
static constexpr Color BLACK_KEY_COLOR = {20, 20, 20, 255};
static constexpr Color INVALID_NOTE_COLOR = {230, 80, 80, 255};
static constexpr Color VALID_NOTE_COLOR = {64, 230, 64, 255};
static constexpr Color OUTLINE_COLOR = {0, 0, 0, 255};
static constexpr Color STAFF_LINE_COLOR = {120, 120, 135, 255};
static constexpr Color NEUTRAL_NOTE_COLOR = {230, 230, 230, 255};
static constexpr Color CHORD_LABEL_COLOR = {220, 220, 230, 255};

static constexpr float STAFF_STEP = 7.0f;
static constexpr int BASS_BOTTOM = 18;   // G2
static constexpr int BASS_TOP = 26;      // A3
static constexpr int TREBLE_BOTTOM = 30; // E4
static constexpr int TREBLE_TOP = 38;    // F5
static constexpr int PITCH_CLASS_TO_DIATONIC[] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
static constexpr float PI_F = 3.14159265f;

static void setColor(SDL_Renderer *renderer, Color c) {
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
}

static int diatonicStep(int midi) {
    return (midi / 12 - 1) * 7 + PITCH_CLASS_TO_DIATONIC[midi % 12];
}

static void drawFilledEllipse(SDL_Renderer *renderer, float centerX, float centerY,
                               float radiusX, float radiusY) {
    for (float dy = -radiusY; dy <= radiusY; dy += 1.0f) {
        float halfWidth = radiusX * std::sqrt(std::max(0.0f, 1.0f - (dy * dy) / (radiusY * radiusY)));
        SDL_RenderLine(renderer, centerX - halfWidth, centerY + dy, centerX + halfWidth, centerY + dy);
    }
}

static void drawHollowEllipse(SDL_Renderer *renderer, float centerX, float centerY,
                                float radiusX, float radiusY) {
    constexpr int SEGMENTS = 28;
    for (int i = 0; i < SEGMENTS; i++) {
        float angle1 = (float)i / SEGMENTS * 2.0f * PI_F;
        float angle2 = (float)(i + 1) / SEGMENTS * 2.0f * PI_F;
        SDL_RenderLine(renderer, centerX + radiusX * std::cos(angle1), centerY + radiusY * std::sin(angle1),
                                 centerX + radiusX * std::cos(angle2), centerY + radiusY * std::sin(angle2));
    }
}

static void drawSharp(SDL_Renderer *renderer, float centerX, float centerY, float size) {
    float verticalGap = size * 0.22f, verticalHalf = size * 0.7f;
    float horizontalHalf = size * 0.4f, horizontalGap = size * 0.22f, tilt = size * 0.08f;
    SDL_RenderLine(renderer, centerX - verticalGap, centerY - verticalHalf, centerX - verticalGap, centerY + verticalHalf);
    SDL_RenderLine(renderer, centerX + verticalGap, centerY - verticalHalf, centerX + verticalGap, centerY + verticalHalf);
    SDL_RenderLine(renderer, centerX - horizontalHalf, centerY - horizontalGap + tilt, centerX + horizontalHalf, centerY - horizontalGap - tilt);
    SDL_RenderLine(renderer, centerX - horizontalHalf, centerY + horizontalGap + tilt, centerX + horizontalHalf, centerY + horizontalGap - tilt);
}

void KeybedVisualizer::drawNotation(SDL_Renderer *renderer,
                                     const NoteTracker &noteTracker,
                                     const std::array<bool, 12> &expectedPitchClasses,
                                     const std::array<bool, 128> &recommendedNotes,
                                     const std::string &chordLabel,
                                     int outputWidth,
                                     float whiteKeyWidth,
                                     float pianoTop) {
    const float gap = 15.0f;
    const float bassBottomY = pianoTop - gap;

    auto yFor = [&](int step) -> float {
        return bassBottomY - (step - BASS_BOTTOM) * STAFF_STEP;
    };

    // Staff lines
    setColor(renderer, STAFF_LINE_COLOR);
    for (int s = BASS_BOTTOM; s <= BASS_TOP; s += 2)
        SDL_RenderLine(renderer, 0, yFor(s), (float)outputWidth, yFor(s));
    for (int s = TREBLE_BOTTOM; s <= TREBLE_TOP; s += 2)
        SDL_RenderLine(renderer, 0, yFor(s), (float)outputWidth, yFor(s));

    // Precompute x centers for notes in keybed range
    float noteCenterX[MIDI_HIGH + 1] = {};
    int whiteIndex = 0;
    for (int m = MIDI_LOW; m <= MIDI_HIGH; m++) {
        if (!IS_BLACK[m % 12]) {
            noteCenterX[m] = whiteIndex * whiteKeyWidth + whiteKeyWidth * 0.5f;
            whiteIndex++;
        } else {
            noteCenterX[m] = whiteIndex * whiteKeyWidth;
        }
    }

    const float noteRadiusX = STAFF_STEP * 1.0f;
    const float noteRadiusY = STAFF_STEP * 0.48f;
    const float ledgerHalfWidth = noteRadiusX * 1.4f;
    const float sharpOffset = noteRadiusX + STAFF_STEP * 0.6f;

    auto drawLedgers = [&](int step, float cx) {
        setColor(renderer, STAFF_LINE_COLOR);
        for (int s = TREBLE_TOP + 2; s <= step; s += 2)
            SDL_RenderLine(renderer, cx - ledgerHalfWidth, yFor(s),
                           cx + ledgerHalfWidth, yFor(s));
        if (step == 28)
            SDL_RenderLine(renderer, cx - ledgerHalfWidth, yFor(28),
                           cx + ledgerHalfWidth, yFor(28));
        for (int s = BASS_BOTTOM - 2; s >= step; s -= 2)
            SDL_RenderLine(renderer, cx - ledgerHalfWidth, yFor(s),
                           cx + ledgerHalfWidth, yFor(s));
    };

    bool hasExpected = false;
    for (bool b : expectedPitchClasses)
        if (b) { hasExpected = true; break; }

    // Expected chord: stacked at a fixed x position
    const float chordX = 50.0f;

    for (int midi = 0; midi < 128; midi++) {
        if (!recommendedNotes[midi]) continue;
        int step = diatonicStep(midi);
        float cy = yFor(step);
        drawLedgers(step, chordX);
        setColor(renderer, RECOMMENDED_NOTE_COLOR);
        drawHollowEllipse(renderer, chordX, cy, noteRadiusX, noteRadiusY);
        if (IS_BLACK[midi % 12])
            drawSharp(renderer, chordX - sharpOffset, cy, STAFF_STEP);
    }

    // Chord name above the treble staff
    if (!chordLabel.empty()) {
        float textScale = 3.0f;
        float textY = yFor(TREBLE_TOP) - 45.0f;
        float textX = chordX - noteRadiusX;

        setColor(renderer, CHORD_LABEL_COLOR);
        SDL_SetRenderScale(renderer, textScale, textScale);
        float scaledX = textX / textScale;
        float scaledY = textY / textScale;
        SDL_RenderDebugText(renderer, scaledX, scaledY, chordLabel.c_str());
        SDL_RenderDebugText(renderer, scaledX + 0.34f, scaledY, chordLabel.c_str());
        SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    }

    // Held notes (filled noteheads above their keys)
    for (int midi = MIDI_LOW; midi <= MIDI_HIGH; midi++) {
        if (!noteTracker.isNoteDown(midi)) continue;
        int step = diatonicStep(midi);
        int pitchClass = midi % 12;
        float cx = noteCenterX[midi], cy = yFor(step);
        drawLedgers(step, cx);
        Color noteColor = hasExpected
            ? (expectedPitchClasses[pitchClass] ? VALID_NOTE_COLOR : INVALID_NOTE_COLOR)
            : NEUTRAL_NOTE_COLOR;
        setColor(renderer, noteColor);
        drawFilledEllipse(renderer, cx, cy, noteRadiusX, noteRadiusY);
        if (IS_BLACK[pitchClass])
            drawSharp(renderer, cx - sharpOffset, cy, STAFF_STEP);
    }
}

void KeybedVisualizer::draw(SDL_Renderer *renderer,
                            const NoteTracker &noteTracker,
                            const std::array<bool, 12> &expectedPitchClasses,
                            const std::array<bool, 128> &recommendedNotes,
                            bool showRecommendedNotes,
                            const std::string &chordLabel) {

    int outputWidth, outputHeight;
    SDL_GetCurrentRenderOutputSize(renderer, &outputWidth, &outputHeight);

    const float pianoHeight = 120.0f;
    const float blackKeyHeight = 75.0f;
    const float pianoTop = outputHeight - pianoHeight;

    const float whiteKeyWidth = static_cast<float>(outputWidth) / WHITE_COUNT;
    const float blackKeyWidth = whiteKeyWidth * 0.6f;

    drawNotation(renderer, noteTracker, expectedPitchClasses, recommendedNotes,
                 chordLabel, outputWidth, whiteKeyWidth, pianoTop);

    // First draw white keys, then draw black over the white keys
    int whiteKeyIndex = 0;
    for (int midi = MIDI_LOW; midi <= MIDI_HIGH; midi++) {
        int pitchClass = midi % 12;
        if (IS_BLACK[pitchClass]) continue;

        float keyLeft = whiteKeyIndex * whiteKeyWidth;
        Color keyColor = WHITE_KEY_COLOR;

        bool held = noteTracker.isNoteDown(midi);
        bool expected = expectedPitchClasses[pitchClass];

        if (held && expected)
            keyColor = VALID_NOTE_COLOR;
        else if (held && !expected)
            keyColor = INVALID_NOTE_COLOR;
        else if (!held && recommendedNotes[midi] && showRecommendedNotes)
            keyColor = RECOMMENDED_NOTE_COLOR;

        SDL_FRect rect = {keyLeft, pianoTop, whiteKeyWidth - 1, pianoHeight};
        setColor(renderer, keyColor);
        SDL_RenderFillRect(renderer, &rect);
        setColor(renderer, OUTLINE_COLOR);
        SDL_RenderRect(renderer, &rect);
        whiteKeyIndex++;
    }

    // Black keys
    whiteKeyIndex = 0;
    for (int midi = MIDI_LOW; midi <= MIDI_HIGH; midi++) {
        int pitchClass = midi % 12;
        if (!IS_BLACK[pitchClass]) { whiteKeyIndex++; continue; }

        float keyLeft = whiteKeyIndex * whiteKeyWidth - blackKeyWidth / 2.0f;
        Color keyColor = BLACK_KEY_COLOR;

        bool held = noteTracker.isNoteDown(midi);
        bool expected = expectedPitchClasses[pitchClass];

        if (held && expected)
            keyColor = VALID_NOTE_COLOR;
        else if (held && !expected)
            keyColor = INVALID_NOTE_COLOR;
        else if (!held && recommendedNotes[midi] && showRecommendedNotes)
            keyColor = RECOMMENDED_NOTE_COLOR;

        SDL_FRect rect = {keyLeft, pianoTop, blackKeyWidth, blackKeyHeight};
        setColor(renderer, keyColor);
        SDL_RenderFillRect(renderer, &rect);
        setColor(renderer, OUTLINE_COLOR);
        SDL_RenderRect(renderer, &rect);
    }
}
