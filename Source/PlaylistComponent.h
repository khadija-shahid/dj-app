#pragma once

#include <JuceHeader.h>
#include <vector>
#include <string>
#include <functional>
#include "DJAudioPlayer.h"
#include "WaveformDisplay.h"

class DeckGUI;

class DeckComboLAF : public LookAndFeel_V4
{
public:
    // Draws the main combo box background and dropdown arrow.
    // Inputs: graphics context, component width/height, button bounds, and the combo box reference.
    // Output: renders the visual appearance of the combo box; no return value.
    void drawComboBox(Graphics& g, int w, int h, bool /*isDown*/,
                      int /*buttonX*/, int /*bY*/, int /*bW*/, int /*bH*/,
                      ComboBox& box) override
    {
        // Flat pill shape — no border, very subtle background
        g.setColour(Colour(0xFF111111));
        g.fillRoundedRectangle(0.f, 1.f, (float)w, (float)(h - 2), 4.f);

        // Tiny chevron on the right
        const float cx = w - 12.f;
        const float cy = h * 0.5f;
        Path arrow;
        arrow.startNewSubPath(cx - 4.f, cy - 2.f);
        arrow.lineTo(cx,       cy + 2.f);
        arrow.lineTo(cx + 4.f, cy - 2.f);
        g.setColour(Colour(0xFF444444));
        g.strokePath(arrow, PathStrokeType(1.2f));
    }

    // Draws the background for the popup menu used by combo boxes.
    // Inputs: graphics context, popup width and height.
    // Output: fills and outlines the popup menu background; no return value.
    void drawPopupMenuBackground(Graphics& g, int w, int h) override
    {
        g.fillAll(Colour(0xFF0D0D0D));
        g.setColour(Colour(0xFF222222));
        g.drawRect(0, 0, w, h, 1);
    }

    // Draws an individual popup menu item or separator.
    // Inputs: graphics context, item area, state flags, item text and optional drawable/colours.
    // Output: renders the menu item within the given area; no return value.
    void drawPopupMenuItem(Graphics& g, const Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted,
                           bool /*isTicked*/, bool /*hasSubMenu*/,
                           const String& text, const String&, const Drawable*,
                           const Colour*) override
    {
        if (isSeparator)
        {
            g.setColour(Colour(0xFF222222));
            g.fillRect(area.reduced(6, 0).withHeight(1).translated(0, area.getHeight() / 2));
            return;
        }

        if (isHighlighted)
            g.fillAll(Colour(0xFF1A1A1A));

        g.setFont(Font(Font::getDefaultSansSerifFontName(), 11.f, Font::plain));
        g.setColour(isActive ? Colour(0xFFCCCCCC) : Colour(0xFF444444));
        g.drawText(text, area.reduced(10, 0), Justification::centredLeft, true);
    }

    // Returns the font used for combo box text.
    // Inputs: combo box reference (unused).
    // Output: font describing size and style for combo box text.
    Font getComboBoxFont(ComboBox&) override
    {
        return Font(Font::getDefaultSansSerifFontName(), 11.f, Font::plain);
    }

    // Creates the label used to display the current combo box selection.
    // Inputs: combo box reference (unused).
    // Output: dynamically allocated label configured for combo box text.
    Label* createComboBoxTextBox(ComboBox&) override
    {
        auto* l = new Label();
        l->setFont(Font(Font::getDefaultSansSerifFontName(), 11.f, Font::plain));
        l->setJustificationType(Justification::centredLeft);
        l->setColour(Label::textColourId, Colour(0xFF999999));
        return l;
    }
};

