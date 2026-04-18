#include "../JuceLibraryCode/JuceHeader.h"
#include "DeckGUI.h"
#include <array>

//==============================================================================
DeckGUI::DeckGUI(DJAudioPlayer* _player,
                AudioFormatManager & formatManagerToUse,
                AudioThumbnailCache & cacheToUse)
    : waveformDisplay(formatManagerToUse, cacheToUse),
      player(_player)
{
    // ---- Buttons ----
    // Play and stop are now circular — hide old rectangular versions
    playButton.setVisible(false);
    stopButton.setVisible(false);
    // Load button hidden — tracks are loaded from the playlist
    loadButton.setVisible(false);

    // ---- Sliders ----
    addAndMakeVisible(volSlider);
    addAndMakeVisible(speedSlider);
    addAndMakeVisible(posSlider);
    addAndMakeVisible(lowSlider);
    addAndMakeVisible(midSlider);
    addAndMakeVisible(highSlider);
    addAndMakeVisible(syncButton);
    syncButton.addListener(this);

    // ---- Cue buttons — circular with per-cue colour, labelled A-E ----
    Colour cueColours[8] = {
        Colour(0xFFFFD700), Colour(0xFF00BFFF), Colour(0xFFFF4500), Colour(0xFF00FA9A),
        Colour(0xFFFF69B4), Colour(0xFFFFA500), Colour(0xFF7B68EE), Colour(0xFFADFF2F)
    };
    String cueLabels[8] = { "A", "B", "C", "D", "E", "F", "G", "H" };

    for (int i = 0; i < 8; ++i)
    {
        cueLAFs[i] = std::make_unique<CircleButtonLAF>(cueColours[i],
                                                        CircleButtonLAF::IconType::Text);
        addAndMakeVisible(cueButtons[i]);
        cueButtons[i].addListener(this);
        cueButtons[i].setComponentID(String(i));
        cueButtons[i].setButtonText(cueLabels[i]);
        cueButtons[i].setLookAndFeel(cueLAFs[i].get());
        cueButtons[i].setVisible(i < 8);
    }

    // Clear cues — grey border, CLR text
    clearLAF = std::make_unique<CircleButtonLAF>(Colour(0xFF666666),
                                                  CircleButtonLAF::IconType::Text);
    addAndMakeVisible(clearCuesButton);
    clearCuesButton.addListener(this);
    clearCuesButton.setLookAndFeel(clearLAF.get());
    clearCuesButton.setButtonText("CLR");

    // Play — green border, play triangle icon
    playLAF = std::make_unique<CircleButtonLAF>(Colour(0xFF1DB954),
                                                 CircleButtonLAF::IconType::Play);
    addAndMakeVisible(playButton);
    playButton.addListener(this);
    playButton.setLookAndFeel(playLAF.get());
    playButton.setButtonText("");

    // Pause — white border, pause icon
    pauseLAF = std::make_unique<CircleButtonLAF>(Colour(0xFFCCCCCC),
                                                  CircleButtonLAF::IconType::Pause);
    addAndMakeVisible(stopButton);
    stopButton.addListener(this);
    stopButton.setLookAndFeel(pauseLAF.get());
    stopButton.setButtonText("");

    // Sync — blue border, text
    syncCircleLAF = std::make_unique<CircleButtonLAF>(Colour(0xFF00BFFF),
                                                       CircleButtonLAF::IconType::Text);
    syncButton.setLookAndFeel(syncCircleLAF.get());
    syncButton.setButtonText("SYNC");

    // Delete — red border, DEL text. Hidden by default; shown only for extra decks.
    deleteLAF = std::make_unique<CircleButtonLAF>(Colour(0xFFFF3333),
                                                   CircleButtonLAF::IconType::Text);
    addAndMakeVisible(removeButton);
    removeButton.addListener(this);
    removeButton.setLookAndFeel(deleteLAF.get());
    removeButton.setButtonText("DEL");
    removeButton.setVisible(false);  // hidden until setOnRemove() is called

    auto styleSlider = [](Slider& s, Colour accent)
    {
        s.setSliderStyle(Slider::LinearVertical);
        s.setColour(Slider::thumbColourId,      accent);
        s.setColour(Slider::trackColourId,      Colour(0xFF2A2A2A));
        s.setColour(Slider::backgroundColourId, Colour(0xFF141414));
        s.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
    };

    styleSlider(volSlider,   Colour(0xFF1DB954));
    styleSlider(speedSlider, Colour(0xFF1DB954));
    styleSlider(posSlider,   Colour(0xFFFFFFFF));
    styleSlider(lowSlider,   Colour(0xFFE040FB));
    styleSlider(midSlider,   Colour(0xFFE040FB));
    styleSlider(highSlider,  Colour(0xFFE040FB));

    // BPM is now shown inside the jog wheel hub — label hidden
    bpmLabel.setVisible(false);

    auto styleLabel = [](Label& l, const String& text)
    {
        l.setText(text, dontSendNotification);
        l.setColour(Label::textColourId, Colour(0xFF888888));
        l.setFont(Font(Font::getDefaultSansSerifFontName(), 10.0f, Font::bold));
        l.setJustificationType(Justification::centred);
    };
    styleLabel(volLabel,   "VOL");
    styleLabel(speedLabel, "SPD");
    styleLabel(posLabel,   "PTCH");
    styleLabel(lowLabel,   "LOW");
    styleLabel(midLabel,   "MID");
    styleLabel(highLabel,  "HI");

    addAndMakeVisible(volLabel);
    addAndMakeVisible(speedLabel);
    addAndMakeVisible(posLabel);
    addAndMakeVisible(lowLabel);
    addAndMakeVisible(midLabel);
    addAndMakeVisible(highLabel);

    // ---- EQ sliders ----
    lowSlider.addListener(this);
    midSlider.addListener(this);
    highSlider.addListener(this);

    lowSlider.setRange(0.01, 2.0);
    midSlider.setRange(0.01, 2.0);
    highSlider.setRange(0.01, 2.0);
    lowSlider.setValue(1.0);
    midSlider.setValue(1.0);
    highSlider.setValue(1.0);

    // ---- Waveform ----
    addAndMakeVisible(waveformDisplay);

    // Clicking/scrolling the waveform seeks the player
    waveformDisplay.onSeek = [this](double pos)
    {
        player->setPositionRelative(pos);
    };

    // ---- Main button listeners ----
    loadButton.addListener(this);

    // ---- Other sliders setup ----
    volSlider.addListener(this);
    speedSlider.addListener(this);
    posSlider.addListener(this);

    volSlider.setRange(0.0, 2.0);
    volSlider.setValue(1.0);
    speedSlider.setRange(0.5, 2.0);   // 0.5x = half speed, 2.0x = double speed
    speedSlider.setValue(1.0);
    posSlider.setRange(-6.0, 6.0);    // ±6 semitones pitch shift
    posSlider.setValue(0.0);

    startTimer(500);
}

