#include "ChordBuilderWindow.h"
#include "KeybedVisualizer.h"
#include "MidiDevice.h"
#include "MidiDeviceWindow.h"
#include "NoteTracker.h"
#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <iostream>
#include <memory>
#include <portmidi.h>
#include <vector>

int main(int argc, char *argv[]) {
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
    std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
    return 1;
  }

  PmError portMidiError = Pm_Initialize();
  if (portMidiError != pmNoError) {
    std::cerr << "PortMidi init failed: " << Pm_GetErrorText(portMidiError) << "\n";
    SDL_Quit();
    return 1;
  }

  SDL_Window *window =
      SDL_CreateWindow("PianoTools", 1920, 1080, SDL_WINDOW_RESIZABLE);
  if (!window) {
    std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
    Pm_Terminate();
    SDL_Quit();
    return 1;
  }

  SDL_Renderer *renderer = SDL_CreateRenderer(window, nullptr);
  if (!renderer) {
    std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
    SDL_DestroyWindow(window);
    Pm_Terminate();
    SDL_Quit();
    return 1;
  }

  std::vector<std::shared_ptr<InputMidiDevice>> inputDevices;
  std::vector<std::shared_ptr<OutputMidiDevice>> outputDevices;

  int deviceCount = Pm_CountDevices();
  for (int i = 0; i < deviceCount; ++i) {
    const PmDeviceInfo *info = Pm_GetDeviceInfo(i);
    if (info->input)
      inputDevices.emplace_back(std::make_shared<InputMidiDevice>(info, i));
    else if (info->output)
      outputDevices.emplace_back(std::make_shared<OutputMidiDevice>(info, i));
  }

  MidiManager midiManager;

  std::string preferredInput = midiManager.loadPreferredInput();
  if (!preferredInput.empty()) {
    for (auto &dev : inputDevices) {
      if (dev->getName() == preferredInput) {
        midiManager.setActiveInput(dev);
        break;
      }
    }
  }

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
  ImGui_ImplSDLRenderer3_Init(renderer);

  NoteTracker noteTracker;
  MidiDeviceWindow midiDeviceWindow;
  ChordBuilderWindow chordBuilder;
  KeybedVisualizer keybed;

  bool running = true;

  while (running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      ImGui_ImplSDL3_ProcessEvent(&e);
      if (e.type == SDL_EVENT_QUIT)
        running = false;
    }

    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    midiDeviceWindow.draw(inputDevices, outputDevices, midiManager, noteTracker);
    chordBuilder.draw(noteTracker, midiManager.getActiveInput() != nullptr);

    ImGui::Render();
    SDL_RenderClear(renderer);
    keybed.draw(renderer, noteTracker, chordBuilder.getExpectedPitchClasses(), chordBuilder.getRecommendedNotes(), chordBuilder.getShowRecommendedNotes(), chordBuilder.getChordLabel());
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
    SDL_RenderPresent(renderer);
  }

  ImGui_ImplSDLRenderer3_Shutdown();
  ImGui_ImplSDL3_Shutdown();
  ImGui::DestroyContext();
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  Pm_Terminate();
  SDL_Quit();
  return 0;
}
