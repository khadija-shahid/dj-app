# OtoDecks

<div align="center">

A modern multi deck DJ application built with C++ and JUCE.

Real time waveform rendering, BPM visualisation, deck based mixing, playlist management, and responsive audio controls packed into a sleek neon inspired desktop interface.

</div>

A modern desktop DJ application built with C++ and the JUCE framework.

OtoDecks is designed to simulate a real DJ mixing setup with dual audio decks, waveform visualisation, playlist management, and responsive playback controls. The project focuses on real time audio interaction, intuitive UI design, and audio processing concepts commonly used in professional DJ software.

---

# Application Preview

## Empty Deck State

Shows the clean startup layout before tracks are loaded.

![OtoDecks Empty State](screenshots/empty-state.png)

---

## Playlist and Multi Deck Interface

Tracks can be added dynamically and assigned to different decks.

![OtoDecks Playlist Interface](screenshots/playlist-interface.png)

---

## Live Playback and BPM Detection

Real time BPM display, waveform rendering, playback progress, and EQ control system.

![OtoDecks Live Playback](screenshots/live-playback.png)

---

# Core Features

## Multi Deck Mixing

* Multiple independent DJ decks
* Simultaneous audio playback
* Independent playback controls per deck
* Dynamic deck management system

## Audio Controls

* Play and pause
* Volume control
* Playback speed adjustment
* Position scrubbing
* Interactive sliders

## Waveform Visualisation

* Real time waveform rendering
* Audio track overview
* Playback position tracking

## Playlist System

* Track loading and management
* Local audio file support
* Scrollable playlist interface

## Modern Desktop UI

* Responsive JUCE based interface
* Styled deck layouts
* Interactive buttons and controls

---

# Built With

* C++
* JUCE Framework
* Xcode / CMake
* AudioTransportSource
* FFT and waveform rendering concepts

---

# Project Structure

```bash
OtoDecks/
│
├── Source/
│   ├── DeckGUI.cpp
│   ├── DJAudioPlayer.cpp
│   ├── PlaylistComponent.cpp
│   ├── WaveformDisplay.cpp
│   └── MainComponent.cpp
│
├── Builds/
├── JuceLibraryCode/
├── CMakeLists.txt
├── OtoDecks.jucer
└── README.md
```

---

# How It Works

The application uses JUCE audio components to:

* Load and stream audio files
* Process playback in real time
* Display visual waveforms
* Control deck playback independently
* Manage user interaction through GUI components

Each deck operates independently while sharing the same audio engine architecture.

---

# Installation

## Requirements

* macOS or Windows
* JUCE Framework
* Xcode or Visual Studio
* CMake

---

# Running with CMake

## 1. Clone the Repository

```bash
git clone https://github.com/your-username/otodecks.git
```

## 2. Navigate into the Project

```bash
cd otodecks
```

## 3. Generate Build Files

```bash
cmake -B build -G Xcode
```

## 4. Build the Project

```bash
cmake --build build
```

---

# Running with Projucer

1. Open `OtoDecks.jucer`
2. Export the project for your IDE
3. Open the generated project
4. Build and run

---

# Concepts Demonstrated

This project demonstrates:

* Object oriented programming in C++
* Audio playback systems
* GUI development using JUCE
* Real time waveform rendering
* Event driven programming
* Audio transport and buffering
* Interactive desktop application design

---

# Future Improvements

Potential future upgrades:

* Beat syncing
* EQ controls
* Audio effects
* Cue points
* BPM detection
* Drag and drop playlist support
* Recording functionality
* Dark mode UI
* MIDI controller support

---

# Design Philosophy

OtoDecks was designed around a minimal neon inspired interface focused on clarity, responsiveness, and real time interaction.

The application explores how professional DJ systems handle playback, waveform rendering, BPM analysis, and deck based interaction while maintaining a clean desktop experience.

The UI was intentionally built to feel modern, immersive, and performance focused rather than purely functional.

---

# License

This project is intended for educational and portfolio purposes.
