#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "DJAudioPlayer.h"
#include "WaveformDisplay.h"
#include <array>

class DeckGUI : public Component,
                public Button::Listener,
                public Slider::Listener,
                public FileDragAndDropTarget,
                public Timer
{
public:
    // Constructs a deck user interface bound to a specific audio player.
    // Inputs: pointer to the backing player, shared audio format manager, and thumbnail cache.
    // Output: initialised deck component ready for layout; no return value.
    DeckGUI(DJAudioPlayer* player,
            AudioFormatManager& formatManagerToUse,
            AudioThumbnailCache& cacheToUse);
    
    // Destroys the deck GUI and releases any owned resources.
    // Inputs: none.
    // Output: performs cleanup of internal state; no return value.
    ~DeckGUI();

    // Paints the entire deck UI including controls, labels, and decorations.
    // Inputs: graphics context for drawing.
    // Output: renders the deck visuals; no return value.
    void paint(Graphics&) override;
    
    // Lays out all deck controls (sliders, buttons, waveform, etc.).
    // Inputs: none; uses current component bounds.
    // Output: positions and sizes child components; no return value.
    void resized() override;

    // Handles clicks on play/stop/load, cue, sync, and other buttons.
    // Inputs: pointer to the button that was clicked.
    // Output: updates player state or UI based on the action; no return value.
    void buttonClicked(Button*) override;

    // Responds to changes on volume, speed, position, and EQ sliders.
    // Inputs: pointer to the slider whose value changed.
    // Output: applies new parameter values to the underlying player; no return value.
    void sliderValueChanged(Slider* slider) override;

    // Indicates whether the deck accepts files being dragged over it.
    // Inputs: list of file paths being dragged.
    // Output: true if at least one file is a supported audio type, false otherwise.
    bool isInterestedInFileDrag(const StringArray& files) override;
    
    // Handles files dropped onto the deck surface.
    // Inputs: list of dropped file paths and mouse coordinates of the drop.
    // Output: loads the first valid file into the player and updates UI; no return value.
    void filesDropped(const StringArray& files, int x, int y) override;

    // Periodic timer callback used to update UI such as playhead and BPM.
    // Inputs: none.
    // Output: refreshes time-dependent visuals and state; no return value.
    void timerCallback() override;

    // Inputs: URL pointing to the audio file to load.
    // Output: prepares the player and waveform for the given track; no return value.
    void loadTrack(juce::URL fileURL);

    // Inputs: function to invoke when the deck's remove button is pressed.
    // Output: stores the callback to allow the owner to remove this deck; no return value.
    void setOnRemove(std::function<void()> callback);

    // Inputs: colour to use for the deck's accent stripe and waveform.
    // Output: updates accent colour and repaints; no return value.
    void setAccentColour(Colour c) { deckAccentColour = c; waveformDisplay.setAccentColour(c); repaint(); }

    // Inputs: integer index representing this deck (1-based).
    // Output: updates displayed deck number and repaints; no return value.
    void setDeckNumber(int n) { deckNumber = n; repaint(); }

    // Inputs: track title and artist strings to display.
    // Output: stores metadata and repaints the header; no return value.
    void setTrackInfo(const String& title, const String& artist)
    {
        trackTitle  = title;
        trackArtist = artist;
        repaint();
    }

    // Inputs: image containing album artwork.
    // Output: stores image and repaints header art; no return value.
    void setAlbumArt(const Image& img) { albumArt = img; repaint(); }

    // Inputs: none.
    // Output: syncs cue button states and cue markers with the player's cues; no return value.
    void updateCueDisplay();

    TextButton removeButton{ "X" };
    std::function<void()> onRemoveCallback;
    
    // Sets another player used for sync operations (e.g., beat matching).
    // Inputs: pointer to the other deck's audio player.
    // Output: stores reference for later sync calculations; no return value.
    void setOtherPlayer(DJAudioPlayer* other) { otherPlayer = other; }

private:
    juce::FileChooser fChooser{ "Select a file..." };

    TextButton playButton{ "PLAY" };
    TextButton stopButton{ "STOP" };
    TextButton loadButton{ "LOAD" };

    Slider volSlider;
    Slider speedSlider;
    Slider posSlider;
    Slider lowSlider;
    Slider midSlider;
    Slider highSlider;

    Label bpmLabel;
    Label volLabel{   {}, "VOL"  };
    Label speedLabel{ {}, "SPD"  };
    Label posLabel{   {}, "POS"  };
    Label lowLabel{   {}, "LOW"  };
    Label midLabel{   {}, "MID"  };
    Label highLabel{  {}, "HIGH" };

    WaveformDisplay waveformDisplay;
    DJAudioPlayer* player;

    // 8 cue buttons
    std::array<TextButton, 8> cueButtons{
        TextButton{"C1"}, TextButton{"C2"}, TextButton{"C3"}, TextButton{"C4"},
        TextButton{"C5"}, TextButton{"C6"}, TextButton{"C7"}, TextButton{"C8"}
    };

    TextButton clearCuesButton{ "Clear Cues" };

    Colour deckAccentColour{ Colour(0xFF00BFFF) };

    // ── Header metadata ──────────────────────────────────────────────────────
    int    deckNumber  { 1 };
    String trackTitle  { "" };
    String trackArtist { "" };
    Image  albumArt;
    static constexpr int headerH { 80 };
    
    struct BoldButtonLAF : public LookAndFeel_V4
    {
        void drawButtonText(Graphics& g, TextButton& btn,
                            bool, bool) override
        {
            g.setFont(Font(Font::getDefaultSansSerifFontName(), 12.0f, Font::bold));
            g.setColour(btn.findColour(TextButton::textColourOffId));
            g.drawText(btn.getButtonText(), btn.getLocalBounds(),
                       Justification::centred, true);
        }
    };
    BoldButtonLAF boldLAF;

    struct CircleButtonLAF : public LookAndFeel_V4
    {
        enum class IconType { Text, Dustbin, Play, Pause, Clear };

        Colour    borderColour;
        IconType  icon { IconType::Text };

        CircleButtonLAF(Colour border, IconType ic = IconType::Text)
            : borderColour(border), icon(ic) {}

        void drawButtonBackground(Graphics& g, Button& btn,
                                  const Colour&, bool isHighlighted, bool isDown) override
        {
            auto bounds = btn.getLocalBounds().toFloat().reduced(1.5f);

            Colour bg = isDown      ? Colour(0xFF2A2A2A)
                      : isHighlighted ? Colour(0xFF252525)
                                      : Colour(0xFF1A1A1A);
            g.setColour(bg);
            g.fillEllipse(bounds);

            // Border — glow on hover
            float borderW  = isHighlighted ? 2.2f : 1.5f;
            float borderAlpha = isDown ? 1.0f : isHighlighted ? 1.0f : 0.70f;
            g.setColour(borderColour.withAlpha(borderAlpha));
            g.drawEllipse(bounds, borderW);
        }

        void drawButtonText(Graphics& g, TextButton& btn,
                            bool isHighlighted, bool isDown) override
        {
            auto b = btn.getLocalBounds().toFloat().reduced(2.0f);
            float cx = b.getCentreX();
            float cy = b.getCentreY();
            float r  = jmin(b.getWidth(), b.getHeight()) * 0.5f;

            Colour col = borderColour.withAlpha(isDown ? 1.0f : isHighlighted ? 1.0f : 0.90f);

            if (icon == IconType::Dustbin)
            {
                float bw  = r * 0.55f;   // bin body width
                float bh  = r * 0.65f;   // bin body height
                float bx  = cx - bw * 0.5f;
                float by  = cy - bh * 0.35f;
                float lidH = r * 0.15f;
                float lidW = bw + r * 0.18f;

                g.setColour(col);
                // Lid
                g.drawLine(cx - lidW * 0.5f, by - lidH, cx + lidW * 0.5f, by - lidH, 1.5f);
                // Lid handle (small rect on top)
                float hw = bw * 0.35f;
                g.drawLine(cx - hw * 0.5f, by - lidH * 2.4f, cx + hw * 0.5f, by - lidH * 2.4f, 1.5f);
                g.drawLine(cx - hw * 0.5f, by - lidH * 2.4f, cx - hw * 0.5f, by - lidH, 1.5f);
                g.drawLine(cx + hw * 0.5f, by - lidH * 2.4f, cx + hw * 0.5f, by - lidH, 1.5f);
                // Body outline
                g.drawLine(bx,        by, bx,        by + bh, 1.5f);
                g.drawLine(bx + bw,   by, bx + bw,   by + bh, 1.5f);
                g.drawLine(bx,        by + bh, bx + bw, by + bh, 1.5f);
                // Inner stripes
                for (int i = 1; i <= 3; ++i)
                {
                    float sx = bx + bw * (i / 4.0f);
                    g.drawLine(sx, by + r * 0.12f, sx, by + bh - r * 0.08f, 1.0f);
                }
            }
            else if (icon == IconType::Play)
            {
                // ── Play triangle ──────────────────────────────────────────
                float tr = r * 0.42f;
                Path tri;
                tri.addTriangle(cx - tr * 0.6f, cy - tr,
                                cx - tr * 0.6f, cy + tr,
                                cx + tr,         cy);
                g.setColour(col);
                g.fillPath(tri);
            }
            else if (icon == IconType::Pause)
            {
                // ── Two vertical bars ──────────────────────────────────────
                float bh2 = r * 0.55f;
                float bw2 = r * 0.20f;
                float gap  = r * 0.18f;
                g.setColour(col);
                g.fillRoundedRectangle(cx - gap * 0.5f - bw2, cy - bh2 * 0.5f, bw2, bh2, 2.0f);
                g.fillRoundedRectangle(cx + gap * 0.5f,       cy - bh2 * 0.5f, bw2, bh2, 2.0f);
            }
            else if (icon == IconType::Clear)
            {
                // ── X mark ────────────────────────────────────────────────
                float cr2 = r * 0.32f;
                g.setColour(col);
                g.drawLine(cx - cr2, cy - cr2, cx + cr2, cy + cr2, 2.0f);
                g.drawLine(cx + cr2, cy - cr2, cx - cr2, cy + cr2, 2.0f);
            }
            else
            {
                // ── Plain text (cue labels A-E, SYNC) ─────────────────────
                g.setFont(Font(Font::getDefaultSansSerifFontName(),
                               btn.getHeight() * 0.32f, Font::bold));
                g.setColour(col);
                g.drawText(btn.getButtonText(), btn.getLocalBounds(),
                           Justification::centred, true);
            }
        }
    };

    // One LAF per cue + 4 control buttons
    std::array<std::unique_ptr<CircleButtonLAF>, 8> cueLAFs;
    std::unique_ptr<CircleButtonLAF> clearLAF;
    std::unique_ptr<CircleButtonLAF> playLAF;
    std::unique_ptr<CircleButtonLAF> pauseLAF;
    std::unique_ptr<CircleButtonLAF> syncCircleLAF;
    std::unique_ptr<CircleButtonLAF> deleteLAF;
    
    TextButton syncButton{ "SYNC" };
    DJAudioPlayer* otherPlayer{ nullptr };


    // Layout tracking — set in resized(), used in paint() for section dividers
    float jogCentreY     { 0.0f };
    int   sectionTopSliders { 0 };
    int   sectionTopCues    { 0 };
    int   sectionTopEQ      { 0 };
    int   sectionTopBPM     { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeckGUI)
};
