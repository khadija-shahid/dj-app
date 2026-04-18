#include "DJAudioPlayer.h"

DJAudioPlayer::DJAudioPlayer(AudioFormatManager& _formatManager)
    : formatManager(_formatManager)
{
    for (int i = 0; i < 8; ++i)
    {
        hotCues[i] = 0.0;
        cueIsSet[i] = false;
    }
}

DJAudioPlayer::~DJAudioPlayer()
{
}

void DJAudioPlayer::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    currentSampleRate = sampleRate;

    transportSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
    resampleSource.prepareToPlay(samplesPerBlockExpected, sampleRate);

    // set up DSP spec — tells filters about our audio setup
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = samplesPerBlockExpected;
    spec.numChannels = 2;

    // prepare each filter with the spec
    lowFilter.prepare(spec);
    midFilter.prepare(spec);
    highFilter.prepare(spec);

    // set default coefficients (flat — no boost or cut)
    *lowFilter.state  = *dsp::IIR::Coefficients<float>::makeLowShelf(
                            sampleRate, 300.0f, 0.7f, 1.0f);
    *midFilter.state  = *dsp::IIR::Coefficients<float>::makePeakFilter(
                            sampleRate, 1000.0f, 0.7f, 1.0f);
    *highFilter.state = *dsp::IIR::Coefficients<float>::makeHighShelf(
                            sampleRate, 5000.0f, 0.7f, 1.0f);
}


void DJAudioPlayer::getNextAudioBlock(const AudioSourceChannelInfo& bufferToFill)
{
    // ── Slip mode: advance shadow position silently ───────────────────────────
    if (slipModeActive)
    {
        double blockDuration = bufferToFill.numSamples / currentSampleRate;
        slipShadowPosition += blockDuration * currentSpeed;
    }

    resampleSource.getNextAudioBlock(bufferToFill);

    // DSP filter processing
    dsp::AudioBlock<float> block(*bufferToFill.buffer,
                                 bufferToFill.startSample);
    dsp::ProcessContextReplacing<float> context(block);
    lowFilter.process(context);
    midFilter.process(context);
    highFilter.process(context);

    // Analyse current buffer to update BPM estimate.
    updateBpmDetection(bufferToFill);
}

void DJAudioPlayer::updateBpmDetection(const AudioSourceChannelInfo& bufferToFill)
{
    float energy = 0.0f;
    auto* leftChannel = bufferToFill.buffer->getReadPointer(
        0, bufferToFill.startSample);

    for (int i = 0; i < bufferToFill.numSamples; ++i)
        energy += std::abs(leftChannel[i]);

    energy /= bufferToFill.numSamples;

    // flux = positive difference only (onset = energy increase)
    float flux = jmax(0.0f, energy - previousEnergy);

    // running average of flux
    energyAverage = 0.9f * energyAverage + 0.1f * flux;

    int minBeatInterval = (int)(currentSampleRate * 0.25); // max 240 BPM

    // beat when flux spikes well above average flux
    if (flux > energyAverage * 3.0f &&
        flux > 0.005f &&
        samplesSinceLastBeat > minBeatInterval)
    {
        // store beat timestamp in seconds
        double beatTimeSeconds = totalSamplesProcessed / currentSampleRate;
        beatTimes.push_back(beatTimeSeconds);

        // keep last 16 beats
        if (beatTimes.size() > 16)
            beatTimes.erase(beatTimes.begin());

        // need at least 4 beats to calculate BPM
        if (beatTimes.size() >= 4)
        {
            // calculate average interval between consecutive beats
            double totalInterval = 0.0;
            for (int i = 1; i < (int)beatTimes.size(); ++i)
                totalInterval += beatTimes[i] - beatTimes[i - 1];

            double avgInterval = totalInterval / (beatTimes.size() - 1);

            if (avgInterval > 0)
            {
                double bpm = 60.0 / avgInterval;
                if (bpm >= 60.0 && bpm <= 200.0)
                    currentBPM = bpm;
            }
        }

        samplesSinceLastBeat = 0;
        DBG("Beat! BPM: " + String(currentBPM));
    }

    samplesSinceLastBeat += bufferToFill.numSamples;
    totalSamplesProcessed += bufferToFill.numSamples;
    previousEnergy = energy;
}

void DJAudioPlayer::releaseResources()
{
    transportSource.releaseResources();
    resampleSource.releaseResources();
}