DeckGUI::~DeckGUI()
{
    stopTimer();

    // MUST clear LookAndFeel pointers before the LAF objects are destroyed.
    // JUCE holds weak references to L&Fs and asserts if they're deleted while
    // still attached to a component.
    for (auto& btn : cueButtons)
        btn.setLookAndFeel(nullptr);

    clearCuesButton.setLookAndFeel(nullptr);
    playButton.setLookAndFeel(nullptr);
    stopButton.setLookAndFeel(nullptr);
    syncButton.setLookAndFeel(nullptr);
    removeButton.setLookAndFeel(nullptr);
}

void DeckGUI::paint(Graphics& g)
{
    const int w = getWidth();
    const int h = getHeight();

    // ── Full background — pure black ────────────────────────────────────────
    g.fillAll(Colour(0xFF000000));

    // ════════════════════════════════════════════════════════════════════════
    // ── Custom per-deck header ───────────────────────────────────────────────
    // ════════════════════════════════════════════════════════════════════════
    {
        const int hH  = headerH;
        const int pad = 10;

        // Header background
        g.setColour(Colour(0xFF080808));
        g.fillRect(0, 0, w, hH);

        // Bottom border of header
        g.setColour(deckAccentColour.withAlpha(0.35f));
        g.fillRect(0, hH - 1, w, 1);

        // Left accent stripe
        g.setColour(deckAccentColour);
        g.fillRect(0, 0, 3, hH);

        int x = pad + 3; // start after accent stripe

        // ── 1. Deck number (large, bold) ─────────────────────────────────────
        const int numW = 44;
        g.setFont(Font(Font::getDefaultSansSerifFontName(), 44.0f, Font::bold));
        g.setColour(deckAccentColour);
        g.drawText(String(deckNumber), x, 0, numW, hH, Justification::centredLeft, false);
        x += numW + 8;

        // ── 2. Album art card (rounded square) ───────────────────────────────
        const int artSize = hH - 12;
        Rectangle<int> artRect(x, 6, artSize, artSize);

        if (albumArt.isValid())
        {
            Path clip;
            clip.addRoundedRectangle(artRect.toFloat(), 6.0f);
            g.saveState();
            g.reduceClipRegion(clip);
            g.drawImage(albumArt, artRect.toFloat(),
                        RectanglePlacement::centred | RectanglePlacement::fillDestination);
            g.restoreState();
        }
        else
        {
            g.setColour(Colour(0xFF111111));
            g.fillRoundedRectangle(artRect.toFloat(), 6.0f);
            g.setColour(deckAccentColour.withAlpha(0.3f));
            g.drawRoundedRectangle(artRect.toFloat(), 6.0f, 1.0f);
            g.setFont(Font(18.0f));
            g.setColour(deckAccentColour.withAlpha(0.4f));
            g.drawText(String::fromUTF8("\xE2\x99\xAB"), artRect, Justification::centred, false);
        }
        x += artSize + 10;

        // ── 3. Track title (top) + artist name (below) ───────────────────────
        const int dividerX = w - 100;
        const int textW    = jmax(0, dividerX - x - 8);

        if (textW > 20)
        {
            // Title on top row
            g.setFont(Font(Font::getDefaultSansSerifFontName(), 16.0f, Font::bold));
            g.setColour(Colours::white.withAlpha(0.92f));
            String title = trackTitle.isEmpty() ? "No Track Loaded" : trackTitle;
            g.drawText(title, x, 8, textW, 24, Justification::centredLeft, true);

            // Artist below title
            g.setFont(Font(Font::getDefaultSansSerifFontName(), 12.0f, Font::plain));
            g.setColour(Colour(0xFF888899));
            String artist = trackArtist.isEmpty() ? "" : trackArtist;
            g.drawText(artist, x, 36, textW, 18, Justification::centredLeft, true);
        }

        // ── 4. Vertical divider ───────────────────────────────────────────────
        g.setColour(Colour(0xFF2A2A2A));
        g.fillRect(dividerX, 10, 1, hH - 20);

        // ── 5. Timestamp — current position only, large bold ─────────────────
        {
            double pos = player->getPositionRelative();
            double len = player->getLengthInSeconds();
            double cur = pos * len;

            auto fmt = [](double secs) -> String
            {
                if (secs <= 0 || !std::isfinite(secs)) return "0:00";
                int m = (int)secs / 60;
                int s = (int)secs % 60;
                return String(m) + ":" + (s < 10 ? "0" : "") + String(s);
            };

            int tsX = dividerX + 6;
            int tsW = w - tsX - 4;

            g.setFont(Font(Font::getDefaultSansSerifFontName(), 26.0f, Font::bold));
            g.setColour(deckAccentColour);
            g.drawText(fmt(cur), tsX, 0, tsW, hH, Justification::centred, false);
        }
    }
    // ── End custom header ────────────────────────────────────────────────────

    // ── Jog wheel ───────────────────────────────────────────────────────────
    const int colW    = 44;
    const int rColW   = 90;
    const int jogW    = w - colW - rColW;
    // Match resized(): jogZoneH = contentH - sliderZone, jogSize = jmin(jogW, jogZoneH) - 16
    const int headerWaveH_ = 44;
    const int contentH_    = h - (headerH + headerWaveH_);
    const int sliderZone_  = 16 + 120 + 14 + 6;
    const int jogZoneH_    = contentH_ - sliderZone_;
    const float jogSize    = (float)(jmin(jogW, jogZoneH_) - 16) * 0.93f;
    // Centre X shifted slightly right of the middle column centre
    const float jogX      = colW + jogW / 2.0f + 28.0f;
    const float jogY      = jogCentreY;
    const float jogRadius = jogSize / 2.0f;

    // ── Outer glow halo ──────────────────────────────────────────────────────
    for (int ring = 6; ring >= 1; --ring)
    {
        float extra = ring * 3.0f;
        g.setColour(deckAccentColour.withAlpha(0.04f * ring));
        g.drawEllipse(jogX - jogRadius - extra, jogY - jogRadius - extra,
                      jogSize + extra * 2, jogSize + extra * 2, 1.0f);
    }

    // ── Outer neon ring (thick, bright) ─────────────────────────────────────
    g.setColour(deckAccentColour.withAlpha(0.95f));
    g.drawEllipse(jogX - jogRadius, jogY - jogRadius, jogSize, jogSize, 3.5f);

    // ── Inner detail ring (thin, slightly inside) ─────────────────────────────
    float innerR = jogRadius - 8.0f;
    g.setColour(deckAccentColour.withAlpha(0.35f));
    g.drawEllipse(jogX - innerR, jogY - innerR, innerR * 2, innerR * 2, 1.0f);

    // ── Disc face fill — clip to circle ──────────────────────────────────────
    {
        Path discClip;
        discClip.addEllipse(jogX - jogRadius + 2, jogY - jogRadius + 2,
                            jogSize - 4, jogSize - 4);
        g.saveState();
        g.reduceClipRegion(discClip);

        // Base: rich dark purple/black
        g.setColour(Colour(0xFF0A0008));
        g.fillEllipse(jogX - jogRadius + 2, jogY - jogRadius + 2, jogSize - 4, jogSize - 4);

        // Abstract colourful art — layered radial/diagonal gradients like the screenshot
        // Layer 1: hot pink/magenta sweep from bottom-left
        {
            ColourGradient cg(deckAccentColour.withAlpha(0.75f),
                              jogX - jogRadius * 0.6f, jogY + jogRadius * 0.5f,
                              Colour(0x00000000),
                              jogX + jogRadius * 0.4f, jogY - jogRadius * 0.6f, true);
            g.setGradientFill(cg);
            g.fillEllipse(jogX - jogRadius + 2, jogY - jogRadius + 2, jogSize - 4, jogSize - 4);
        }
        // Layer 2: deep purple/violet from top-right
        {
            ColourGradient cg(Colour(0xCC6600AA),
                              jogX + jogRadius * 0.5f, jogY - jogRadius * 0.5f,
                              Colour(0x00000000),
                              jogX - jogRadius * 0.3f, jogY + jogRadius * 0.3f, true);
            g.setGradientFill(cg);
            g.fillEllipse(jogX - jogRadius + 2, jogY - jogRadius + 2, jogSize - 4, jogSize - 4);
        }
        // Layer 3: warm orange/red streak from bottom
        {
            ColourGradient cg(Colour(0x88FF3300),
                              jogX, jogY + jogRadius * 0.7f,
                              Colour(0x00000000),
                              jogX, jogY - jogRadius * 0.2f, false);
            g.setGradientFill(cg);
            g.fillEllipse(jogX - jogRadius + 2, jogY - jogRadius + 2, jogSize - 4, jogSize - 4);
        }
        // Layer 4: diagonal light streak (bright highlight across disc)
        {
            ColourGradient cg(Colour(0x55FFFFFF),
                              jogX - jogRadius * 0.7f, jogY - jogRadius * 0.5f,
                              Colour(0x00000000),
                              jogX + jogRadius * 0.3f, jogY + jogRadius * 0.3f, false);
            g.setGradientFill(cg);
            g.fillEllipse(jogX - jogRadius + 2, jogY - jogRadius + 2, jogSize - 4, jogSize - 4);
        }

        // Vinyl groove lines — subtle concentric circles over the art
        for (int ring = 2; ring <= 10; ++ring)
        {
            float r = jogRadius * (0.18f + ring * 0.075f);
            if (r > jogRadius - 10) break;
            g.setColour(Colour(0x18000000));
            g.drawEllipse(jogX - r, jogY - r, r * 2, r * 2, 0.8f);
        }

        g.restoreState();
    }

    // ── Centre hub (dark pill over art, showing BPM) ─────────────────────────
    {
        float hubR = jogRadius * 0.30f;
        // Dark semi-transparent circle
        g.setColour(Colour(0xEE0A0A0A));
        g.fillEllipse(jogX - hubR, jogY - hubR, hubR * 2, hubR * 2);
        // Accent ring around hub
        g.setColour(deckAccentColour.withAlpha(0.6f));
        g.drawEllipse(jogX - hubR, jogY - hubR, hubR * 2, hubR * 2, 1.5f);

        // BPM value in centre
        double bpm = player->getBPM();
        String bpmStr  = bpm > 0 ? String(bpm, 1) : "--.-";

        g.setFont(Font(Font::getDefaultSansSerifFontName(), hubR * 0.55f, Font::bold));
        g.setColour(Colours::white.withAlpha(0.95f));
        g.drawText(bpmStr,
                   (int)(jogX - hubR), (int)(jogY - hubR * 0.5f),
                   (int)(hubR * 2), (int)(hubR * 0.8f),
                   Justification::centred, false);

        g.setFont(Font(Font::getDefaultSansSerifFontName(), hubR * 0.28f, Font::plain));
        g.setColour(Colour(0xFF888888));
        g.drawText("BPM",
                   (int)(jogX - hubR), (int)(jogY + hubR * 0.05f),
                   (int)(hubR * 2), (int)(hubR * 0.4f),
                   Justification::centred, false);
    }

    // ── Section dividers ────────────────────────────────────────────────────
    g.setColour(Colour(0xFF1A1A1A));
    g.fillRect(0, sectionTopSliders - 2, w, 1);

    // Thin vertical separator between the two slider groups
    int groupSepX = w / 2;
    g.setColour(Colour(0xFF222222));
    g.fillRect(groupSepX, sectionTopSliders, 1, 8);

    // ── Group labels above sliders ────────────────────────────────────────────
    g.setFont(Font(Font::getDefaultSansSerifFontName(), 8.0f, Font::bold));
    g.setColour(deckAccentColour.withAlpha(0.4f));
    g.drawText("PLAYBACK", 2, sectionTopSliders - 12, w / 2 - 4, 10,
               Justification::centredLeft, false);
    g.setColour(Colour(0xFF6A3FA0));
    g.drawText("EQ", groupSepX + 4, sectionTopSliders - 12, w / 2 - 8, 10,
               Justification::centredLeft, false);

    // ── Slider value readouts (drawn above each slider) ───────────────────────
    {
        const int numSliders = 6;
        const int groupGap   = 8;
        const int slotW      = (w - groupGap) / numSliders;
        const int valueH     = 16;

        Slider* sliders[6] = { &volSlider, &speedSlider, &posSlider,
                               &lowSlider,  &midSlider,   &highSlider };

        // Format helpers
        auto fmt = [](Slider* s, int idx) -> String
        {
            double v = s->getValue();
            if (idx == 0) // VOL — show as percentage
                return String((int)std::round(v * 100)) + "%";
            if (idx == 1) // SPD — show as multiplier
                return String(v, 2) + "x";
            if (idx == 2) // PITCH — show semitones with sign
                return (v >= 0 ? "+" : "") + String(v, 1);
            // EQ — show as dB-like gain
            return String(v, 2);
        };

        g.setFont(Font(Font::getDefaultSansSerifFontName(), 10.0f, Font::bold));

        for (int i = 0; i < numSliders; ++i)
        {
            int xOffset = i < 3 ? 0 : groupGap;
            int slotX   = i * slotW + xOffset;

            // Colour matches slider accent: playback = green, EQ = purple
            Colour valCol = (i < 3) ? Colour(0xFF1DB954) : Colour(0xFFBB88FF);
            if (i == 2) valCol = Colour(0xFFFFFFFF); // pitch = white
            if (i == 0) valCol = deckAccentColour;   // vol = deck accent

            g.setColour(valCol);
            g.drawText(fmt(sliders[i], i),
                       slotX, sectionTopSliders,
                       slotW, valueH,
                       Justification::centred, false);
        }
    }

    // Outer border
    g.setColour(Colour(0xFF1A1A1A));
    g.drawRect(getLocalBounds(), 1);
}

