#include "ChordChecker.h"
#include "ChordModel.h"
#include "NoteTracker.h"
#include <gtest/gtest.h>

static void pressNote(NoteTracker &t, uint8_t note) {
    t.processEvent(MidiEvent{0, MidiEvent::NoteOn{0, note, 100}});
}

static void releaseNote(NoteTracker &t, uint8_t note) {
    t.processEvent(MidiEvent{0, MidiEvent::NoteOff{0, note, 0}});
}

// --- Basic correctness ---

TEST(ChordChecker, CorrectChordIsCorrect) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C major: C3 E3 G3
    for (auto n : notes) pressNote(t, n);

    auto result = checkChord(notes, t, 0);
    EXPECT_TRUE(result.anyHeld);
    EXPECT_TRUE(result.correct);
}

TEST(ChordChecker, NoNotesHeldIsNotCorrect) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0);

    auto result = checkChord(notes, t, 0);
    EXPECT_FALSE(result.anyHeld);
    EXPECT_FALSE(result.correct);
}

TEST(ChordChecker, WrongNoteIsNotCorrect) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C E G
    pressNote(t, 48); // C
    pressNote(t, 64); // E
    pressNote(t, 66); // F# instead of G

    auto result = checkChord(notes, t, 0);
    EXPECT_TRUE(result.anyHeld);
    EXPECT_FALSE(result.correct);
}

TEST(ChordChecker, MissingNonTonicNoteIsNotCorrect) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C E G
    pressNote(t, 48); // C
    pressNote(t, 52); // E
    // missing G

    auto result = checkChord(notes, t, 0);
    EXPECT_TRUE(result.anyHeld);
    EXPECT_FALSE(result.correct);
}

// --- Tonic may be omitted ---

TEST(ChordChecker, TonicOmittedStillCorrect) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C E G
    pressNote(t, 52); // E
    pressNote(t, 55); // G

    auto result = checkChord(notes, t, 0);
    EXPECT_TRUE(result.correct);
}

// --- Extra note in upper cluster fails ---

TEST(ChordChecker, ExtraNoteInUpperClusterFails) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C E G
    for (auto n : notes) pressNote(t, n);
    pressNote(t, 50); // D — extra note near the chord

    auto result = checkChord(notes, t, 0);
    EXPECT_FALSE(result.correct);
}

// --- Bass zone exemption ---

TEST(ChordChecker, BassNoteExemptFromChecks) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C3 E3 G3, cluster bottom = 48
    for (auto n : notes) pressNote(t, n);
    // Note more than 1 octave below cluster bottom is in bass zone
    pressNote(t, 35); // B1, which is > 12 below 48 → bass zone

    auto result = checkChord(notes, t, 0);
    EXPECT_TRUE(result.correct);
}

TEST(ChordChecker, NoteJustOutsideBassZoneFails) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // cluster bottom = 48
    for (auto n : notes) pressNote(t, n);
    // Note within 1 octave of cluster bottom is NOT bass-exempt
    pressNote(t, 38); // D2, which is 48-38=10 semitones below, within the octave

    auto result = checkChord(notes, t, 0);
    EXPECT_FALSE(result.correct);
}

// --- Different chord types ---

TEST(ChordChecker, MinorChordCorrect) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[1], 48, 0); // C minor: C Eb G
    for (auto n : notes) pressNote(t, n);

    auto result = checkChord(notes, t, 0);
    EXPECT_TRUE(result.correct);
}

TEST(ChordChecker, SeventhChordCorrect) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[6], 48, 0); // Cmaj7: C E G B
    for (auto n : notes) pressNote(t, n);

    auto result = checkChord(notes, t, 0);
    EXPECT_TRUE(result.correct);
}

// --- Inversions ---

TEST(ChordChecker, FirstInversionCorrect) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 1); // C major 1st inv: E G C
    for (auto n : notes) pressNote(t, n);

    auto result = checkChord(notes, t, 0);
    EXPECT_TRUE(result.correct);
}

// --- Any octave is accepted ---

TEST(ChordChecker, CorrectPitchClassesDifferentOctave) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C3 E3 G3
    // Play the right pitch classes but an octave higher
    pressNote(t, 60); // C4
    pressNote(t, 64); // E4
    pressNote(t, 67); // G4

    auto result = checkChord(notes, t, 0);
    EXPECT_TRUE(result.correct);
}

// --- expectedPCs populated correctly ---

TEST(ChordChecker, ExpectedPCsPopulated) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C E G
    auto result = checkChord(notes, t, 0);

    EXPECT_TRUE(result.expectedPCs[0]);  // C
    EXPECT_TRUE(result.expectedPCs[4]);  // E
    EXPECT_TRUE(result.expectedPCs[7]);  // G
    EXPECT_FALSE(result.expectedPCs[1]);
    EXPECT_FALSE(result.expectedPCs[2]);
    EXPECT_FALSE(result.expectedPCs[3]);
}

// --- heldPCs populated correctly ---

TEST(ChordChecker, HeldPCsPopulated) {
    NoteTracker t;
    pressNote(t, 60); // C
    pressNote(t, 62); // D

    auto notes = buildChord(CHORD_TYPES[0], 48, 0);
    auto result = checkChord(notes, t, 0);

    EXPECT_TRUE(result.heldPCs[0]);  // C
    EXPECT_TRUE(result.heldPCs[2]);  // D
    EXPECT_FALSE(result.heldPCs[4]); // E not held
}

// --- Release and re-check ---

TEST(ChordChecker, ReleaseAndRecheck) {
    NoteTracker t;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0);
    for (auto n : notes) pressNote(t, n);
    EXPECT_TRUE(checkChord(notes, t, 0).correct);

    for (auto n : notes) releaseNote(t, n);
    auto result = checkChord(notes, t, 0);
    EXPECT_FALSE(result.anyHeld);
    EXPECT_FALSE(result.correct);
}
