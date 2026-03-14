#ifndef NOTETRACKER_H_K7P2MN4X
#define NOTETRACKER_H_K7P2MN4X

#include "MidiDevice.h"
#include "MidiParser.h"
#include <array>
#include <cstdint>
#include <variant>
#include <vector>

class NoteTracker {
public:
    void update(InputMidiDevice &dev) {
        int numRead = 0;
        while (dev.hasData()) {
            numRead = dev.read(buffer);
        }
        for (int i = 0; i < numRead; i++) {
            auto eventOpt = parseMidiEvent(buffer[i].message);
            if (!eventOpt.has_value()) continue;
            auto &data = eventOpt->data;
            if (std::holds_alternative<MidiEvent::NoteOn>(data))
                keysDown[std::get<MidiEvent::NoteOn>(data).note] = true;
            else if (std::holds_alternative<MidiEvent::NoteOff>(data))
                keysDown[std::get<MidiEvent::NoteOff>(data).note] = false;
        }
    }

    bool isNoteDown(uint8_t note) const { return keysDown[note]; }

private:
    std::array<bool, 128> keysDown{};
    std::vector<PmEvent> buffer = std::vector<PmEvent>(1024);
};

#endif /* end of include guard: NOTETRACKER_H_K7P2MN4X */
