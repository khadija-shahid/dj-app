#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include <juce_dsp/juce_dsp.h>
#include <numeric>  // for std::accumulate

class DJAudioPlayer : public AudioSource {
  public:

    // Constructs an audio player bound to a shared AudioFormatManager.
    // Inputs: reference to the format manager used to create readers.
    // Output: initialised player ready to load audio; no return value.
    DJAudioPlayer(AudioFormatManager& _formatManager);
    
    // Destroys the player and releases audio resources.
    // Inputs: none.
    // Output: stops playback and frees owned objects; no return value.
    ~DJAudioPlayer();

    // Prepares the internal audio sources for playback.
    // Inputs: expected block size in samples and output sample rate.
    // Output: configures transport, resampler, and DSP chain; no return value.
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    
    // Fills the next buffer of audio data for the audio device.
    // Inputs: buffer description to fill with audio samples.
    // Output: writes processed audio into the buffer; no return value.
    void getNextAudioBlock (const AudioSourceChannelInfo& bufferToFill) override;
    
    // Releases resources when audio playback is stopped or device is closed.
    // Inputs: none.
    // Output: releases readers and DSP resources; no return value.
    void releaseResources() override;

    // Loads an audio file from the given URL into the transport source.
    // Inputs: URL to an audio file.
    // Output: prepares playback state for the new track and also loads any saved
    //         cues / EQ settings for that track from disk; no return value.
    void loadURL(URL audioURL);
    
    // Sets the output gain applied to the audio signal.
    // Inputs: linear gain factor (e.g., 0.0 to 1.0+).
    // Output: updates internal gain used during processing; no return value.
    void setGain(double gain);
    
    // Sets playback speed via resampling ratio.
    // Inputs: speed ratio where 1.0 is original speed.
    // Output: updates resampler and stored speed value; no return value.
    void setSpeed(double ratio);
    
    // Sets the absolute playback position in seconds.
    // Inputs: target position in seconds from start of track.
    // Output: seeks transport source to requested time; no return value.
    void setPosition(double posInSecs);
    
    // Sets playback position using a relative value 0..1.
    // Inputs: relative position in the track (0.0 = start, 1.0 = end).
    // Output: converts to seconds and moves playback head; no return value.
    void setPositionRelative(double pos);
    
    // Starts audio playback from the current position.
    // Inputs: none.
    // Output: begins streaming audio to the output; no return value.
    void start();
    
    // Stops audio playback.
    // Inputs: none.
    // Output: halts the transport source; no return value.
    void stop();

    /** get the relative position of the playhead */
    // Inputs: none.
    // Output: current playback position as a value between 0.0 and 1.0.
    double getPositionRelative();
    
    /** Set cue at current playback position */
    // Inputs: cue index 0–7 at which to store the current position.
    // Output: saves cue time for later recall; no return value.
    void setCue(int index);

    /** Jump to a saved cue position */
    // Inputs: cue index 0–7 to jump to.
    // Output: seeks playback position to the stored cue; no return value.
    void jumpToCue(int index);

    /** Clear all cues */
    // Inputs: none.
    // Output: removes all stored cue positions; no return value.
    void clearAllCues();

    /** Get cue position, -1 if not set */
    // Inputs: cue index 0–7.
    // Output: cue time in seconds, or -1.0 if that cue is unset.
    double getCue(int index);
    
    /** Set low shelf gain (0.0 to 2.0, 1.0 = no change) */
    // Inputs: gain multiplier for the low band.
    // Output: updates low-shelf filter gain and persists setting by calling
    //         saveEQ(), which writes to disk; no return value.
    void setLowGain(double gain);

    /** Set mid peak gain (0.0 to 2.0, 1.0 = no change) */
    // Inputs: gain multiplier for the mid band.
    // Output: updates mid-peak filter gain and persists setting by calling
    //         saveEQ(), which writes to disk; no return value.
    void setMidGain(double gain);