void DeckGUI::resized()
{
    const int w = getWidth();
    const int h = getHeight();

    // ── Waveform strip ───────────────────────────────────────────────────────
    const int headerWaveH = 44;
    waveformDisplay.setBounds(0, headerH, w, headerWaveH);

    int contentTop = headerH + headerWaveH;
    int contentH   = h - contentTop;

    // ── Fixed slider zone at the very bottom ─────────────────────────────────
    const int valueH   = 16;   // value readout above each slider
    const int labelH   = 14;   // label below each slider
    const int sliderH  = 120;  // taller sliders
    const int sliderZone = valueH + sliderH + labelH + 6;

    // Jog zone = everything above the slider zone
    const int jogZoneH = contentH - sliderZone;

    // Column widths
    const int colW  = 44;
    const int rColW = 90;
    const int jogW  = w - colW - rColW;

    // Jog disc: fit inside jogZoneH
    const int jogSize = jmin(jogW, jogZoneH) - 16;
    const int jogTop  = contentTop + 28;

    // Store jog centre for paint()
    jogCentreY = (float)(jogTop + jogSize / 2);

    // ── LEFT column: cue buttons A-H + CLR ───────────────────────────────────
    {
        const int numCues  = 8;
        const int numTotal = numCues + 1;
        const int btnD     = jlimit(28, 38, (jogSize - (numTotal - 1) * 5) / numTotal);
        const int gap      = jmin(8, (jogSize - btnD * numTotal) / jmax(1, numTotal - 1));
        const int totalH   = btnD * numTotal + gap * (numTotal - 1);
        int startY = jogTop + (jogSize - totalH) / 2;
        if (startY < contentTop + 2) startY = contentTop + 2;

        int cx = colW / 2;
        for (int i = 0; i < numCues; ++i)
            cueButtons[i].setBounds(cx - btnD / 2, startY + i * (btnD + gap), btnD, btnD);

        clearCuesButton.setBounds(cx - btnD / 2,
                                  startY + numCues * (btnD + gap) + 4,
                                  btnD, btnD);
    }

    // ── RIGHT column: fully vertical stack — DEL top, SYNC, PAUSE, PLAY bottom
    {
        const int btnD = 38;
        const int pad  = 6;
        int rx    = w - btnD - pad;   // x position (right-aligned in right column)
        int playY = jogTop + jogSize - btnD;   // play at jog bottom

        playButton.setBounds  (rx, playY,                        btnD, btnD);
        stopButton.setBounds  (rx, playY - (btnD + pad),         btnD, btnD);
        syncButton.setBounds  (rx, playY - (btnD + pad) * 2,     btnD, btnD);
        removeButton.setBounds(rx, playY - (btnD + pad) * 3,     btnD, btnD);
    }

    // ── Slider zone: pinned to deck bottom, closing gap with playlist header ──
    // Also gives more breathing room between jog and sliders
    int sliderTop = h - (valueH + sliderH + labelH + 4);
    sectionTopSliders = sliderTop;
    sectionTopEQ      = sliderTop;
    sectionTopCues    = sliderTop;
    sectionTopBPM     = sliderTop;

    const int numSliders = 6;
    const int groupGap   = 8;
    const int slotW      = (w - groupGap) / numSliders;

    Slider* sliders[6] = { &volSlider, &speedSlider, &posSlider,
                           &lowSlider,  &midSlider,   &highSlider };
    Label*  labels[6]  = { &volLabel,  &speedLabel,  &posLabel,
                           &lowLabel,  &midLabel,    &highLabel  };

    for (int i = 0; i < numSliders; ++i)
    {
        int xOffset = i < 3 ? 0 : groupGap;
        int slotX   = i * slotW + xOffset;
        sliders[i]->setBounds(slotX, sliderTop + valueH,           slotW, sliderH);
        labels[i]->setBounds (slotX, sliderTop + valueH + sliderH, slotW, labelH);
    }

    loadButton.setBounds(0, 0, 0, 0); // hidden
}

