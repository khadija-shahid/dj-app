#include <JuceHeader.h>
#include "DeckGUI.h"
#include "PlaylistComponent.h"


PlaylistComponent::CustomHeader::CustomHeader(PlaylistComponent& o) : owner(o)
{
    addAndMakeVisible(addTrackBtn);
    addAndMakeVisible(addDeckBtn);

    addTrackBtn.setColour(TextButton::buttonColourId,  Colour(0xFF1DB954));
    addTrackBtn.setColour(TextButton::textColourOffId, Colours::black);
    addDeckBtn.setColour(TextButton::buttonColourId,   Colour(0xFF222233));
    addDeckBtn.setColour(TextButton::textColourOffId,  Colours::white);

    addTrackBtn.addListener(this);
    addDeckBtn.addListener(this);
}

void PlaylistComponent::CustomHeader::paint(Graphics& g)
{
    const int w = getWidth();
    const int h = getHeight();

    g.fillAll(Colour(0xFF000000));

    // Column separators
    g.setColour(Colour(0xFF1A1A1A));
    int x0 = removeColW;
    int x1 = x0 + titleColW;
    int x2 = x1 + deckColW;
    int x3 = x2 + durColW;
    g.fillRect(x0, 0, 1, h);
    g.fillRect(x1, 0, 1, h);
    g.fillRect(x2, 0, 1, h);
    g.fillRect(x3, 0, 1, h);

    // Column labels
    g.setFont(Font(Font::getDefaultSansSerifFontName(), 14.0f, Font::bold));
    g.setColour(Colour(0xFF555555));
    g.drawText("REM",      2,       0, removeColW - 4, h, Justification::centred,     true);
    g.drawText("TRACK",    x0 + 6,  0, titleColW  - 8, h, Justification::centredLeft, true);
    g.drawText("DECK",     x1 + 4,  0, deckColW   - 6, h, Justification::centredLeft, true);
    g.drawText("DUR",      x2 + 2,  0, durColW    - 4, h, Justification::centred,     true);
    g.drawText("WAVEFORM", x3 + 4,  0, w - x3 - 4,    h, Justification::centredLeft, true);

    // Bottom border
    g.setColour(Colour(0xFF1A1A1A));
    g.fillRect(0, h - 1, w, 1);
}

void PlaylistComponent::CustomHeader::resized()
{
    const int w   = getWidth();
    const int h   = getHeight();
    const int pad = 4;
    const int btnH = h - pad * 2;
    const int btnW = 105;

    addTrackBtn.setBounds(w - pad - btnW * 2 - pad, pad, btnW, btnH);
    addDeckBtn.setBounds (w - pad - btnW,            pad, btnW, btnH);
}

void PlaylistComponent::CustomHeader::buttonClicked(Button* btn)
{
    if (btn == &addTrackBtn)
    {
        owner.fChooser.launchAsync(
            FileBrowserComponent::canSelectFiles | FileBrowserComponent::canSelectMultipleItems,
            [&owner = owner](const FileChooser& chooser)
            {
                for (auto& f : chooser.getResults())
                    owner.loadFileIntoLibrary(URL{ f });
            });
    }
    else if (btn == &addDeckBtn)
    {
        if (owner.onAddDeck) owner.onAddDeck();
    }
}

// ── PlaylistComponent ─────────────────────────────────────────────────────────

PlaylistComponent::PlaylistComponent(AudioFormatManager& _formatManager,
                                     DeckGUI* _deck1,
                                     DeckGUI* _deck2)
    : formatManager(_formatManager),
      deck1(_deck1),
      deck2(_deck2)
{
    // Four columns: remove, title, deck, waveform
    tableComponent.getHeader().addColumn("Rem",      COL_REMOVE, 30,  30,  30,
                                         TableHeaderComponent::notResizableOrSortable);
    tableComponent.getHeader().addColumn("Track",    COL_TITLE,  200, 120, -1,
                                         TableHeaderComponent::notResizableOrSortable);
    tableComponent.getHeader().addColumn("Deck",     COL_DECK,   90,  70,  120,
                                         TableHeaderComponent::notResizableOrSortable);
    tableComponent.getHeader().addColumn("Dur",      COL_DUR,    60,  60,  60,
                                         TableHeaderComponent::notResizableOrSortable);
    tableComponent.getHeader().addColumn("Waveform", COL_WAVE,   400, 200, -1,
                                         TableHeaderComponent::notResizableOrSortable);

    tableComponent.setModel(this);
    tableComponent.setRowHeight(36);
    tableComponent.getHeader().setVisible(false);
    if (auto* vp = tableComponent.getViewport())
        vp->setScrollBarsShown(true, false);  // vertical only, no horizontal

    tableComponent.setColour(ListBox::backgroundColourId, Colour(0xFF000000));
    tableComponent.setColour(ListBox::outlineColourId,    Colour(0xFF1A1A1A));

    customHeader = std::make_unique<CustomHeader>(*this);
    addAndMakeVisible(*customHeader);
    addAndMakeVisible(tableComponent);
}