class PlaylistComponent : public juce::Component,
                          public TableListBoxModel,
                          public Button::Listener,
                          public ChangeListener
{
public:
    // Constructs the playlist component that manages and displays the track library.
    // Inputs: shared audio format manager, pointers to two primary deck GUIs.
    // Output: initialised component ready to be added to a parent; no return value.
    PlaylistComponent(AudioFormatManager& formatManager,
                      DeckGUI* deck1,
                      DeckGUI* deck2);
    
    // Destroys the playlist component and releases owned resources.
    // Inputs: none.
    // Output: cleans up internal data structures; no return value.
    ~PlaylistComponent() override;

    // Paints the playlist background and any static visuals.
    // Inputs: graphics context for drawing.
    // Output: renders the visual appearance of the component; no return value.
    void paint(juce::Graphics&) override;
    
    // Lays out all child components such as the table and custom header.
    // Inputs: none; uses current component bounds.
    // Output: positions and sizes children; no return value.
    void resized() override;

    // Returns the number of rows currently in the playlist table.
    // Inputs: none.
    // Output: integer count of track rows.
    int getNumRows() override;

    // Paints the background for a given table row, including selection highlight.
    // Inputs: graphics context, row index, row width/height, and selection state.
    // Output: draws the row background; no return value.
    void paintRowBackground(Graphics&, int rowNumber, int width,
                            int height, bool rowIsSelected) override;
    
    // Paints the contents of an individual table cell, such as text or waveform.
    // Inputs: graphics context, row index, column id, cell width/height, and selection state.
    // Output: renders the cell content; no return value.
    void paintCell(Graphics&, int rowNumber, int columnId,
                   int width, int height, bool rowIsSelected) override;
    
    // Creates or updates a child component used to represent a table cell.
    // Inputs: row index, column id, selection state, and existing component pointer.
    // Output: pointer to a component that will be used for that cell.
    Component* refreshComponentForCell(int rowNumber, int columnId,
                                       bool isRowSelected,
                                       Component* existingComponentToUpdate) override;
    
    // Responds to button clicks from controls within the playlist UI.
    // Inputs: pointer to the button that was clicked.
    // Output: handles user actions such as adding tracks or assigning decks; no return value.
    void buttonClicked(Button* button) override;
    
    // Called when the table's change broadcaster signals an update.
    // Inputs: pointer to the broadcaster that triggered the callback.
    // Output: repaints the table to reflect any changes; no return value.
    void changeListenerCallback(ChangeBroadcaster*) override { tableComponent.repaint(); }

    // Loads track metadata and library contents from persistent storage.
    // Inputs: none.
    // Output: populates the internal track list and refreshes the table; no return value.
    void loadLibrary();

    // Sets a callback to be invoked when the user requests adding a new deck.
    // Inputs: function with no arguments and no return type to call on add-deck action.
    // Output: stores the callback for later use; no return value.
    void setOnAddDeck(std::function<void()> cb) { onAddDeck = cb; }

    // Adds a deck assignment column for the specified deck to the playlist table.
    // Inputs: deck number, pointer to the deck's audio player, pointer to the deck GUI.
    // Output: updates the table structure and internal deck tracking; no return value.
    void addDeckColumn(int deckNumber, DJAudioPlayer* player, DeckGUI* gui);
    
    // Removes a deck assignment column at the given index from the playlist table.
    // Inputs: zero-based column index to remove.
    // Output: modifies the table columns and internal deck list; no return value.
    void removeDeckColumn(int index);

    int nextColumnId{ 100 };

private:
    struct TrackInfo
    {
        juce::String filename;
        juce::String duration;
        juce::URL    fileURL;
        std::unique_ptr<AudioThumbnail> thumb;
    };

    void loadFileIntoLibrary(juce::URL fileURL);
    void removeTrack(int rowNumber);
    void saveLibrary();
    std::string formatDuration(double seconds);

    static void drawBottomUpWaveform(Graphics& g, AudioThumbnail* thumb,
                                     Rectangle<int> area);

    // Custom header that provides column labels and controls above the playlist table.
    class CustomHeader : public Component, public Button::Listener
    {
    public:
        // Constructs the custom header used above the playlist table.
        // Inputs: reference to the owning playlist component.
        // Output: initialised header with column controls; no return value.
        CustomHeader(PlaylistComponent& owner);
        
        // Paints the header background, labels, and buttons.
        // Inputs: graphics context for drawing.
        // Output: renders the header visuals; no return value.
        void paint(Graphics& g) override;
        
        // Positions the header's buttons and column label areas.
        // Inputs: none; uses current component bounds.
        // Output: updates bounds of header subcomponents; no return value.
        void resized() override;
        
        // Handles clicks on header buttons such as "Add Track" and "Add Deck".
        // Inputs: pointer to the clicked button.
        // Output: forwards actions to the owning playlist; no return value.
        void buttonClicked(Button*) override;

        int removeColW { 30  };
        int titleColW  { 200 };
        int deckColW   { 90  };
        int durColW    { 60  };

    private:
        PlaylistComponent& owner;
        TextButton addTrackBtn{ "+ Add Track" };
        TextButton addDeckBtn { "+ Add Deck"  };
    };

    AudioFormatManager& formatManager;
    AudioThumbnailCache thumbCache{ 200 };
    DeckGUI* deck1;
    DeckGUI* deck2;

    TableListBox tableComponent;
    std::vector<TrackInfo> tracks;
    std::unique_ptr<CustomHeader> customHeader;

    // Shared LAF for all deck combo boxes
    DeckComboLAF comboLAF;

    juce::FileChooser fChooser{ "Select audio files..." };
    bool isLoading{ false };

    std::function<void()> onAddDeck;

    struct ExtraDeck {
        int columnId;
        DJAudioPlayer* player;
        DeckGUI* gui;
    };
    std::vector<ExtraDeck> extraDecks;

    static constexpr int COL_REMOVE = 1;
    static constexpr int COL_TITLE  = 2;
    static constexpr int COL_DECK   = 3;
    static constexpr int COL_DUR    = 4;
    static constexpr int COL_WAVE   = 5;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaylistComponent)
};
