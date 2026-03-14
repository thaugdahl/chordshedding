#include "ChordModel.h"
#include "MidiDevice.h"
#include "NoteTracker.h"
#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <iostream>
#include <memory>
#include <portmidi.h>
#include <random>
#include <ranges>
#include <string>
#include <vector>

static constexpr std::array<std::string_view, 12> NOTE_NAMES_SHARP = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static constexpr std::array<std::string_view, 12> NOTE_NAMES_FLATS = {
    "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};

int main(int argc, char *argv[]) {
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
    std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
    return 1;
  }

  PmError pm_err = Pm_Initialize();
  if (pm_err != pmNoError) {
    std::cerr << "PortMidi init failed: " << Pm_GetErrorText(pm_err) << "\n";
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

  int device_count = Pm_CountDevices();
  for (int i = 0; i < device_count; ++i) {
    const PmDeviceInfo *info = Pm_GetDeviceInfo(i);
    if (info->input)
      inputDevices.emplace_back(std::make_shared<InputMidiDevice>(info, i));
    else if (info->output)
      outputDevices.emplace_back(std::make_shared<OutputMidiDevice>(info, i));
  }

  MidiManager midiManager;

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
  ImGui_ImplSDLRenderer3_Init(renderer);

  int selectedInput = 0;
  int selectedOutput = 0;

  int selectedTonic = 0;
  int selectedChordType = 0;
  int selectedInversion = 0;

  bool randomizeTonic      = true;
  bool randomizeChordType  = true;
  bool randomizeInversion  = false;
  bool chordWasCorrect     = false;

  std::mt19937 rng{std::random_device{}()};

  bool running = true;

  NoteTracker noteTracker;

  while (running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      ImGui_ImplSDL3_ProcessEvent(&e);
      if (e.type == SDL_EVENT_QUIT)
        running = false;
    }

    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::SetNextWindowSize(ImVec2{400, 300});
    ImGui::NewFrame();

    ImGui::Begin("MIDI Devices");

    // Input device combo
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

    // Output device combo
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
      noteTracker.update(*active);

      std::cout << "Keys down: ";
      for (auto i : std::views::iota(0, 88)) {
        if (noteTracker.isNoteDown(i)) {
          std::cout << NOTE_NAMES_SHARP[i % 12] << i / 12 - 1 << " ";
        }
      }
      std::cout << "\n";
    }

    ImGui::End();

    // --- Chord Builder ---
    ImGui::SetNextWindowSize(ImVec2{380, 200}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Chord Builder");

    static constexpr const char *TONIC_NAMES[] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    ImGui::Combo("Tonic", &selectedTonic, TONIC_NAMES, 12);

    {
      static const char *chordNames[CHORD_TYPE_COUNT];
      for (int i = 0; i < CHORD_TYPE_COUNT; i++)
        chordNames[i] = CHORD_TYPES[i].name.data();
      ImGui::Combo("Chord", &selectedChordType, chordNames, CHORD_TYPE_COUNT);
    }

    {
      static constexpr const char *INV_NAMES[] = {
          "Root Position", "1st Inversion", "2nd Inversion", "3rd Inversion"};
      int maxInv = (int)CHORD_TYPES[selectedChordType].intervals.size() - 1;
      if (selectedInversion > maxInv) selectedInversion = maxInv;
      ImGui::Combo("Inversion", &selectedInversion, INV_NAMES, maxInv + 1);
    }

    // Randomize checkboxes
    ImGui::Checkbox("Randomize tonic", &randomizeTonic);
    ImGui::SameLine();
    ImGui::Checkbox("Randomize chord type", &randomizeChordType);
    ImGui::SameLine();
    ImGui::Checkbox("Randomize inversion", &randomizeInversion);

    {
      uint8_t tonic_midi = static_cast<uint8_t>(60 + selectedTonic);
      auto notes = buildChord(CHORD_TYPES[selectedChordType], tonic_midi, selectedInversion);

      // Which pitch classes are expected
      std::array<bool, 12> expectedPCs{};
      for (auto n : notes) expectedPCs[n % 12] = true;

      // Split held notes: bass zone (>= 1 octave below cluster bottom) vs upper cluster.
      // Bass-zone notes are exempt from all checks; only the upper cluster is validated.
      int clusterBottom = (int)notes[0];
      std::array<bool, 12> heldPCs{};    // all held notes, for display coloring
      std::array<bool, 12> upperPCs{};   // upper-cluster notes, for correctness
      bool anyHeld = false;
      for (int i = 0; i < 128; i++) {
        if (!noteTracker.isNoteDown(i)) continue;
        anyHeld = true;
        heldPCs[i % 12] = true;
        if (i > clusterBottom - 12)
          upperPCs[i % 12] = true;
      }

      // All expected PCs must appear in the upper cluster, except the tonic may be omitted.
      int tonicPC = selectedTonic % 12;
      bool allPresent = true;
      for (auto n : notes)
        if (n % 12 != tonicPC && !upperPCs[n % 12]) { allPresent = false; break; }

      // No unexpected pitch classes in the upper cluster.
      bool noExtra = true;
      for (int pc = 0; pc < 12; pc++)
        if (upperPCs[pc] && !expectedPCs[pc]) { noExtra = false; break; }

      bool correct = anyHeld && allPresent && noExtra;

      // State machine: latch correct, advance on full release
      if (correct) chordWasCorrect = true;
      if (chordWasCorrect && !anyHeld) {
        if (randomizeTonic)
          selectedTonic = std::uniform_int_distribution<int>(0, 11)(rng);
        if (randomizeChordType)
          selectedChordType = std::uniform_int_distribution<int>(0, CHORD_TYPE_COUNT - 1)(rng);
        if (randomizeInversion) {
          int maxInv = (int)CHORD_TYPES[selectedChordType].intervals.size() - 1;
          selectedInversion = std::uniform_int_distribution<int>(0, maxInv)(rng);
        } else {
          selectedInversion = 0;
        }
        chordWasCorrect = false;
      }

      // Per-note colored display
      static const ImVec4 COL_HIT  = {0.25f, 0.90f, 0.25f, 1.0f};
      static const ImVec4 COL_MISS = {0.65f, 0.65f, 0.65f, 1.0f};

      ImGui::Text("Notes:");
      for (auto note : notes) {
        ImGui::SameLine();
        std::string label = std::string(NOTE_NAMES_SHARP[note % 12]) +
                            std::to_string(note / 12 - 1);
        ImGui::TextColored(heldPCs[note % 12] ? COL_HIT : COL_MISS, "%s", label.c_str());
      }

      // Status line
      ImGui::Spacing();
      if (!midiManager.getActiveInput()) {
        ImGui::TextDisabled("No MIDI input active");
      } else if (!anyHeld) {
        ImGui::TextDisabled("Play the chord...");
      } else if (correct || chordWasCorrect) {
        ImGui::TextColored({0.25f, 0.90f, 0.25f, 1.0f}, "Correct!");
      } else {
        ImGui::TextColored({0.90f, 0.40f, 0.40f, 1.0f}, "Not quite...");
      }
    }

    ImGui::End();

    ImGui::Render();
    SDL_RenderClear(renderer);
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
