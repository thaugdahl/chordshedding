#include "MidiParser.h"
#include <gtest/gtest.h>

static uint32_t raw(uint8_t status, uint8_t data1 = 0, uint8_t data2 = 0) {
    return status | (data1 << 8) | (data2 << 16);
}

// --- Note On ---

TEST(MidiParser, NoteOnBasic) {
    auto event = parseMidiEvent(raw(0x90, 60, 100));
    ASSERT_TRUE(event.has_value());
    auto &on = std::get<MidiEvent::NoteOn>(event->data);
    EXPECT_EQ(on.channel, 0);
    EXPECT_EQ(on.note, 60);
    EXPECT_EQ(on.velocity, 100);
}

TEST(MidiParser, NoteOnChannel15) {
    auto event = parseMidiEvent(raw(0x9F, 72, 127));
    ASSERT_TRUE(event.has_value());
    auto &on = std::get<MidiEvent::NoteOn>(event->data);
    EXPECT_EQ(on.channel, 15);
    EXPECT_EQ(on.note, 72);
    EXPECT_EQ(on.velocity, 127);
}

TEST(MidiParser, NoteOnMinNote) {
    auto event = parseMidiEvent(raw(0x90, 0, 64));
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(std::get<MidiEvent::NoteOn>(event->data).note, 0);
}

TEST(MidiParser, NoteOnMaxNote) {
    auto event = parseMidiEvent(raw(0x90, 127, 64));
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(std::get<MidiEvent::NoteOn>(event->data).note, 127);
}

// --- Note On with velocity 0 → Note Off ---

TEST(MidiParser, NoteOnVelocityZeroIsNoteOff) {
    auto event = parseMidiEvent(raw(0x90, 60, 0));
    ASSERT_TRUE(event.has_value());
    auto &off = std::get<MidiEvent::NoteOff>(event->data);
    EXPECT_EQ(off.channel, 0);
    EXPECT_EQ(off.note, 60);
    EXPECT_EQ(off.velocity, 0);
}

// --- Note Off ---

TEST(MidiParser, NoteOffBasic) {
    auto event = parseMidiEvent(raw(0x80, 60, 64));
    ASSERT_TRUE(event.has_value());
    auto &off = std::get<MidiEvent::NoteOff>(event->data);
    EXPECT_EQ(off.channel, 0);
    EXPECT_EQ(off.note, 60);
    EXPECT_EQ(off.velocity, 64);
}

TEST(MidiParser, NoteOffChannel7) {
    auto event = parseMidiEvent(raw(0x87, 48, 0));
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(std::get<MidiEvent::NoteOff>(event->data).channel, 7);
}

// --- Control Change ---

TEST(MidiParser, ControlChange) {
    auto event = parseMidiEvent(raw(0xB0, 64, 127));
    ASSERT_TRUE(event.has_value());
    auto &cc = std::get<MidiEvent::ControlChange>(event->data);
    EXPECT_EQ(cc.channel, 0);
    EXPECT_EQ(cc.controller, 64);
    EXPECT_EQ(cc.value, 127);
}

TEST(MidiParser, ControlChangeChannel5) {
    auto event = parseMidiEvent(raw(0xB5, 1, 64));
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(std::get<MidiEvent::ControlChange>(event->data).channel, 5);
}

// --- Program Change ---

TEST(MidiParser, ProgramChange) {
    auto event = parseMidiEvent(raw(0xC0, 42));
    ASSERT_TRUE(event.has_value());
    auto &pc = std::get<MidiEvent::ProgramChange>(event->data);
    EXPECT_EQ(pc.channel, 0);
    EXPECT_EQ(pc.program, 42);
}

// --- Channel Aftertouch ---

TEST(MidiParser, Aftertouch) {
    auto event = parseMidiEvent(raw(0xD0, 100));
    ASSERT_TRUE(event.has_value());
    auto &at = std::get<MidiEvent::Aftertouch>(event->data);
    EXPECT_EQ(at.channel, 0);
    EXPECT_EQ(at.pressure, 100);
}

// --- Poly Aftertouch ---

TEST(MidiParser, PolyAftertouch) {
    auto event = parseMidiEvent(raw(0xA0, 60, 80));
    ASSERT_TRUE(event.has_value());
    auto &pa = std::get<MidiEvent::PolyAftertouch>(event->data);
    EXPECT_EQ(pa.channel, 0);
    EXPECT_EQ(pa.note, 60);
    EXPECT_EQ(pa.pressure, 80);
}