PlaylistComponent::~PlaylistComponent()
{
    tableComponent.setModel(nullptr);
}

void PlaylistComponent::paint(juce::Graphics& g)
{
    g.fillAll(Colour(0xFF000000));
}

void PlaylistComponent::resized()
{
    const int w    = getWidth();
    const int h    = getHeight();
    const int hdrH = 48;

    const int removeColW = 30;   // smaller remove column
    const int deckColW   = 90;
    const int durColW    = 55;
    const int titleColW  = jmax(120, w / 4);
    // waveform column takes exactly whatever remains — no jmax to prevent overflow
    const int waveColW   = w - removeColW - titleColW - deckColW - durColW;

    tableComponent.getHeader().setColumnWidth(COL_REMOVE, removeColW);
    tableComponent.getHeader().setColumnWidth(COL_TITLE,  titleColW);
    tableComponent.getHeader().setColumnWidth(COL_DECK,   deckColW);
    tableComponent.getHeader().setColumnWidth(COL_DUR,    durColW);
    tableComponent.getHeader().setColumnWidth(COL_WAVE,   waveColW);

    customHeader->removeColW = removeColW;
    customHeader->titleColW  = titleColW;
    customHeader->deckColW   = deckColW;
    customHeader->durColW    = durColW;

    customHeader->setBounds(0, 0, w, hdrH);
    tableComponent.setBounds(0, hdrH, w, h - hdrH);
}

int PlaylistComponent::getNumRows() { return (int)tracks.size(); }

void PlaylistComponent::paintRowBackground(Graphics& g, int rowNumber,
                                           int /*w*/, int /*h*/, bool rowIsSelected)
{
    if (rowIsSelected)
        g.fillAll(Colour(0xFF1A1A00).withAlpha(0.8f));
    else if (rowNumber % 2 == 0)
        g.fillAll(Colour(0xFF080808));
    else
        g.fillAll(Colour(0xFF000000));
}

void PlaylistComponent::drawBottomUpWaveform(Graphics& g, AudioThumbnail* thumb,
                                              Rectangle<int> area)
{
    if (thumb == nullptr || !thumb->isFullyLoaded()) return;

    const int w = area.getWidth();
    const int h = area.getHeight();
    const int ax = area.getX();
    const int ay = area.getY();
    const double totalLen = thumb->getTotalLength();
    if (totalLen <= 0.0) return;

    // Render full waveform into offscreen image
    Image waveImg(Image::ARGB, w, h, true);
    {
        Graphics wg(waveImg);
        wg.setColour(Colours::white);
        thumb->drawChannel(wg, Rectangle<int>(0, 0, w, h), 0.0, totalLen, 0, 1.0f);
    }

    const int barW   = 2;
    const int gap    = 1;
    const int stride = barW + gap;
    const int numBars = w / stride;
    const int midY   = h / 2;

    // Yellow palette: bright gold/amber
    const Colour barColour(0xFFE8C000);

    for (int i = 0; i < numBars; ++i)
    {
        int barX = i * stride;

        int topRow = midY;
        for (int row = 0; row < midY; ++row)
        {
            if (waveImg.getPixelAt(barX, row).getBrightness() > 0.05f)
            {
                topRow = row;
                break;
            }
        }

        int halfH = midY - topRow;
        int barH  = jmax(2, halfH * 2);
        int barY  = h - barH;

        g.setColour(barColour.withAlpha(0.88f));
        g.fillRect(ax + barX, ay + barY, barW, barH);
    }
}

void PlaylistComponent::paintCell(Graphics& g, int rowNumber, int columnId,
                                  int width, int height, bool rowIsSelected)
{
    if (rowNumber >= (int)tracks.size()) return;

    if (columnId == COL_TITLE)
    {
        g.setFont(Font(Font::getDefaultSansSerifFontName(), 15.0f, Font::bold));
        g.setColour(rowIsSelected ? Colour(0xFFE8C000) : Colours::white.withAlpha(0.90f));
        g.drawText(tracks[rowNumber].filename, 8, 0, width - 12, height,
                   Justification::centredLeft, true);
    }
    else if (columnId == COL_DUR)
    {
        g.setFont(Font(Font::getDefaultSansSerifFontName(), 11.0f, Font::plain));
        g.setColour(Colour(0xFF777777));
        g.drawText(tracks[rowNumber].duration, 2, 0, width - 4, height,
                   Justification::centred, true);
    }
    else if (columnId == COL_WAVE)
    {
        auto& thumb = tracks[rowNumber].thumb;
        if (thumb != nullptr && thumb->isFullyLoaded())
        {
            drawBottomUpWaveform(g, thumb.get(),
                                 Rectangle<int>(2, 1, width - 4, height - 2));
        }
        else
        {
            g.setColour(Colour(0xFF222200));
            g.setFont(Font(Font::getDefaultSansSerifFontName(), 9.0f, Font::plain));
            g.drawText("loading...", 4, 0, width - 8, height, Justification::centred, true);
        }
    }

    // Row bottom border
    g.setColour(Colour(0xFF111111));
    g.fillRect(0, height - 1, width, 1);
}

