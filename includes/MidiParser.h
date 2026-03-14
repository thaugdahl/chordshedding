#ifndef MIDIPARSER_H_M3G90VS5
#define MIDIPARSER_H_M3G90VS5


#include <cstdint>
#include <optional>
#include <variant>
#include <vector>
#include <span>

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
        std::vector<uint8_t> data; // owns its bytes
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

std::optional<MidiEvent> parseMidiEvent(uint32_t raw, uint32_t timestamp = 0) {
    const uint8_t status = (raw >>  0) & 0xFF;
    const uint8_t d1     = (raw >>  8) & 0xFF;
    const uint8_t d2     = (raw >> 16) & 0xFF;

    const uint8_t type    = status & 0xF0;
    const uint8_t channel = status & 0x0F;

    MidiEvent e;
    e.timestamp = timestamp;

    switch (type) {
        case 0x80:
            e.data = MidiEvent::NoteOff{ channel, d1, d2 };
            break;
        case 0x90:
            // Note-on with velocity 0 is conventionally a note-off
            if (d2 == 0)
                e.data = MidiEvent::NoteOff{ channel, d1, 0 };
            else
                e.data = MidiEvent::NoteOn{ channel, d1, d2 };
            break;
        case 0xA0:
            e.data = MidiEvent::PolyAftertouch{ channel, d1, d2 };
            break;
        case 0xB0:
            e.data = MidiEvent::ControlChange{ channel, d1, d2 };
            break;
        case 0xC0:
            e.data = MidiEvent::ProgramChange{ channel, d1 };
            break;
        case 0xD0:
            e.data = MidiEvent::Aftertouch{ channel, d1 };
            break;
        case 0xE0: {
            // 14-bit value: LSB in d1, MSB in d2, centered at 0x2000
            const int16_t value = static_cast<int16_t>((d2 << 7) | d1) - 8192;
            e.data = MidiEvent::PitchBend{ channel, value };
            break;
        }
        case 0xF0:
            // System/realtime — channel nibble is the sub-type
            switch (status) {
                case 0xF8: e.data = MidiEvent::Clock{};         break;
                case 0xFE: e.data = MidiEvent::ActiveSensing{}; break;
                case 0xFF: e.data = MidiEvent::Reset{};         break;
                case 0xF0:
                    // SysEx can't be encoded in a single uint32_t meaningfully;
                    // return nullopt and handle via a separate byte-stream parser.
                    return std::nullopt;
                default:
                    return std::nullopt; // unrecognised system message
            }
            break;
        default:
            return std::nullopt;
    }

    return e;
}

#endif /* end of include guard: MIDIPARSER_H_M3G90VS5 */
