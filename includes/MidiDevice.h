#ifndef MIDIDEVICE_H_SRWPQF1A
#define MIDIDEVICE_H_SRWPQF1A

#include <memory>
#include <portmidi.h>
#include <string>
#include <vector>

class InputMidiDevice {
public:
    InputMidiDevice(const PmDeviceInfo *info, int deviceId);
    bool hasData();
    int read(std::vector<PmEvent> &buffer);
    const std::string &getName() const;

private:
    std::string name;
    int deviceId;
    PortMidiStream *stream = nullptr;
    friend class MidiManager;
};

class OutputMidiDevice {
public:
    OutputMidiDevice(const PmDeviceInfo *info, int deviceId);
    const std::string &getName() const;

private:
    std::string name;
    int deviceId;
    friend class MidiManager;
};

class MidiManager {
public:
    std::shared_ptr<InputMidiDevice> getActiveInput();
    std::shared_ptr<OutputMidiDevice> getActiveOutput();
    void setActiveInput(std::shared_ptr<InputMidiDevice> dev);
    void setActiveOutput(std::shared_ptr<OutputMidiDevice> dev);
    void savePreferredInput(const std::string &name);
    std::string loadPreferredInput();

private:
    std::shared_ptr<InputMidiDevice> activeInput;
    std::shared_ptr<OutputMidiDevice> activeOutput;
};

#endif /* end of include guard: MIDIDEVICE_H_SRWPQF1A */
