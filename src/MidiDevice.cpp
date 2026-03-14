#include "MidiDevice.h"
#include <SDL3/SDL.h>
#include <cassert>
#include <fstream>

// --- InputMidiDevice ---

InputMidiDevice::InputMidiDevice(const PmDeviceInfo *info, int deviceId_)
    : name(info->name), deviceId(deviceId_) {
    assert(info->input && "Not an input source!");
}

bool InputMidiDevice::hasData() {
    return stream != nullptr && Pm_Poll(stream);
}

int InputMidiDevice::read(std::vector<PmEvent> &buffer) {
    if (stream == nullptr) return -1;
    return Pm_Read(stream, buffer.data(), buffer.size());
}

const std::string &InputMidiDevice::getName() const {
    return name;
}

// --- OutputMidiDevice ---

OutputMidiDevice::OutputMidiDevice(const PmDeviceInfo *info, int deviceId_)
    : name(info->name), deviceId(deviceId_) {
    assert(info->output && "Not an output source!");
}

const std::string &OutputMidiDevice::getName() const {
    return name;
}

// --- MidiManager ---

std::shared_ptr<InputMidiDevice> MidiManager::getActiveInput() {
    return activeInput;
}

std::shared_ptr<OutputMidiDevice> MidiManager::getActiveOutput() {
    return activeOutput;
}

void MidiManager::setActiveInput(std::shared_ptr<InputMidiDevice> dev) {
    if (activeInput && activeInput->stream) {
        Pm_Close(activeInput->stream);
        activeInput->stream = nullptr;
    }
    activeInput = std::move(dev);
    if (activeInput) {
        Pm_OpenInput(&activeInput->stream, activeInput->deviceId, nullptr, 512, nullptr, nullptr);
    }
}

void MidiManager::setActiveOutput(std::shared_ptr<OutputMidiDevice> dev) {
    activeOutput = std::move(dev);
}

void MidiManager::savePreferredInput(const std::string &name) {
    char *preferencesPath = SDL_GetPrefPath("PianoTools", "PianoTools");
    if (!preferencesPath) return;
    std::string path = std::string(preferencesPath) + "preferred_input.txt";
    SDL_free(preferencesPath);
    std::ofstream out(path);
    if (out) out << name;
}

std::string MidiManager::loadPreferredInput() {
    char *preferencesPath = SDL_GetPrefPath("PianoTools", "PianoTools");
    if (!preferencesPath) return {};
    std::string path = std::string(preferencesPath) + "preferred_input.txt";
    SDL_free(preferencesPath);
    std::ifstream in(path);
    std::string name;
    if (in) std::getline(in, name);
    return name;
}
