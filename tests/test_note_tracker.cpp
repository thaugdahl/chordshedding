#include "NoteTracker.h"
#include <gtest/gtest.h>

static MidiEvent noteOn(uint8_t note, uint8_t velocity = 100, uint8_t channel = 0) {
    return MidiEvent{0, MidiEvent::NoteOn{channel, note, velocity}};
}

static MidiEvent noteOff(uint8_t note, uint8_t channel = 0) {
    return MidiEvent{0, MidiEvent::NoteOff{channel, note, 0}};
}

TEST(NoteTracker, FreshTrackerAllNotesOff) {
    NoteTracker tracker;
    for (int i = 0; i < 128; i++)
        EXPECT_FALSE(tracker.isNoteDown(i)) << "note " << i;
}

TEST(NoteTracker, NoteOnSetsDown) {
    NoteTracker tracker;
    tracker.processEvent(noteOn(60));
    EXPECT_TRUE(tracker.isNoteDown(60));
}

TEST(NoteTracker, NoteOffClearsDown) {
    NoteTracker tracker;
    tracker.processEvent(noteOn(60));
    tracker.processEvent(noteOff(60));
    EXPECT_FALSE(tracker.isNoteDown(60));
}

TEST(NoteTracker, MultipleNotesSimultaneously) {
    NoteTracker tracker;
    tracker.processEvent(noteOn(60));
    tracker.processEvent(noteOn(64));
    tracker.processEvent(noteOn(67));
    EXPECT_TRUE(tracker.isNoteDown(60));
    EXPECT_TRUE(tracker.isNoteDown(64));
    EXPECT_TRUE(tracker.isNoteDown(67));
    EXPECT_FALSE(tracker.isNoteDown(62));
}

TEST(NoteTracker, ReleaseOneKeepOthers) {
    NoteTracker tracker;
    tracker.processEvent(noteOn(60));
    tracker.processEvent(noteOn(64));
    tracker.processEvent(noteOff(60));
    EXPECT_FALSE(tracker.isNoteDown(60));
    EXPECT_TRUE(tracker.isNoteDown(64));
}

TEST(NoteTracker, DuplicateNoteOnIsHarmless) {
    NoteTracker tracker;
    tracker.processEvent(noteOn(60));
    tracker.processEvent(noteOn(60));
    EXPECT_TRUE(tracker.isNoteDown(60));
    tracker.processEvent(noteOff(60));
    EXPECT_FALSE(tracker.isNoteDown(60));
}

TEST(NoteTracker, NoteOffWhenAlreadyOffIsHarmless) {
    NoteTracker tracker;
    tracker.processEvent(noteOff(60));
    EXPECT_FALSE(tracker.isNoteDown(60));
}

TEST(NoteTracker, BoundaryNotes) {
    NoteTracker tracker;
    tracker.processEvent(noteOn(0));
    tracker.processEvent(noteOn(127));
    EXPECT_TRUE(tracker.isNoteDown(0));
    EXPECT_TRUE(tracker.isNoteDown(127));
}

TEST(NoteTracker, NonNoteEventsIgnored) {
    NoteTracker tracker;
    tracker.processEvent(MidiEvent{0, MidiEvent::ControlChange{0, 64, 127}});
    tracker.processEvent(MidiEvent{0, MidiEvent::PitchBend{0, 1000}});
    tracker.processEvent(MidiEvent{0, MidiEvent::ProgramChange{0, 5}});
    tracker.processEvent(MidiEvent{0, MidiEvent::Clock{}});
    for (int i = 0; i < 128; i++)
        EXPECT_FALSE(tracker.isNoteDown(i));
}

TEST(NoteTracker, DifferentChannelsSameNote) {
    NoteTracker tracker;
    tracker.processEvent(noteOn(60, 100, 0));
    tracker.processEvent(noteOn(60, 100, 1));
    EXPECT_TRUE(tracker.isNoteDown(60));
    // NoteOff on channel 0 still clears (tracker is channel-agnostic)
    tracker.processEvent(noteOff(60, 0));
    EXPECT_FALSE(tracker.isNoteDown(60));
}

TEST(NoteTracker, AllNotesOnAndOff) {
    NoteTracker tracker;
    for (int i = 0; i < 128; i++)
        tracker.processEvent(noteOn(i));
    for (int i = 0; i < 128; i++)
        EXPECT_TRUE(tracker.isNoteDown(i)) << "note " << i;
    for (int i = 0; i < 128; i++)
        tracker.processEvent(noteOff(i));
    for (int i = 0; i < 128; i++)
        EXPECT_FALSE(tracker.isNoteDown(i)) << "note " << i;
}
