#include "ChordModel.h"
#include <gtest/gtest.h>

// --- Root position triads ---

TEST(ChordModel, MajorRootPosition) {
    auto notes = buildChord(CHORD_TYPES[0], 60, 0); // C major at C4
    ASSERT_EQ(notes.size(), 3u);
    EXPECT_EQ(notes[0], 60); // C
    EXPECT_EQ(notes[1], 64); // E
    EXPECT_EQ(notes[2], 67); // G
}

TEST(ChordModel, MinorRootPosition) {
    auto notes = buildChord(CHORD_TYPES[1], 60, 0); // C minor
    ASSERT_EQ(notes.size(), 3u);
    EXPECT_EQ(notes[0], 60); // C
    EXPECT_EQ(notes[1], 63); // Eb
    EXPECT_EQ(notes[2], 67); // G
}

TEST(ChordModel, DiminishedRootPosition) {
    auto notes = buildChord(CHORD_TYPES[2], 60, 0);
    ASSERT_EQ(notes.size(), 3u);
    EXPECT_EQ(notes[0], 60);
    EXPECT_EQ(notes[1], 63);
    EXPECT_EQ(notes[2], 66);
}

TEST(ChordModel, AugmentedRootPosition) {
    auto notes = buildChord(CHORD_TYPES[3], 60, 0);
    ASSERT_EQ(notes.size(), 3u);
    EXPECT_EQ(notes[0], 60);
    EXPECT_EQ(notes[1], 64);
    EXPECT_EQ(notes[2], 68);
}

TEST(ChordModel, Sus2RootPosition) {
    auto notes = buildChord(CHORD_TYPES[4], 60, 0);
    ASSERT_EQ(notes.size(), 3u);
    EXPECT_EQ(notes[0], 60);
    EXPECT_EQ(notes[1], 62);
    EXPECT_EQ(notes[2], 67);
}

TEST(ChordModel, Sus4RootPosition) {
    auto notes = buildChord(CHORD_TYPES[5], 60, 0);
    ASSERT_EQ(notes.size(), 3u);
    EXPECT_EQ(notes[0], 60);
    EXPECT_EQ(notes[1], 65);
    EXPECT_EQ(notes[2], 67);
}

// --- Seventh chords root position ---

TEST(ChordModel, Major7RootPosition) {
    auto notes = buildChord(CHORD_TYPES[6], 60, 0);
    ASSERT_EQ(notes.size(), 4u);
    EXPECT_EQ(notes[0], 60);
    EXPECT_EQ(notes[1], 64);
    EXPECT_EQ(notes[2], 67);
    EXPECT_EQ(notes[3], 71);
}

TEST(ChordModel, Dominant7RootPosition) {
    auto notes = buildChord(CHORD_TYPES[7], 60, 0);
    ASSERT_EQ(notes.size(), 4u);
    EXPECT_EQ(notes[0], 60);
    EXPECT_EQ(notes[1], 64);
    EXPECT_EQ(notes[2], 67);
    EXPECT_EQ(notes[3], 70);
}

// --- Inversions ---

TEST(ChordModel, MajorFirstInversion) {
    // C major 1st inv: E4 G4 C5
    auto notes = buildChord(CHORD_TYPES[0], 60, 1);
    ASSERT_EQ(notes.size(), 3u);
    EXPECT_EQ(notes[0], 64); // E
    EXPECT_EQ(notes[1], 67); // G
    EXPECT_EQ(notes[2], 72); // C+12
}

TEST(ChordModel, MajorSecondInversion) {
    // C major 2nd inv: G4 C5 E5
    auto notes = buildChord(CHORD_TYPES[0], 60, 2);
    ASSERT_EQ(notes.size(), 3u);
    EXPECT_EQ(notes[0], 67); // G
    EXPECT_EQ(notes[1], 72); // C+12
    EXPECT_EQ(notes[2], 76); // E+12
}

TEST(ChordModel, SeventhChordThirdInversion) {
    // C Major7 3rd inv: B4 C5 E5 G5
    auto notes = buildChord(CHORD_TYPES[6], 60, 3);
    ASSERT_EQ(notes.size(), 4u);
    EXPECT_EQ(notes[0], 71); // B
    EXPECT_EQ(notes[1], 72); // C+12
    EXPECT_EQ(notes[2], 76); // E+12
    EXPECT_EQ(notes[3], 79); // G+12
}

// --- Inversion wraps modulo chord size ---

TEST(ChordModel, InversionWraps) {
    // Inversion 3 on a triad wraps to inversion 0
    auto root = buildChord(CHORD_TYPES[0], 60, 0);
    auto wrapped = buildChord(CHORD_TYPES[0], 60, 3);
    EXPECT_EQ(root, wrapped);
}

// --- Different tonics ---

TEST(ChordModel, DifferentTonic) {
    // D major at D4 (MIDI 62): D4 F#4 A4
    auto notes = buildChord(CHORD_TYPES[0], 62, 0);
    ASSERT_EQ(notes.size(), 3u);
    EXPECT_EQ(notes[0], 62); // D
    EXPECT_EQ(notes[1], 66); // F#
    EXPECT_EQ(notes[2], 69); // A
}

// --- Empty chord type ---

TEST(ChordModel, EmptyChordReturnsEmpty) {
    ChordType empty{"Empty", {}};
    auto notes = buildChord(empty, 60, 0);
    EXPECT_TRUE(notes.empty());
}

// --- All chord types produce correct note count ---

TEST(ChordModel, AllChordTypesCorrectSize) {
    for (int i = 0; i < CHORD_TYPE_COUNT; i++) {
        auto notes = buildChord(CHORD_TYPES[i], 60, 0);
        EXPECT_EQ(notes.size(), CHORD_TYPES[i].intervals.size())
            << "chord type: " << CHORD_TYPES[i].name;
    }
}

// --- Root position notes are ascending ---

TEST(ChordModel, RootPositionAscending) {
    for (int i = 0; i < CHORD_TYPE_COUNT; i++) {
        auto notes = buildChord(CHORD_TYPES[i], 60, 0);
        for (size_t j = 1; j < notes.size(); j++) {
            EXPECT_GT(notes[j], notes[j - 1])
                << "chord type: " << CHORD_TYPES[i].name;
        }
    }
}

// --- Inversions are ascending ---

TEST(ChordModel, InversionsAscending) {
    for (int i = 0; i < CHORD_TYPE_COUNT; i++) {
        int maxInversion = (int)CHORD_TYPES[i].intervals.size() - 1;
        for (int inv = 0; inv <= maxInversion; inv++) {
            auto notes = buildChord(CHORD_TYPES[i], 48, inv);
            for (size_t j = 1; j < notes.size(); j++) {
                EXPECT_GT(notes[j], notes[j - 1])
                    << CHORD_TYPES[i].name << " inv " << inv;
            }
        }
    }
}
