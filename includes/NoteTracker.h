#ifndef NOTETRACKER_H_K7P2MN4X
#define NOTETRACKER_H_K7P2MN4X

#include "MidiParser.h"
#include <array>
#include <cstdint>

class NoteTracker {
public:
    void processEvent(const MidiEvent &event);
    bool isNoteDown(uint8_t note) const;

private:
    std::array<bool, 128> keysDown{};
};

#endif /* end of include guard: NOTETRACKER_H_K7P2MN4X */