// --- Pitch Bend ---

TEST(MidiParser, PitchBendCenter) {
    // Center: LSB=0, MSB=64 → (64 << 7 | 0) - 8192 = 8192 - 8192 = 0
    auto event = parseMidiEvent(raw(0xE0, 0, 64));
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(std::get<MidiEvent::PitchBend>(event->data).value, 0);
}

TEST(MidiParser, PitchBendMin) {
    // Min: LSB=0, MSB=0 → 0 - 8192 = -8192
    auto event = parseMidiEvent(raw(0xE0, 0, 0));
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(std::get<MidiEvent::PitchBend>(event->data).value, -8192);
}

TEST(MidiParser, PitchBendMax) {
    // Max: LSB=127, MSB=127 → (127 << 7 | 127) - 8192 = 16383 - 8192 = 8191
    auto event = parseMidiEvent(raw(0xE0, 127, 127));
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(std::get<MidiEvent::PitchBend>(event->data).value, 8191);
}

TEST(MidiParser, PitchBendChannel) {
    auto event = parseMidiEvent(raw(0xE3, 0, 64));
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(std::get<MidiEvent::PitchBend>(event->data).channel, 3);
}

// --- System Messages ---

TEST(MidiParser, Clock) {
    auto event = parseMidiEvent(raw(0xF8));
    ASSERT_TRUE(event.has_value());
    EXPECT_TRUE(std::holds_alternative<MidiEvent::Clock>(event->data));
}

TEST(MidiParser, ActiveSensing) {
    auto event = parseMidiEvent(raw(0xFE));
    ASSERT_TRUE(event.has_value());
    EXPECT_TRUE(std::holds_alternative<MidiEvent::ActiveSensing>(event->data));
}

TEST(MidiParser, Reset) {
    auto event = parseMidiEvent(raw(0xFF));
    ASSERT_TRUE(event.has_value());
    EXPECT_TRUE(std::holds_alternative<MidiEvent::Reset>(event->data));
}

// --- Returns nullopt ---

TEST(MidiParser, SysExReturnsNullopt) {
    auto event = parseMidiEvent(raw(0xF0, 0x7E, 0x7F));
    EXPECT_FALSE(event.has_value());
}

TEST(MidiParser, UnknownSystemMessageReturnsNullopt) {
    auto event = parseMidiEvent(raw(0xF1));
    EXPECT_FALSE(event.has_value());
}

TEST(MidiParser, InvalidStatusByteReturnsNullopt) {
    // Status bytes below 0x80 aren't valid (they're data bytes)
    auto event = parseMidiEvent(raw(0x00, 60, 100));
    EXPECT_FALSE(event.has_value());
}

TEST(MidiParser, DataByteAsStatusReturnsNullopt) {
    auto event = parseMidiEvent(raw(0x70, 60, 100));
    EXPECT_FALSE(event.has_value());
}

// --- Timestamp ---

TEST(MidiParser, TimestampPassthrough) {
    auto event = parseMidiEvent(raw(0x90, 60, 100), 12345);
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(event->timestamp, 12345u);
}

TEST(MidiParser, TimestampDefaultsToZero) {
    auto event = parseMidiEvent(raw(0x90, 60, 100));
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(event->timestamp, 0u);
}

// --- All 16 channels ---

TEST(MidiParser, AllChannelsNoteOn) {
    for (uint8_t ch = 0; ch < 16; ch++) {
        auto event = parseMidiEvent(raw(0x90 | ch, 60, 100));
        ASSERT_TRUE(event.has_value()) << "channel " << (int)ch;
        EXPECT_EQ(std::get<MidiEvent::NoteOn>(event->data).channel, ch);
    }
}

TEST(MidiParser, AllChannelsNoteOff) {
    for (uint8_t ch = 0; ch < 16; ch++) {
        auto event = parseMidiEvent(raw(0x80 | ch, 60, 64));
        ASSERT_TRUE(event.has_value()) << "channel " << (int)ch;
        EXPECT_EQ(std::get<MidiEvent::NoteOff>(event->data).channel, ch);
    }
}