// ── All logic below is UNCHANGED ─────────────────────────────────────────────

void DeckGUI::buttonClicked(Button* button)
{
    if (button == &playButton)
    {
        player->start();
    }
    else if (button == &stopButton)
    {
        player->stop();
    }
    else if (button == &loadButton)
    {
        auto fileChooserFlags = FileBrowserComponent::canSelectFiles;
        fChooser.launchAsync(fileChooserFlags, [this](const FileChooser& chooser)
        {
            File chosenFile = chooser.getResult();
            if (chosenFile.exists())
            {
                juce::URL fileURL{ chosenFile };
                loadTrack(fileURL);  // reuse loadTrack which now parses metadata
            }
        });
    }
    else if (button == &removeButton)
    {
        if (onRemoveCallback)
            onRemoveCallback();
    }
    else if (button == &syncButton)
    {
        if (otherPlayer == nullptr) return;

        double myBPM    = player->getBPM();
        double otherBPM = otherPlayer->getBPM();

        if (myBPM <= 0 || otherBPM <= 0)
        {
            DBG("Sync failed: BPM not detected on one or both decks");
            return;
        }

        double newSpeed = otherPlayer->getSpeed() * (otherBPM / myBPM);
        newSpeed = jlimit(0.1, 4.0, newSpeed);
        player->setSpeed(newSpeed);
        speedSlider.setValue(newSpeed, dontSendNotification);

        DBG("Synced: myBPM=" + String(myBPM) + " otherBPM=" + String(otherBPM)
            + " newSpeed=" + String(newSpeed));
    }
    else if (button == &clearCuesButton)
    {
        player->clearAllCues();
        updateCueDisplay();
        DBG("All cues cleared");
    }
    else
    {
        int index = button->getComponentID().getIntValue();
        if (index < 0 || index > 7) return;

        double cuePos = player->getCue(index);
        if (cuePos >= 0.0)
        {
            // Cue already set — jump to it
            player->jumpToCue(index);
            DBG("Jumped to cue " + String(index) + " at " + String(cuePos) + "s");
        }
        else
        {
            // Cue not set — set it at current position
            player->setCue(index);
            DBG("Set cue " + String(index) + " at " + String(player->getCue(index)) + "s");
        }
        updateCueDisplay();
    }
}

