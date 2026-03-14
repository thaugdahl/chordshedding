#ifndef MIDIDEVICE_H_SRWPQF1A
#define MIDIDEVICE_H_SRWPQF1A

//
#include <cassert>
#include <memory>
#include <string>
#include <portmidi.h>
#include <vector>

class InputMidiDevice {
public:

    bool hasData() {
        if ( nullptr != stream ) {
            return Pm_Poll(stream);
        }
        return false;
    }

    int read(std::vector<PmEvent> &buffer) {
        if ( nullptr == stream ) return -1;

        return Pm_Read(stream, buffer.data(), buffer.size());
    }

    InputMidiDevice(const PmDeviceInfo *info, int deviceId_) {
        assert(info->input && "Not an input source!");
        this->name = std::string{info->name};
        this->deviceId = deviceId_;
    }

    const std::string &getName() const {
        return name;
    }

private:
    std::string name;
    int deviceId;

    PortMidiStream *stream = nullptr;

    friend class MidiManager;
};


class OutputMidiDevice {
public:
    OutputMidiDevice(const PmDeviceInfo *info, int deviceId_) {
        assert(info->output && "Not an input source!");
        this->name = std::string{info->name};
        this->deviceId = deviceId_;
    }

    const std::string &getName() const {
        return name;
    }

private:
    std::string name;
    int deviceId;


    friend class MidiManager;
};

class MidiManager {
public:
    std::shared_ptr<InputMidiDevice> getActiveInput() {
        return activeInput;
    }

    std::shared_ptr<OutputMidiDevice> getActiveOutput() {
        return activeOutput;
    }

    void setActiveInput(std::shared_ptr<InputMidiDevice> dev) {
        if (activeInput && activeInput->stream) {
            Pm_Close(activeInput->stream);
            activeInput->stream = nullptr;
        }
        activeInput = std::move(dev);
        if (activeInput) {
            Pm_OpenInput(&activeInput->stream, activeInput->deviceId, nullptr, 512, nullptr, nullptr);
        }
    }

    void setActiveOutput(std::shared_ptr<OutputMidiDevice> dev) { activeOutput = std::move(dev); }

private:
    std::shared_ptr<InputMidiDevice> activeInput{nullptr};
    std::shared_ptr<OutputMidiDevice> activeOutput{nullptr};
};


#endif /* end of include guard: MIDIDEVICE_H_SRWPQF1A */
