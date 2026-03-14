#ifndef MIDIPARSER_H_M3G90VS5
#define MIDIPARSER_H_M3G90VS5

#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

struct MidiEvent {
    struct NoteOn {
        uint8_t channel, note, velocity;
    };
    struct NoteOff {
        uint8_t channel, note, velocity;
    };
    struct ControlChange {
        uint8_t channel, controller, value;
    };
    struct ProgramChange {
        uint8_t channel, program;
    };
    struct PitchBend {
        uint8_t channel;
        int16_t value; // -8192–8191
    };
    struct Aftertouch {
        uint8_t channel, pressure;
    };
    struct PolyAftertouch {
        uint8_t channel, note, pressure;
    };
    struct SysEx {
        std::vector<uint8_t> data;
    };
    struct Clock {};
    struct ActiveSensing {};
    struct Reset {};

    using Data = std::variant<
        NoteOn, NoteOff, ControlChange, ProgramChange,
        PitchBend, Aftertouch, PolyAftertouch,
        SysEx, Clock, ActiveSensing, Reset
    >;

    uint32_t timestamp;
    Data data;
};

std::optional<MidiEvent> parseMidiEvent(uint32_t rawMessage, uint32_t timestamp = 0);

#endif /* end of include guard: MIDIPARSER_H_M3G90VS5 */