void DeckGUI::sliderValueChanged(Slider* slider)
{
    if (slider == &volSlider) player->setGain(slider->getValue());

    // Speed and pitch are independent — combined multiplicatively
    if (slider == &speedSlider || slider == &posSlider)
    {
        double speedMult  = speedSlider.getValue();  // 0.5–2.0
        double pitchSemi  = posSlider.getValue();    // -6 to +6 semitones
        double pitchRatio = std::pow(2.0, pitchSemi / 12.0);
        player->setSpeed(speedMult * pitchRatio);
    }

    if (slider == &lowSlider)  player->setLowGain(slider->getValue());
    if (slider == &midSlider)  player->setMidGain(slider->getValue());
    if (slider == &highSlider) player->setHighGain(slider->getValue());

    // Repaint the slider value readout area
    repaint(0, sectionTopSliders, getWidth(), 20);
}

bool DeckGUI::isInterestedInFileDrag(const StringArray& files)
{
    return true;
}

void DeckGUI::filesDropped(const StringArray& files, int x, int y)
{
    if (files.size() == 1)
        player->loadURL(URL{ File{ files[0] } });
}

void DeckGUI::timerCallback()
{
    waveformDisplay.setPositionRelative(player->getPositionRelative());

    // BPM is now painted in the jog hub — just repaint the jog area + header
    repaint(0, 0, getWidth(), headerH);
    repaint(0, (int)jogCentreY - (int)(getWidth() * 0.5f),
            getWidth(), (int)(getWidth()));

    // Keep cue button visuals in sync (cues can be set externally / loaded from file)
    updateCueDisplay();
}

