#ifndef MIDIDEVICEWINDOW_H_Q9F4TA6L
#define MIDIDEVICEWINDOW_H_Q9F4TA6L

#include "MidiDevice.h"
#include <memory>
#include <vector>

class NoteTracker;

class MidiDeviceWindow {
public:
    void draw(std::vector<std::shared_ptr<InputMidiDevice>> &inputDevices,
              std::vector<std::shared_ptr<OutputMidiDevice>> &outputDevices,
              MidiManager &midiManager,
              NoteTracker &noteTracker);

private:
    int selectedInput = 0;
    int selectedOutput = 0;
    bool selectionSynced = false;
    std::vector<PmEvent> readBuffer = std::vector<PmEvent>(1024);
};

#endif /* end of include guard: MIDIDEVICEWINDOW_H_Q9F4TA6L */