void DJAudioPlayer::loadURL(URL audioURL)
{
    currentTrackName = audioURL.getLocalFile().getFileName();

    auto* reader = formatManager.createReaderFor(audioURL.createInputStream(false));
    if (reader != nullptr)
    {
        std::unique_ptr<AudioFormatReaderSource> newSource(new AudioFormatReaderSource(reader, true));
        transportSource.setSource(newSource.get(), 0, nullptr, reader->sampleRate);
        readerSource.reset(newSource.release());

        loadCues();  // load saved cues for this track
        loadEQ();
    }
}


void DJAudioPlayer::setGain(double gain)
{
    if (gain < 0 || gain > 1.0)
    {
        std::cout << "DJAudioPlayer::setGain gain should be between 0 and 1" << std::endl;
    }
    else
    {
        transportSource.setGain(gain);
    }
}


void DJAudioPlayer::setSpeed(double ratio)
{
    if (ratio < 0 || ratio > 100.0)
    {
        std::cout << "DJAudioPlayer::setSpeed ratio should be between 0 and 100" << std::endl;
    }
    else
    {
        currentSpeed = ratio;
        resampleSource.setResamplingRatio(ratio);
    }
}


void DJAudioPlayer::setPosition(double posInSecs)
{
    transportSource.setPosition(posInSecs);
}


void DJAudioPlayer::setPositionRelative(double pos)
{
    if (pos < 0 || pos > 1.0)
    {
        std::cout << "DJAudioPlayer::setPositionRelative pos should be between 0 and 1" << std::endl;
    }
    else
    {
        double posInSecs = transportSource.getLengthInSeconds() * pos;
        setPosition(posInSecs);
    }
}


void DJAudioPlayer::start()
{
    transportSource.start();
}

void DJAudioPlayer::stop()
{
    transportSource.stop();
}

double DJAudioPlayer::getPositionRelative()
{
    return transportSource.getCurrentPosition() / transportSource.getLengthInSeconds();
}


void DJAudioPlayer::setCue(int index)
{
    if (index < 0 || index > 7) return;
    hotCues[index] = transportSource.getCurrentPosition();
    cueIsSet[index] = true;
    DBG("Cue " + String(index) + " set at " + String(hotCues[index]) + "s");
    saveCues();  // persist immediately
}


void DJAudioPlayer::jumpToCue(int index)
{
    if (index < 0 || index > 7) return;

    // only jump if cue has been set
    if (hotCues[index] >= 0)
    {
        setPosition(hotCues[index]);
        DBG("Jumped to cue " + String(index));
    }
}


void DJAudioPlayer::clearAllCues()
{
    for (int i = 0; i < 8; ++i)
    {
        hotCues[i] = 0.0;
        cueIsSet[i] = false;
    }
    saveCues();  // persist the cleared state
    DBG("All cues cleared");
}


double DJAudioPlayer::getCue(int index)
{
    if (index < 0 || index > 7) return -1.0;
    if (!cueIsSet[index]) return -1.0;  // treat unset as -1
    return hotCues[index];
}

juce::File DJAudioPlayer::getCuesFile()
{
    return File::getSpecialLocation(File::userDocumentsDirectory)
               .getChildFile("otodecks_cues.csv");
}

void DJAudioPlayer::saveCues()
{
    if (currentTrackName.isEmpty()) return;

    File cuesFile = getCuesFile();

    // Read all existing lines
    StringArray lines;
    if (cuesFile.existsAsFile())
    {
        FileInputStream input(cuesFile);
        if (input.openedOk())
        {
            while (!input.isExhausted())
            {
                String line = input.readNextLine().trim();
                if (line.isNotEmpty())
                    lines.add(line);
            }
        }
    }

    // Build this track's line
    String newLine = currentTrackName;
    for (int i = 0; i < 8; ++i)
    {
        if (cueIsSet[i])
            newLine += "," + String(hotCues[i]);
        else
            newLine += ",-1";
    }

    // Replace existing line for this track or add new one
    bool found = false;
    for (int i = 0; i < lines.size(); ++i)
    {
        if (lines[i].startsWith(currentTrackName + ","))
        {
            lines.set(i, newLine);
            found = true;
            break;
        }
    }
    if (!found)
        lines.add(newLine);

    // Write all lines back
    FileOutputStream output(cuesFile);
    if (output.openedOk())
    {
        output.setPosition(0);
        output.truncate();
        for (auto& line : lines)
            output.writeText(line + "\n", false, false, nullptr);
    }
}