void DeckGUI::updateCueDisplay()
{
    static const Colour cueColours[8] = {
        Colour(0xFFFFD700), Colour(0xFF00BFFF), Colour(0xFFFF4500), Colour(0xFF00FA9A),
        Colour(0xFFFF69B4), Colour(0xFFFFA500), Colour(0xFF7B68EE), Colour(0xFFADFF2F)
    };
    static const String cueLabels[8] = { "A", "B", "C", "D", "E", "F", "G", "H" };

    double len = player->getLengthInSeconds();
    std::array<WaveformDisplay::CueMarker, 8> markers;

    for (int i = 0; i < 8; ++i)
    {
        double cuePos = player->getCue(i);
        bool isSet = (cuePos >= 0.0);

        // Marker for waveform
        if (isSet && len > 0.0)
        {
            markers[i].relPos = cuePos / len;
            markers[i].colour = cueColours[i];
            markers[i].label  = cueLabels[i];
        }
        else
        {
            markers[i].relPos = -1.0;
        }

        // Button visual: bright border + lit when set, dim when unset.
        // We update the LAF border colour brightness to signal state.
        if (cueLAFs[i])
        {
            // Replace with a brighter or dimmer version
            Colour col = isSet ? cueColours[i] : cueColours[i].withAlpha(0.35f);
            cueLAFs[i]->borderColour = col;
        }
        cueButtons[i].repaint();
    }
    waveformDisplay.setCueMarkers(markers);
}

void DeckGUI::loadTrack(juce::URL fileURL)
{
    player->loadURL(fileURL);
    waveformDisplay.loadURL(fileURL);

    // Parse title / artist from filename (format: "Artist - Title" or just "Title")
    String filename = fileURL.getLocalFile().getFileNameWithoutExtension();
    if (filename.contains(" - "))
    {
        trackArtist = filename.upToFirstOccurrenceOf(" - ", false, false).trim();
        trackTitle  = filename.fromFirstOccurrenceOf(" - ", false, false).trim();
    }
    else
    {
        trackTitle  = filename;
        trackArtist = "";
    }

    lowSlider.setValue(player->getLowGain(),   juce::NotificationType::dontSendNotification);
    midSlider.setValue(player->getMidGain(),   juce::NotificationType::dontSendNotification);
    highSlider.setValue(player->getHighGain(), juce::NotificationType::dontSendNotification);

    // Restore cue visuals from saved cue data
    updateCueDisplay();

    repaint();
}

void DeckGUI::setOnRemove(std::function<void()> callback)
{
    onRemoveCallback = callback;
    removeButton.setVisible(true);
}
