#include "NoteTracker.h"
#include <variant>

void NoteTracker::processEvent(const MidiEvent &event) {
    auto &data = event.data;
    if (std::holds_alternative<MidiEvent::NoteOn>(data))
        keysDown[std::get<MidiEvent::NoteOn>(data).note] = true;
    else if (std::holds_alternative<MidiEvent::NoteOff>(data))
        keysDown[std::get<MidiEvent::NoteOff>(data).note] = false;
}

bool NoteTracker::isNoteDown(uint8_t note) const {
    return keysDown[note];
}
