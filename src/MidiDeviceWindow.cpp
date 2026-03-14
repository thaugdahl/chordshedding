#include "MidiDeviceWindow.h"
#include "MidiParser.h"
#include "NoteTracker.h"
#include <array>
#include <imgui.h>
#include <iostream>
#include <ranges>
#include <string_view>

void MidiDeviceWindow::draw(std::vector<std::shared_ptr<InputMidiDevice>> &inputDevices,
                            std::vector<std::shared_ptr<OutputMidiDevice>> &outputDevices,
                            MidiManager &midiManager,
                            NoteTracker &noteTracker) {
    ImGui::SetNextWindowSize(ImVec2{400, 300});
    ImGui::Begin("MIDI Devices");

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
        if (!inputDevices.empty())
            midiManager.setActiveInput(inputDevices[selectedInput]);
        if (!outputDevices.empty())
            midiManager.setActiveOutput(outputDevices[selectedOutput]);
    }

    if (auto active = midiManager.getActiveInput()) {
        int numRead = 0;
        while (active->hasData())
            numRead = active->read(readBuffer);
        for (int i = 0; i < numRead; i++) {
            auto event = parseMidiEvent(readBuffer[i].message);
            if (event) noteTracker.processEvent(*event);
        }

        static constexpr std::array<std::string_view, 12> NOTE_NAMES_SHARP = {
            "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

        std::cout << "Keys down: ";
        for (auto i : std::views::iota(0, 88)) {
            if (noteTracker.isNoteDown(i)) {
                std::cout << NOTE_NAMES_SHARP[i % 12] << i / 12 - 1 << " ";
            }
        }
        std::cout << "\n";
    }

    ImGui::End();
}
