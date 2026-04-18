#include "MainComponent.h"

MainComponent::MainComponent()
{
    formatManager.registerBasicFormats();

    setSize(deckW * 2, 820);

    // Enforce minimum window size — runs after the DocumentWindow is set up
    MessageManager::callAsync([this]()
    {
        if (auto* rw = dynamic_cast<ResizableWindow*>(getTopLevelComponent()))
            rw->setResizeLimits(minWinW, 780, 100000, 100000);
    });

    if (RuntimePermissions::isRequired(RuntimePermissions::recordAudio)
        && !RuntimePermissions::isGranted(RuntimePermissions::recordAudio))
    {
        RuntimePermissions::request(RuntimePermissions::recordAudio,
                                    [&](bool granted) { if (granted) setAudioChannels(2, 2); });
    }
    else
    {
        setAudioChannels(0, 2);
    }

    deckGUI1.setAccentColour(Colour(0xFFFF4F9E));
    deckGUI1.setDeckNumber(1);
    deckGUI2.setAccentColour(Colour(0xFF00C8FF));
    deckGUI2.setDeckNumber(2);

    // Put decks inside the scrollable container
    deckContainer.addAndMakeVisible(deckGUI1);
    deckContainer.addAndMakeVisible(deckGUI2);

    // Viewport setup — horizontal scroll only, no vertical scroll
    deckViewport.setViewedComponent(&deckContainer, false);
    deckViewport.setScrollBarsShown(false, true);  // vertical=false, horizontal=true
    deckViewport.setScrollOnDragMode(Viewport::ScrollOnDragMode::never);

    addAndMakeVisible(deckViewport);
    addAndMakeVisible(playlistComponent);

    deckGUI1.setOtherPlayer(&player2);
    deckGUI2.setOtherPlayer(&player1);

    playlistComponent.setOnAddDeck([this]() { addNewDeck(); });
    playlistComponent.loadLibrary();
}

MainComponent::~MainComponent()
{
    deckViewport.setViewedComponent(nullptr, false);
    shutdownAudio();
}

void MainComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    savedSamplesPerBlock = samplesPerBlockExpected;
    savedSampleRate      = sampleRate;

    player1.prepareToPlay(samplesPerBlockExpected, sampleRate);
    player2.prepareToPlay(samplesPerBlockExpected, sampleRate);

    mixerSource.addInputSource(&player1, false);
    mixerSource.addInputSource(&player2, false);
    mixerSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
}

void MainComponent::getNextAudioBlock(const AudioSourceChannelInfo& bufferToFill)
{
    mixerSource.getNextAudioBlock(bufferToFill);
}

void MainComponent::releaseResources()
{
    player1.releaseResources();
    player2.releaseResources();
    for (auto& p : extraPlayers)
        p->releaseResources();
    mixerSource.releaseResources();
}

void MainComponent::paint(Graphics& g)
{
    g.fillAll(Colour(0xFF000000));
}

void MainComponent::resized()
{
    const int w = getWidth();
    const int h = getHeight();

    int totalDecks = 2 + (int)extraDecks.size();
    int totalDeckW = deckW * totalDecks;

    // Centre decks when they fit; once they overflow the window, left-align + scroll
    int offsetX = (totalDeckW < w) ? (w - totalDeckW) / 2 : 0;

    // Viewport fills the full top strip
    deckViewport.setBounds(0, 0, w, deckH);

    // Container is at least as wide as the viewport so centering works,
    // or wider when scrolling is needed
    int containerW = jmax(w, totalDeckW);
    deckContainer.setBounds(0, 0, containerW, deckH);

    // Place decks inside container, centred or left-aligned
    deckGUI1.setBounds(offsetX,              0, deckW, deckH);
    deckGUI2.setBounds(offsetX + deckW,      0, deckW, deckH);
    for (int i = 0; i < (int)extraDecks.size(); ++i)
        extraDecks[i]->setBounds(offsetX + deckW * (i + 2), 0, deckW, deckH);

    // Playlist below decks, full window width
    playlistComponent.setBounds(0, deckH, w, h - deckH);

    deckContainer.repaint();
}

void MainComponent::buttonClicked(Button* button)
{
    if (button == &addDeckButton)
        addNewDeck();
}

void MainComponent::addNewDeck()
{
    // Max 9 decks total (2 base + 7 extra)
    if ((int)extraDecks.size() >= 7) return;
    auto* newPlayer = new DJAudioPlayer(formatManager);
    auto* newDeck   = new DeckGUI(newPlayer, formatManager, thumbCache);

    newPlayer->prepareToPlay(savedSamplesPerBlock, savedSampleRate);
    mixerSource.addInputSource(newPlayer, false);

    Colour extraColours[] = {
        Colour(0xFFFFD700), Colour(0xFF00FA9A), Colour(0xFFFF4500), Colour(0xFF7B68EE),
        Colour(0xFFFF69B4), Colour(0xFF00CED1), Colour(0xFFFF8C00)
    };
    int colourIndex = (int)extraDecks.size() % 7;
    newDeck->setAccentColour(extraColours[colourIndex]);
    newDeck->setDeckNumber((int)extraDecks.size() + 3);

    DeckGUI* ptr = newDeck;
    newDeck->setOnRemove([this, ptr]() { removeDeck(ptr); });

    extraPlayers.push_back(std::unique_ptr<DJAudioPlayer>(newPlayer));
    extraDecks.push_back(std::unique_ptr<DeckGUI>(newDeck));

    deckContainer.addAndMakeVisible(newDeck);

    playlistComponent.addDeckColumn((int)extraDecks.size() + 2,
                                     extraPlayers.back().get(),
                                     extraDecks.back().get());
    resized();
    // Scroll to show the new deck
    deckViewport.setViewPosition(deckW * (int)(extraDecks.size() + 1), 0);
}

void MainComponent::removeDeck(DeckGUI* deck)
{
    for (int i = 0; i < (int)extraDecks.size(); ++i)
    {
        if (extraDecks[i].get() == deck)
        {
            extraPlayers[i]->stop();
            mixerSource.removeInputSource(extraPlayers[i].get());
            playlistComponent.removeDeckColumn(i);
            deckContainer.removeChildComponent(extraDecks[i].get());
            extraDecks.erase(extraDecks.begin() + i);
            extraPlayers.erase(extraPlayers.begin() + i);
            resized();
            return;
        }
    }
}