void DJAudioPlayer::loadCues()
{
    if (currentTrackName.isEmpty()) return;

    // reset all cues first
    for (int i = 0; i < 8; ++i)
    {
        hotCues[i] = 0.0;
        cueIsSet[i] = false;
    }

    File cuesFile = getCuesFile();
    if (!cuesFile.existsAsFile()) return;

    FileInputStream input(cuesFile);
    if (!input.openedOk()) return;

    while (!input.isExhausted())
    {
        String line = input.readNextLine().trim();
        if (line.isEmpty()) continue;

        // first token is the track name
        if (line.startsWith(currentTrackName + ","))
        {
            // split by comma
            StringArray tokens;
            tokens.addTokens(line, ",", "");

            // tokens[0] = trackname, tokens[1..8] = cue values
            for (int i = 0; i < 8; ++i)
            {
                if (i + 1 < tokens.size())
                {
                    double val = tokens[i + 1].getDoubleValue();
                    if (val >= 0)
                    {
                        hotCues[i] = val;
                        cueIsSet[i] = true;
                    }
                }
            }
            break;
        }
    }
}


void DJAudioPlayer::setLowGain(double gain)
{
    currentLowGain = gain;
    *lowFilter.state = *dsp::IIR::Coefficients<float>::makeLowShelf(
                           currentSampleRate, 300.0f, 0.7f, (float)gain);
    saveEQ();
}

void DJAudioPlayer::setMidGain(double gain)
{
    currentMidGain = gain;
    *midFilter.state = *dsp::IIR::Coefficients<float>::makePeakFilter(
                           currentSampleRate, 1000.0f, 0.7f, (float)gain);
    saveEQ();
}

void DJAudioPlayer::setHighGain(double gain)
{
    currentHighGain = gain;
    *highFilter.state = *dsp::IIR::Coefficients<float>::makeHighShelf(
                            currentSampleRate, 5000.0f, 0.7f, (float)gain);
    saveEQ();
}


juce::File DJAudioPlayer::getEQFile()
{
    return File::getSpecialLocation(File::userDocumentsDirectory)
               .getChildFile("otodecks_eq.csv");
}

void DJAudioPlayer::saveEQ()
{
    if (currentTrackName.isEmpty()) return;

    File eqFile = getEQFile();

    // read existing lines
    StringArray lines;
    if (eqFile.existsAsFile())
    {
        FileInputStream input(eqFile);
        if (input.openedOk())
        {
            while (!input.isExhausted())
            {
                String line = input.readNextLine().trim();
                if (line.isNotEmpty())
                    lines.add(line);
            }
        }
    }

    // build this track's line: trackname,low,mid,high
    String newLine = currentTrackName + ","
                   + String(currentLowGain)  + ","
                   + String(currentMidGain)  + ","
                   + String(currentHighGain);

    // replace or append
    bool found = false;
    for (int i = 0; i < lines.size(); ++i)
    {
        if (lines[i].startsWith(currentTrackName + ","))
        {
            lines.set(i, newLine);
            found = true;
            break;
        }
    }
    if (!found)
        lines.add(newLine);

    // write back
    FileOutputStream output(eqFile);
    if (output.openedOk())
    {
        output.setPosition(0);
        output.truncate();
        for (auto& line : lines)
            output.writeText(line + "\n", false, false, nullptr);
    }
}

void DJAudioPlayer::loadEQ()
{
    if (currentTrackName.isEmpty()) return;

    // reset to flat first
    currentLowGain  = 1.0;
    currentMidGain  = 1.0;
    currentHighGain = 1.0;

    File eqFile = getEQFile();
    if (!eqFile.existsAsFile()) return;

    FileInputStream input(eqFile);
    if (!input.openedOk()) return;

    while (!input.isExhausted())
    {
        String line = input.readNextLine().trim();
        if (line.isEmpty()) continue;

        if (line.startsWith(currentTrackName + ","))
        {
            StringArray tokens;
            tokens.addTokens(line, ",", "");

            // tokens: [0]=name, [1]=low, [2]=mid, [3]=high
            if (tokens.size() >= 4)
            {
                currentLowGain  = tokens[1].getDoubleValue();
                currentMidGain  = tokens[2].getDoubleValue();
                currentHighGain = tokens[3].getDoubleValue();

                // apply loaded values to filters
                setLowGain(currentLowGain);
                setMidGain(currentMidGain);
                setHighGain(currentHighGain);
            }
            break;
        }
    }
}



void DJAudioPlayer::setSlipMode(bool shouldBeOn)
{
    if (shouldBeOn == slipModeActive) return;

    if (shouldBeOn)
    {
        // Save where the real playhead is — shadow will advance from here
        slipShadowPosition = transportSource.getCurrentPosition();
        slipModeActive     = true;
    }
    else
    {
        // Snap transport back to the shadow position
        slipModeActive = false;
        double len = transportSource.getLengthInSeconds();
        if (len > 0.0)
            transportSource.setPosition(jlimit(0.0, len, slipShadowPosition));
    }
}


