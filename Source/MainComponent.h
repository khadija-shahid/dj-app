#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "DJAudioPlayer.h"
#include "DeckGUI.h"
#include "PlaylistComponent.h"
#include <vector>
#include <memory>

class MainComponent : public AudioAppComponent,
                      public Button::Listener
{
public:
    // Constructs the main application component that owns audio decks and playlist.
    // Inputs: none.
    // Output: initialises audio devices, players, decks, and UI; no return value.
    MainComponent();
    
    // Destroys the main component and releases any held resources.
    // Inputs: none.
    // Output: performs cleanup of owned objects; no return value.
    ~MainComponent();

    // Prepares the audio engine before playback starts.
    // Inputs: expected buffer size in samples and current sample rate.
    // Output: configures players and mixer for audio rendering; no return value.
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    
    // Supplies the next block of audio samples to the output buffer.
    // Inputs: buffer description to fill with audio data.
    // Output: writes mixed deck audio into the buffer; no return value.
    void getNextAudioBlock (const AudioSourceChannelInfo& bufferToFill) override;
    
    // Releases audio resources when playback stops or device changes.
    // Inputs: none.
    // Output: frees or resets audio-related objects; no return value.
    void releaseResources() override;

    // Paints the main UI background and any static decorations.
    // Inputs: graphics context for drawing.
    // Output: renders component visuals; no return value.
    void paint (Graphics& g) override;
    
    // Lays out child components such as decks, playlist, and controls.
    // Inputs: none; uses current component bounds.
    // Output: updates positions and sizes of children; no return value.
    void resized() override;
    
    // Handles clicks on top-level buttons such as "Add Deck".
    // Inputs: pointer to the button that was clicked.
    // Output: triggers actions like creating or removing decks; no return value.
    void buttonClicked(Button* button) override;
    
    // Removes a specific deck from the layout and mixer.
    // Inputs: pointer to the deck GUI to remove.
    // Output: updates internal lists and layout; no return value.
    void removeDeck(DeckGUI* deck);
    
    // Creates and adds a new deck to the mixer and UI.
    // Inputs: none.
    // Output: adds a new deck instance and reflows the layout; no return value.
    void addNewDeck();

    int savedSamplesPerBlock{ 512 };
    double savedSampleRate{ 44100.0 };

private:
    AudioFormatManager formatManager;
    AudioThumbnailCache thumbCache{100};

    DJAudioPlayer player1{formatManager};
    DeckGUI deckGUI1{&player1, formatManager, thumbCache};

    DJAudioPlayer player2{formatManager};
    DeckGUI deckGUI2{&player2, formatManager, thumbCache};

    MixerAudioSource mixerSource;

    PlaylistComponent playlistComponent{formatManager, &deckGUI1, &deckGUI2};

    std::vector<std::unique_ptr<DJAudioPlayer>> extraPlayers;
    std::vector<std::unique_ptr<DeckGUI>>       extraDecks;

    TextButton addDeckButton{ "+ Add Deck" };

    // Deck scrolling: deckContainer holds all decks, deckViewport scrolls it
    Component deckContainer;
    Viewport  deckViewport;

    // ── Layout constants ──────────────────────────────────────────────────
    static constexpr int deckH   = 670;
    static constexpr int deckW   = 480;   // fixed width per deck
    static constexpr int minWinW = deckW * 2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