Component* PlaylistComponent::refreshComponentForCell(int rowNumber, int columnId,
                                                       bool /*isRowSelected*/,
                                                       Component* existing)
{
    if (columnId == COL_REMOVE)
    {
        TextButton* btn = dynamic_cast<TextButton*>(existing);
        if (btn == nullptr)
        {
            btn = new TextButton("X");
            btn->setColour(TextButton::buttonColourId,  Colour(0xFF1A0000));
            btn->setColour(TextButton::textColourOffId, Colour(0xFFFF4444));
        }
        btn->setComponentID("remove_" + String(rowNumber));
        btn->onClick = [this, rowNumber]() { removeTrack(rowNumber); };
        existing = btn;
    }
    else if (columnId == COL_DECK)
    {
        ComboBox* box = dynamic_cast<ComboBox*>(existing);
        if (box == nullptr)
        {
            box = new ComboBox();
            box->setLookAndFeel(&comboLAF);
        }

        box->clear(dontSendNotification);
        box->addItem("Select deck...", 99);
        box->addItem("Deck 1", 1);
        box->addItem("Deck 2", 2);
        for (int i = 0; i < (int)extraDecks.size(); ++i)
            box->addItem("Deck " + String(i + 3), i + 3);

        box->setSelectedId(99, dontSendNotification);
        box->setComponentID(String(rowNumber));

        box->onChange = [this, rowNumber, box]()
        {
            if (rowNumber >= (int)tracks.size()) return;
            int id = box->getSelectedId();
            if (id == 99) return;

            URL fileURL = tracks[rowNumber].fileURL;
            if      (id == 1) deck1->loadTrack(fileURL);
            else if (id == 2) deck2->loadTrack(fileURL);
            else
            {
                int idx = id - 3;
                if (idx >= 0 && idx < (int)extraDecks.size())
                    extraDecks[idx].gui->loadTrack(fileURL);
            }
            box->setSelectedId(99, dontSendNotification);
        };

        existing = box;
    }
    return existing;
}

void PlaylistComponent::buttonClicked(Button*) {}

void PlaylistComponent::removeTrack(int rowNumber)
{
    if (rowNumber < 0 || rowNumber >= (int)tracks.size()) return;
    tracks.erase(tracks.begin() + rowNumber);
    tableComponent.updateContent();
    saveLibrary();
}

void PlaylistComponent::loadFileIntoLibrary(juce::URL fileURL)
{
    // Avoid duplicates
    for (auto& t : tracks)
        if (t.fileURL == fileURL) return;

    auto* reader = formatManager.createReaderFor(fileURL.createInputStream(false));
    if (reader != nullptr)
    {
        TrackInfo info;
        info.fileURL  = fileURL;
        info.filename = fileURL.getLocalFile().getFileNameWithoutExtension();
        info.duration = formatDuration(reader->lengthInSamples / reader->sampleRate);

        info.thumb = std::make_unique<AudioThumbnail>(512, formatManager, thumbCache);
        info.thumb->addChangeListener(this);   // repaint table when thumb finishes loading
        info.thumb->setSource(new URLInputSource(fileURL));

        tracks.push_back(std::move(info));
        tableComponent.updateContent();
        delete reader;

        if (!isLoading) saveLibrary();
    }
}

std::string PlaylistComponent::formatDuration(double seconds)
{
    int mins = (int)seconds / 60;
    int secs = (int)seconds % 60;
    return std::to_string(mins) + ":" + (secs < 10 ? "0" : "") + std::to_string(secs);
}

void PlaylistComponent::saveLibrary()
{
    File f = File::getSpecialLocation(File::userDocumentsDirectory)
                  .getChildFile("otodecks_playlist.csv");
    FileOutputStream out(f);
    if (out.openedOk())
    {
        out.setPosition(0); out.truncate();
        for (auto& t : tracks)
            out.writeText(t.fileURL.getLocalFile().getFullPathName() + "\n",
                          false, false, nullptr);
    }
}

void PlaylistComponent::loadLibrary()
{
    File f = File::getSpecialLocation(File::userDocumentsDirectory)
                  .getChildFile("otodecks_playlist.csv");
    if (!f.existsAsFile()) return;

    isLoading = true;
    FileInputStream in(f);
    if (in.openedOk())
    {
        while (!in.isExhausted())
        {
            String line = in.readNextLine().trim();
            if (line.isNotEmpty())
            {
                File track(line);
                if (track.existsAsFile())
                    loadFileIntoLibrary(URL{ track });
            }
        }
    }
    isLoading = false;
}

void PlaylistComponent::addDeckColumn(int deckNumber, DJAudioPlayer* player, DeckGUI* gui)
{
    extraDecks.push_back({ nextColumnId++, player, gui });
    tableComponent.updateContent();
}

void PlaylistComponent::removeDeckColumn(int index)
{
    if (index >= 0 && index < (int)extraDecks.size())
    {
        extraDecks.erase(extraDecks.begin() + index);
        tableComponent.updateContent();
    }
}
