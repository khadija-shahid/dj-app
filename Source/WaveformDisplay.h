#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include <functional>
#include <array>

class WaveformDisplay : public Component,
                        public ChangeListener
{
public:
    // Constructs a waveform display that visualises audio from thumbnails.
    // Inputs: shared audio format manager and thumbnail cache to use.
    // Output: initialised component ready to load audio URLs; no return value.
    WaveformDisplay(AudioFormatManager& formatManagerToUse,
                    AudioThumbnailCache& cacheToUse);
    
    // Destroys the waveform display and releases thumbnail resources.
    // Inputs: none.
    // Output: performs cleanup of internal thumbnail state; no return value.
    ~WaveformDisplay();

    // Paints the waveform, playhead, cues, and background.
    // Inputs: graphics context for drawing.
    // Output: renders the current waveform view; no return value.
    void paint(Graphics&) override;
    
    // Lays out internal geometry used for drawing and hit-testing.
    // Inputs: none; uses current component bounds.
    // Output: updates cached sizes/positions; no return value.
    void resized() override;

    // Responds to changes broadcast by the underlying audio thumbnail.
    // Inputs: pointer to the change broadcaster (typically the thumbnail).
    // Output: triggers repaints when audio data or load state changes; no return value.
    void changeListenerCallback(ChangeBroadcaster* source) override;

    // Loads an audio file into the internal thumbnail for display.
    // Inputs: URL pointing to the audio file.
    // Output: begins generating waveform data for the URL; no return value.
    void loadURL(URL audioURL);

    /** Set the relative position of the playhead */
    // Inputs: relative playhead position 0..1 within the track.
    // Output: updates internal position and repaints marker; no return value.
    void setPositionRelative(double pos);

    /** Set waveform accent colour to match the deck */
    // Inputs: colour used for waveform line and accents.
    // Output: stores colour and repaints waveform; no return value.
    void setAccentColour(Colour c) { accentColour = c; repaint(); }
    struct CueMarker { double relPos{ -1.0 }; Colour colour; String label; };
    
    // Inputs: fixed-size array of cue markers with relative positions and colours.
    // Output: updates internal markers and repaints waveform; no return value.
    void setCueMarkers(const std::array<CueMarker, 8>& markers)
    {
        cueMarkers = markers;
        repaint();
    }

    /** Called when user clicks/scrolls to seek */
    std::function<void(double)> onSeek;

    // Mouse handling for seek
    // Inputs: mouse-down event within the component.
    // Output: optionally seeks to the clicked position and fires onSeek; no return value.
    void mouseDown(const MouseEvent& e) override;
    
    // Inputs: mouse-drag event while button held down.
    // Output: continuously updates seek position and onSeek callback; no return value.
    void mouseDrag(const MouseEvent& e) override;
    
    // Inputs: mouse wheel event and wheel details over the waveform.
    // Output: adjusts zoom or seek position depending on implementation; no return value.
    void mouseWheelMove(const MouseEvent& e, const MouseWheelDetails& wheel) override;

private:
    AudioThumbnail audioThumb;
    bool fileLoaded;
    double position;
    Colour accentColour{ Colour(0xFF00C8FF) };

    std::array<CueMarker, 8> cueMarkers;

    void seekToX(int x);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay)
};
