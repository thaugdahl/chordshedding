#include "NoteTracker.h"
#include <gtest/gtest.h>

static MidiEvent noteOn(uint8_t note, uint8_t velocity = 100, uint8_t channel = 0) {
    return MidiEvent{0, MidiEvent::NoteOn{channel, note, velocity}};
}

static MidiEvent noteOff(uint8_t note, uint8_t channel = 0) {
    return MidiEvent{0, MidiEvent::NoteOff{channel, note, 0}};
}

TEST(NoteTracker, FreshTrackerAllNotesOff) {
    NoteTracker t;
    for (int i = 0; i < 128; i++)
        EXPECT_FALSE(t.isNoteDown(i)) << "note " << i;
}

TEST(NoteTracker, NoteOnSetsDown) {
    NoteTracker t;
    t.processEvent(noteOn(60));
    EXPECT_TRUE(t.isNoteDown(60));
}

TEST(NoteTracker, NoteOffClearsDown) {
    NoteTracker t;
    t.processEvent(noteOn(60));
    t.processEvent(noteOff(60));
    EXPECT_FALSE(t.isNoteDown(60));
}

TEST(NoteTracker, MultipleNotesSimultaneously) {
    NoteTracker t;
    t.processEvent(noteOn(60));
    t.processEvent(noteOn(64));
    t.processEvent(noteOn(67));
    EXPECT_TRUE(t.isNoteDown(60));
    EXPECT_TRUE(t.isNoteDown(64));
    EXPECT_TRUE(t.isNoteDown(67));
    EXPECT_FALSE(t.isNoteDown(62));
}

TEST(NoteTracker, ReleaseOneKeepOthers) {
    NoteTracker t;
    t.processEvent(noteOn(60));
    t.processEvent(noteOn(64));
    t.processEvent(noteOff(60));
    EXPECT_FALSE(t.isNoteDown(60));
    EXPECT_TRUE(t.isNoteDown(64));
}

TEST(NoteTracker, DuplicateNoteOnIsHarmless) {
    NoteTracker t;
    t.processEvent(noteOn(60));
    t.processEvent(noteOn(60));
    EXPECT_TRUE(t.isNoteDown(60));
    t.processEvent(noteOff(60));
    EXPECT_FALSE(t.isNoteDown(60));
}

TEST(NoteTracker, NoteOffWhenAlreadyOffIsHarmless) {
    NoteTracker t;
    t.processEvent(noteOff(60));
    EXPECT_FALSE(t.isNoteDown(60));
}

TEST(NoteTracker, BoundaryNotes) {
    NoteTracker t;
    t.processEvent(noteOn(0));
    t.processEvent(noteOn(127));
    EXPECT_TRUE(t.isNoteDown(0));
    EXPECT_TRUE(t.isNoteDown(127));
}

TEST(NoteTracker, NonNoteEventsIgnored) {
    NoteTracker t;
    t.processEvent(MidiEvent{0, MidiEvent::ControlChange{0, 64, 127}});
    t.processEvent(MidiEvent{0, MidiEvent::PitchBend{0, 1000}});
    t.processEvent(MidiEvent{0, MidiEvent::ProgramChange{0, 5}});
    t.processEvent(MidiEvent{0, MidiEvent::Clock{}});
    for (int i = 0; i < 128; i++)
        EXPECT_FALSE(t.isNoteDown(i));
}

TEST(NoteTracker, DifferentChannelsSameNote) {
    NoteTracker t;
    t.processEvent(noteOn(60, 100, 0));
    t.processEvent(noteOn(60, 100, 1));
    EXPECT_TRUE(t.isNoteDown(60));
    // NoteOff on channel 0 still clears (tracker is channel-agnostic)
    t.processEvent(noteOff(60, 0));
    EXPECT_FALSE(t.isNoteDown(60));
}

TEST(NoteTracker, AllNotesOnAndOff) {
    NoteTracker t;
    for (int i = 0; i < 128; i++)
        t.processEvent(noteOn(i));
    for (int i = 0; i < 128; i++)
        EXPECT_TRUE(t.isNoteDown(i)) << "note " << i;
    for (int i = 0; i < 128; i++)
        t.processEvent(noteOff(i));
    for (int i = 0; i < 128; i++)
        EXPECT_FALSE(t.isNoteDown(i)) << "note " << i;
}
