#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

namespace chooner
{

/** Generates the audible tuning feedback: a square wave at the nearest note's
    frequency, held at a constant level (independent of the input's own
    volume, so a decaying pluck doesn't make the reference tone harder to
    read), plus two upper-octave layers. The one-octave-up layer fades in
    gradually over a wide capture range as the input approaches the target;
    the two-octaves-up layer fades in over the (tighter) in-tune threshold
    range, so it only really appears once you're close. All setters may be
    called from the message thread; renderAdd() and setInputLevel() are
    audio-thread only.
*/
class ToneEngine
{
public:
    /** Order must match the "waveType" AudioParameterChoice's choice list. */
    enum class WaveType { square = 0, sawtooth = 1, sine = 2, triangle = 3 };

    ToneEngine() = default;

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    /** Message-thread: called once NoteAnnouncer has locked in a note. */
    void setTargetFrequencyHz (double frequencyHz);

    /** Audio-thread: selects the oscillator waveform used for all three layers. */
    void setWaveType (WaveType type) noexcept { waveType.store (type); }

    /** Audio-thread: linear-gain levels, set from the corresponding dB parameters.
        outputGain scales the whole generated tone; the other three set each
        layer's own level before that master scaling is applied.
    */
    void setOutputGain (float linearGain) noexcept { outputGain.store (linearGain); }
    void setBaseLevel (float linearGain) noexcept { baseLevel.store (linearGain); }
    void setOctaveOneLevel (float linearGain) noexcept { octaveOneLevel.store (linearGain); }
    void setOctaveTwoLevel (float linearGain) noexcept { octaveTwoLevel.store (linearGain); }

    /** Message-thread: independent 0..1 blend amounts for the two upper-octave
        layers (0 = silent, 1 = fully blended in). NoteAnnouncer computes these
        over two different cents windows: a wide one for oneOctaveUpAmount and
        the tighter in-tune threshold for twoOctavesUpAmount.
    */
    void setOctaveBlend (float oneOctaveUpAmount, float twoOctavesUpAmount);

    /** Message-thread: latches on permanently after the first note lock, so the
        tone stays silent during the initial detection latency rather than
        sounding at a default/incorrect pitch.
    */
    void setNoteValid (bool valid);

    /** Audio-thread: reports the current input level (linear RMS) for this block
        so the generated tone can track it.
    */
    void setInputLevel (float linearRms) noexcept { currentInputRms = linearRms; }

    /** Audio-thread: adds the generated tone on top of the existing (pass-through)
        buffer contents, for every channel.
    */
    void renderAdd (juce::AudioBuffer<float>& buffer);

private:
    static float generateWave (WaveType type, double phase01) noexcept;

    double sampleRate = 44100.0;
    double fundamentalPhase = 0.0;
    double octavePhase = 0.0;
    double secondOctavePhase = 0.0;
    float currentInputRms = 0.0f;

    static constexpr float inputPresenceThreshold = 0.001f; // -60 dBFS: below this, treat the input as silent

    std::atomic<double> targetFrequencyHz { 220.0 };
    std::atomic<float> oneOctaveUpAmount { 0.0f };
    std::atomic<float> twoOctavesUpAmount { 0.0f };
    std::atomic<bool> noteIsValid { false };
    std::atomic<WaveType> waveType { WaveType::sawtooth };

    std::atomic<float> outputGain { 1.0f };
    std::atomic<float> baseLevel { 0.2511886432f };  // -12 dBFS default
    std::atomic<float> octaveOneLevel { 0.3981071706f }; // -8 dBFS default
    std::atomic<float> octaveTwoLevel { 0.5011872336f }; // -6 dBFS default

    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedFrequency;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedPresence;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedOctaveGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedSecondOctaveGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedOutputGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedBaseLevel;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedOctaveOneLevel;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedOctaveTwoLevel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToneEngine)
};

}
