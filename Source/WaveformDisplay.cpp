#include "../JuceLibraryCode/JuceHeader.h"
#include "WaveformDisplay.h"
#include <array>

WaveformDisplay::WaveformDisplay(AudioFormatManager& formatManagerToUse,
                                 AudioThumbnailCache& cacheToUse)
    : audioThumb(1000, formatManagerToUse, cacheToUse),
      fileLoaded(false),
      position(0),
      cueMarkers{}
{
    DBG("WaveformDisplay constructor start");
    audioThumb.addChangeListener(this);
    DBG("WaveformDisplay constructor end");
}

WaveformDisplay::~WaveformDisplay() {}

void WaveformDisplay::paint(Graphics& g)
{
    const int w = getWidth();
    const int h = getHeight();

    // Pure black background
    g.fillAll(Colour(0xFF000000));

    if (!fileLoaded)
    {
        g.setColour(Colour(0xFF222222));
        g.setFont(Font(9.0f, Font::bold));
        g.drawText("DROP FILE OR PRESS LOAD", getLocalBounds(),
                   Justification::centred, true);
        return;
    }

    // ── Bottom-up bar waveform ───────────────────────────────────────────────
    const double totalLen = audioThumb.getTotalLength();
    if (totalLen <= 0.0) return;

    // Render the thumbnail once into an offscreen image (centred style)
    Image waveImg(Image::ARGB, w, h, true);
    {
        Graphics wg(waveImg);
        wg.setColour(Colours::white);
        audioThumb.drawChannel(wg, Rectangle<int>(0, 0, w, h),
                               0.0, totalLen, 0, 1.0f);
    }

    const int barW   = 2;
    const int gap    = 1;
    const int stride = barW + gap;
    const int numBars = w / stride;
    const int midY   = h / 2;

    for (int i = 0; i < numBars; ++i)
    {
        int barX = i * stride;

        // Find topmost rendered pixel in this column (above centre)
        int topRow = midY;
        for (int row = 0; row < midY; ++row)
        {
            if (waveImg.getPixelAt(barX, row).getBrightness() > 0.05f)
            {
                topRow = row;
                break;
            }
        }

        // Height = full reflection from top to bottom (bar grows from bottom)
        int halfH = midY - topRow;
        int barH  = jmax(2, halfH * 2);
        int barY  = h - barH;

        double barPos = (double)i / numBars;
        if (barPos < position)
            g.setColour(accentColour.withAlpha(0.95f));
        else
            g.setColour(accentColour.withAlpha(0.25f));

        g.fillRect(barX, barY, barW, barH);
    }

    // ── Playhead ─────────────────────────────────────────────────────────────
    float px = (float)(position * w);
    if (std::isfinite(px) && px >= 0 && px <= w)
    {
        // Soft glow
        g.setColour(Colours::white.withAlpha(0.08f));
        g.fillRect((int)px - 3, 0, 8, h);
        // Bright line
        g.setColour(Colours::white.withAlpha(0.9f));
        g.fillRect((int)px, 0, 2, h);
    }

    // ── Cue markers ──────────────────────────────────────────────────────────
    for (auto& cue : cueMarkers)
    {
        if (cue.relPos < 0.0) continue;

        float cx = (float)(cue.relPos * w);
        if (!std::isfinite(cx)) continue;

        // Coloured vertical line, full height
        g.setColour(cue.colour.withAlpha(0.85f));
        g.fillRect((int)cx, 0, 2, h);

        // Small coloured flag at the top with the cue label
        const int flagW = 14;
        const int flagH = 14;
        g.setColour(cue.colour.withAlpha(0.92f));
        g.fillRect((int)cx, 0, flagW, flagH);

        g.setFont(Font(Font::getDefaultSansSerifFontName(), 9.0f, Font::bold));
        g.setColour(Colours::black);
        g.drawText(cue.label, (int)cx, 0, flagW, flagH, Justification::centred, false);
    }
}

void WaveformDisplay::resized() {}

void WaveformDisplay::seekToX(int x)
{
    if (!fileLoaded) return;
    double rel = jlimit(0.0, 1.0, (double)x / getWidth());
    position = rel;
    repaint();
    if (onSeek) onSeek(rel);
}

void WaveformDisplay::mouseDown(const MouseEvent& e)
{
    seekToX(e.x);
}

void WaveformDisplay::mouseDrag(const MouseEvent& e)
{
    seekToX(e.x);
}

void WaveformDisplay::mouseWheelMove(const MouseEvent&, const MouseWheelDetails& wheel)
{
    if (!fileLoaded) return;
    // Scroll horizontally — each notch moves 1% of track
    double delta = (wheel.deltaX != 0.0f ? wheel.deltaX : -wheel.deltaY) * 0.02;
    double newPos = jlimit(0.0, 1.0, position + delta);
    position = newPos;
    repaint();
    if (onSeek) onSeek(newPos);
}

void WaveformDisplay::loadURL(URL audioURL)
{
    audioThumb.clear();
    fileLoaded = audioThumb.setSource(new URLInputSource(audioURL));
    repaint();
}

void WaveformDisplay::changeListenerCallback(ChangeBroadcaster*)
{
    repaint();
}

void WaveformDisplay::setPositionRelative(double pos)
{
    if (pos != position)
    {
        position = pos;
        repaint();
    }
}
