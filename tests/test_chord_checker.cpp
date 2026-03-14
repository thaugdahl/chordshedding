#include "ChordChecker.h"
#include "ChordModel.h"
#include "NoteTracker.h"
#include <gtest/gtest.h>

static void pressNote(NoteTracker &tracker, uint8_t note) {
    tracker.processEvent(MidiEvent{0, MidiEvent::NoteOn{0, note, 100}});
}

static void releaseNote(NoteTracker &tracker, uint8_t note) {
    tracker.processEvent(MidiEvent{0, MidiEvent::NoteOff{0, note, 0}});
}

// --- Basic correctness ---

TEST(ChordChecker, CorrectChordIsCorrect) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C major: C3 E3 G3
    for (auto n : notes) pressNote(tracker,n);

    auto result = checkChord(notes, tracker,0);
    EXPECT_TRUE(result.anyHeld);
    EXPECT_TRUE(result.correct);
}

TEST(ChordChecker, NoNotesHeldIsNotCorrect) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0);

    auto result = checkChord(notes, tracker,0);
    EXPECT_FALSE(result.anyHeld);
    EXPECT_FALSE(result.correct);
}

TEST(ChordChecker, WrongNoteIsNotCorrect) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C E G
    pressNote(tracker,48); // C
    pressNote(tracker,64); // E
    pressNote(tracker,66); // F# instead of G

    auto result = checkChord(notes, tracker,0);
    EXPECT_TRUE(result.anyHeld);
    EXPECT_FALSE(result.correct);
}

TEST(ChordChecker, MissingNonTonicNoteIsNotCorrect) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C E G
    pressNote(tracker,48); // C
    pressNote(tracker,52); // E
    // missing G

    auto result = checkChord(notes, tracker,0);
    EXPECT_TRUE(result.anyHeld);
    EXPECT_FALSE(result.correct);
}

// --- Tonic may be omitted ---

TEST(ChordChecker, TonicOmittedStillCorrect) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C E G
    pressNote(tracker,52); // E
    pressNote(tracker,55); // G

    auto result = checkChord(notes, tracker,0);
    EXPECT_TRUE(result.correct);
}

// --- Extra note in upper cluster fails ---

TEST(ChordChecker, ExtraNoteInUpperClusterFails) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C E G
    for (auto n : notes) pressNote(tracker,n);
    pressNote(tracker,50); // D — extra note near the chord

    auto result = checkChord(notes, tracker,0);
    EXPECT_FALSE(result.correct);
}

// --- Bass zone exemption ---

TEST(ChordChecker, BassNoteExemptFromChecks) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C3 E3 G3, cluster bottom = 48
    for (auto n : notes) pressNote(tracker,n);
    // Note more than 1 octave below cluster bottom is in bass zone
    pressNote(tracker,35); // B1, which is > 12 below 48 → bass zone

    auto result = checkChord(notes, tracker,0);
    EXPECT_TRUE(result.correct);
}

TEST(ChordChecker, NoteJustOutsideBassZoneFails) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // cluster bottom = 48
    for (auto n : notes) pressNote(tracker,n);
    // Note within 1 octave of cluster bottom is NOT bass-exempt
    pressNote(tracker,38); // D2, which is 48-38=10 semitones below, within the octave

    auto result = checkChord(notes, tracker,0);
    EXPECT_FALSE(result.correct);
}

// --- Different chord types ---

TEST(ChordChecker, MinorChordCorrect) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[1], 48, 0); // C minor: C Eb G
    for (auto n : notes) pressNote(tracker,n);

    auto result = checkChord(notes, tracker,0);
    EXPECT_TRUE(result.correct);
}

TEST(ChordChecker, SeventhChordCorrect) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[6], 48, 0); // Cmaj7: C E G B
    for (auto n : notes) pressNote(tracker,n);

    auto result = checkChord(notes, tracker,0);
    EXPECT_TRUE(result.correct);
}

// --- Inversions ---

TEST(ChordChecker, FirstInversionCorrect) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 1); // C major 1st inv: E G C
    for (auto n : notes) pressNote(tracker,n);

    auto result = checkChord(notes, tracker,0);
    EXPECT_TRUE(result.correct);
}

// --- Any octave is accepted ---

TEST(ChordChecker, CorrectPitchClassesDifferentOctave) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C3 E3 G3
    // Play the right pitch classes but an octave higher
    pressNote(tracker,60); // C4
    pressNote(tracker,64); // E4
    pressNote(tracker,67); // G4

    auto result = checkChord(notes, tracker,0);
    EXPECT_TRUE(result.correct);
}

// --- expectedPitchClasses populated correctly ---

TEST(ChordChecker, ExpectedPCsPopulated) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0); // C E G
    auto result = checkChord(notes, tracker,0);

    EXPECT_TRUE(result.expectedPitchClasses[0]);  // C
    EXPECT_TRUE(result.expectedPitchClasses[4]);  // E
    EXPECT_TRUE(result.expectedPitchClasses[7]);  // G
    EXPECT_FALSE(result.expectedPitchClasses[1]);
    EXPECT_FALSE(result.expectedPitchClasses[2]);
    EXPECT_FALSE(result.expectedPitchClasses[3]);
}

// --- heldPitchClasses populated correctly ---

TEST(ChordChecker, HeldPCsPopulated) {
    NoteTracker tracker;
    pressNote(tracker,60); // C
    pressNote(tracker,62); // D

    auto notes = buildChord(CHORD_TYPES[0], 48, 0);
    auto result = checkChord(notes, tracker,0);

    EXPECT_TRUE(result.heldPitchClasses[0]);  // C
    EXPECT_TRUE(result.heldPitchClasses[2]);  // D
    EXPECT_FALSE(result.heldPitchClasses[4]); // E not held
}

// --- Release and re-check ---

TEST(ChordChecker, ReleaseAndRecheck) {
    NoteTracker tracker;
    auto notes = buildChord(CHORD_TYPES[0], 48, 0);
    for (auto n : notes) pressNote(tracker,n);
    EXPECT_TRUE(checkChord(notes, tracker,0).correct);

    for (auto n : notes) releaseNote(tracker,n);
    auto result = checkChord(notes, tracker,0);
    EXPECT_FALSE(result.anyHeld);
    EXPECT_FALSE(result.correct);
}
