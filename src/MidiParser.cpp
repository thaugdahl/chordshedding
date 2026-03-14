#include "MidiParser.h"

std::optional<MidiEvent> parseMidiEvent(uint32_t rawMessage, uint32_t timestamp) {
    const uint8_t status = (rawMessage >>  0) & 0xFF;
    const uint8_t data1  = (rawMessage >>  8) & 0xFF;
    const uint8_t data2  = (rawMessage >> 16) & 0xFF;

    const uint8_t type    = status & 0xF0;
    const uint8_t channel = status & 0x0F;

    MidiEvent event;
    event.timestamp = timestamp;

    switch (type) {
        case 0x80:
            event.data = MidiEvent::NoteOff{ channel, data1, data2 };
            break;
        case 0x90:
            // Note-on with velocity 0 is conventionally a note-off
            if (data2 == 0)
                event.data = MidiEvent::NoteOff{ channel, data1, 0 };
            else
                event.data = MidiEvent::NoteOn{ channel, data1, data2 };
            break;
        case 0xA0:
            event.data = MidiEvent::PolyAftertouch{ channel, data1, data2 };
            break;
        case 0xB0:
            event.data = MidiEvent::ControlChange{ channel, data1, data2 };
            break;
        case 0xC0:
            event.data = MidiEvent::ProgramChange{ channel, data1 };
            break;
        case 0xD0:
            event.data = MidiEvent::Aftertouch{ channel, data1 };
            break;
        case 0xE0: {
            // 14-bit value: LSB in data1, MSB in data2, centered at 0x2000
            const int16_t value = static_cast<int16_t>((data2 << 7) | data1) - 8192;
            event.data = MidiEvent::PitchBend{ channel, value };
            break;
        }
        case 0xF0:
            // System/realtime — channel nibble is the sub-type
            switch (status) {
                case 0xF8: event.data = MidiEvent::Clock{};         break;
                case 0xFE: event.data = MidiEvent::ActiveSensing{}; break;
                case 0xFF: event.data = MidiEvent::Reset{};         break;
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

    return event;
}