    /** Set high shelf gain (0.0 to 2.0, 1.0 = no change) */
    // Inputs: gain multiplier for the high band.
    // Output: updates high-shelf filter gain and persists setting by calling
    //         saveEQ(), which writes to disk; no return value.
    void setHighGain(double gain);
    
    // Returns the current low-band gain factor.
    // Inputs: none.
    // Output: double gain value applied to the low shelf.
    double getLowGain()  { return currentLowGain; }
    
    // Returns the current mid-band gain factor.
    // Inputs: none.
    // Output: double gain value applied to the mid band.
    double getMidGain()  { return currentMidGain; }
    
    // Returns the current high-band gain factor.
    // Inputs: none.
    // Output: double gain value applied to the high shelf.
    double getHighGain() { return currentHighGain; }
    
    // Returns the detected BPM for the currently loaded track.
    // Inputs: none.
    // Output: BPM estimate as a double; 0.0 if unknown.
    double getBPM() { return currentBPM; }
    
    /** Returns current playback speed ratio (for sync calculations) */
    // Inputs: none.
    // Output: speed ratio where 1.0 is original tempo.
    double getSpeed() { return currentSpeed; }

    /** Returns total track length in seconds */
    // Inputs: none.
    // Output: length of the loaded track in seconds; 0.0 if none loaded.
    double getLengthInSeconds() { return transportSource.getLengthInSeconds(); }

    /** Enable/disable slip mode. While on, a shadow position advances silently;
        disabling snaps playback back to where it would have been. */
    // Inputs: flag indicating whether slip mode should be active.
    // Output: toggles slip-mode behaviour for scratching/jumping; no return value.
    void setSlipMode(bool shouldBeOn);
    
    // Returns whether slip mode is currently active.
    // Inputs: none.
    // Output: true if slip mode is on, false otherwise.
    bool isSlipModeOn() const { return slipModeActive; }
    
private:
    AudioFormatManager& formatManager;
    std::unique_ptr<AudioFormatReaderSource> readerSource;
    AudioTransportSource transportSource;
    ResamplingAudioSource resampleSource{&transportSource, false, 2};
    
    double hotCues[8];
    bool cueIsSet[8];
    
    void saveCues();
    void loadCues();
    juce::File getCuesFile();
    juce::String currentTrackName;

    // DSP processing chain needs a spec to know sample rate etc.
    dsp::ProcessSpec spec;

    // Three IIR filters - low, mid, high
    dsp::ProcessorDuplicator<dsp::IIR::Filter<float>,
                              dsp::IIR::Coefficients<float>> lowFilter;
    dsp::ProcessorDuplicator<dsp::IIR::Filter<float>,
                              dsp::IIR::Coefficients<float>> midFilter;
    dsp::ProcessorDuplicator<dsp::IIR::Filter<float>,
                              dsp::IIR::Coefficients<float>> highFilter;
    double currentSampleRate{ 44100.0 };
 
    double currentLowGain{ 1.0 };
    double currentMidGain{ 1.0 };
    double currentHighGain{ 1.0 };
    
    void saveEQ();
    void loadEQ();
    juce::File getEQFile();

    // BPM detection
    double currentBPM{ 0.0 };
    float previousEnergy{ 0.0f };
    float energyAverage{ 0.0f };
    int samplesSinceLastBeat{ 0 };
    std::vector<double> beatTimes;  // store beat timestamps in seconds
    double totalSamplesProcessed{ 0.0 };
    std::vector<int> beatIntervals;  // stores intervals between beats
    
    // Analyses recent audio to update BPM estimate from spectral flux.
    void updateBpmDetection(const AudioSourceChannelInfo& bufferToFill);
    
    double currentSpeed{ 1.0 };

    // ── Slip mode ──────
    bool   slipModeActive{ false };
    double slipShadowPosition{ 0.0 };
};
