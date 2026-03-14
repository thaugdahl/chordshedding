#include "MidiDeviceWindow.h"
#include "MidiParser.h"
#include "NoteTracker.h"
#include <imgui.h>

void MidiDeviceWindow::draw(std::vector<std::shared_ptr<InputMidiDevice>> &inputDevices,
                            std::vector<std::shared_ptr<OutputMidiDevice>> &outputDevices,
                            MidiManager &midiManager,
                            NoteTracker &noteTracker) {
    ImGui::SetNextWindowSize(ImVec2{400, 300});
    ImGui::Begin("MIDI Devices");

    if (!selectionSynced) {
        selectionSynced = true;
        if (auto active = midiManager.getActiveInput()) {
            for (int i = 0; i < (int)inputDevices.size(); ++i) {
                if (inputDevices[i] == active) {
                    selectedInput = i;
                    break;
                }
            }
        }
    }

    if (!inputDevices.empty()) {
        std::vector<const char *> inputNames;
        inputNames.reserve(inputDevices.size());
        for (auto &d : inputDevices)
            inputNames.push_back(d->getName().c_str());
        ImGui::Combo("Input", &selectedInput, inputNames.data(),
                     (int)inputNames.size());
    } else {
        ImGui::TextDisabled("No input devices found");
    }

    if (!outputDevices.empty()) {
        std::vector<const char *> outputNames;
        outputNames.reserve(outputDevices.size());
        for (auto &d : outputDevices)
            outputNames.push_back(d->getName().c_str());
        ImGui::Combo("Output", &selectedOutput, outputNames.data(),
                     (int)outputNames.size());
    } else {
        ImGui::TextDisabled("No output devices found");
    }

    if (ImGui::Button("Apply")) {
        if (!inputDevices.empty()) {
            midiManager.setActiveInput(inputDevices[selectedInput]);
            midiManager.savePreferredInput(inputDevices[selectedInput]->getName());
        }
        if (!outputDevices.empty())
            midiManager.setActiveOutput(outputDevices[selectedOutput]);
    }

    if (auto active = midiManager.getActiveInput()) {
        int eventsRead = 0;
        while (active->hasData())
            eventsRead = active->read(readBuffer);
        for (int i = 0; i < eventsRead; i++) {
            auto event = parseMidiEvent(readBuffer[i].message);
            if (event) noteTracker.processEvent(*event);
        }

    }

    ImGui::End();
}
