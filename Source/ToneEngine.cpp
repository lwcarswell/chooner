#include "ToneEngine.h"

namespace chooner
{

void ToneEngine::prepare (double newSampleRate, int /*maxBlockSize*/)
{
    sampleRate = newSampleRate;

    smoothedFrequency.reset (sampleRate, 0.03);
    smoothedPresence.reset (sampleRate, 0.03);
    smoothedOctaveGain.reset (sampleRate, 0.08);
    smoothedSecondOctaveGain.reset (sampleRate, 0.08);
    smoothedOutputGain.reset (sampleRate, 0.03);
    smoothedBaseLevel.reset (sampleRate, 0.03);
    smoothedOctaveOneLevel.reset (sampleRate, 0.03);
    smoothedOctaveTwoLevel.reset (sampleRate, 0.03);

    smoothedFrequency.setCurrentAndTargetValue (targetFrequencyHz.load());
    smoothedPresence.setCurrentAndTargetValue (0.0f);
    smoothedOctaveGain.setCurrentAndTargetValue (0.0f);
    smoothedSecondOctaveGain.setCurrentAndTargetValue (0.0f);
    smoothedOutputGain.setCurrentAndTargetValue (outputGain.load());
    smoothedBaseLevel.setCurrentAndTargetValue (baseLevel.load());
    smoothedOctaveOneLevel.setCurrentAndTargetValue (octaveOneLevel.load());
    smoothedOctaveTwoLevel.setCurrentAndTargetValue (octaveTwoLevel.load());

    fundamentalPhase = 0.0;
    octavePhase = 0.0;
    secondOctavePhase = 0.0;
}

void ToneEngine::reset()
{
    smoothedPresence.setCurrentAndTargetValue (0.0f);
    smoothedOctaveGain.setCurrentAndTargetValue (0.0f);
    smoothedSecondOctaveGain.setCurrentAndTargetValue (0.0f);
    fundamentalPhase = 0.0;
    octavePhase = 0.0;
    secondOctavePhase = 0.0;
}

void ToneEngine::setTargetFrequencyHz (double frequencyHz)
{
    if (frequencyHz > 0.0)
        targetFrequencyHz.store (frequencyHz);
}

void ToneEngine::setOctaveBlend (float oneOctaveUpAmount01, float twoOctavesUpAmount01)
{
    oneOctaveUpAmount.store (juce::jlimit (0.0f, 1.0f, oneOctaveUpAmount01));
    twoOctavesUpAmount.store (juce::jlimit (0.0f, 1.0f, twoOctavesUpAmount01));
}

void ToneEngine::setNoteValid (bool valid)
{
    noteIsValid.store (valid);
}

float ToneEngine::generateWave (WaveType type, double phase01) noexcept
{
    switch (type)
    {
        case WaveType::sawtooth: return (float) (2.0 * phase01 - 1.0);
        case WaveType::sine:     return (float) std::sin (phase01 * juce::MathConstants<double>::twoPi);
        case WaveType::triangle: return (float) (phase01 <= 0.5 ? (4.0 * phase01 - 1.0) : (3.0 - 4.0 * phase01));
        case WaveType::square:
        default:                 return phase01 < 0.5 ? 1.0f : -1.0f;
    }
}

void ToneEngine::renderAdd (juce::AudioBuffer<float>& buffer)
{
    smoothedFrequency.setTargetValue (targetFrequencyHz.load (std::memory_order_relaxed));

    // All three layers share this presence gate; only their absolute levels
    // differ. The tone does not track the input's own volume, so a decaying
    // pluck doesn't make the reference pitch harder to read.
    auto inputPresent = currentInputRms > inputPresenceThreshold;
    auto effectivePresence = (noteIsValid.load (std::memory_order_relaxed) && inputPresent) ? 1.0f : 0.0f;
    smoothedPresence.setTargetValue (effectivePresence);

    smoothedOctaveGain.setTargetValue (oneOctaveUpAmount.load (std::memory_order_relaxed));
    smoothedSecondOctaveGain.setTargetValue (twoOctavesUpAmount.load (std::memory_order_relaxed));

    smoothedOutputGain.setTargetValue (outputGain.load (std::memory_order_relaxed));
    smoothedBaseLevel.setTargetValue (baseLevel.load (std::memory_order_relaxed));
    smoothedOctaveOneLevel.setTargetValue (octaveOneLevel.load (std::memory_order_relaxed));
    smoothedOctaveTwoLevel.setTargetValue (octaveTwoLevel.load (std::memory_order_relaxed));

    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();
    const auto currentWaveType = waveType.load (std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        auto freq = smoothedFrequency.getNextValue();
        auto presence = smoothedPresence.getNextValue();
        auto octaveGain = smoothedOctaveGain.getNextValue();
        auto secondOctaveGain = smoothedSecondOctaveGain.getNextValue();

        auto masterGain = smoothedOutputGain.getNextValue();
        auto baseGain = smoothedBaseLevel.getNextValue();
        auto octaveOneGain = smoothedOctaveOneLevel.getNextValue();
        auto octaveTwoGain = smoothedOctaveTwoLevel.getNextValue();

        auto fundamental = generateWave (currentWaveType, fundamentalPhase);
        auto octave = generateWave (currentWaveType, octavePhase);
        auto secondOctave = generateWave (currentWaveType, secondOctavePhase);

        auto sampleValue = masterGain * presence * (fundamental * baseGain
                                                      + octave * octaveGain * octaveOneGain
                                                      + secondOctave * secondOctaveGain * octaveTwoGain);

        // The three layers can all reach full blend at once (dead in tune), so
        // clamp defensively rather than relying on the host to handle overs.
        sampleValue = juce::jlimit (-1.0f, 1.0f, sampleValue);

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.addSample (ch, i, sampleValue);

        fundamentalPhase += freq / sampleRate;
        if (fundamentalPhase >= 1.0)
            fundamentalPhase -= 1.0;

        octavePhase += (freq * 2.0) / sampleRate;
        if (octavePhase >= 1.0)
            octavePhase -= 1.0;

        secondOctavePhase += (freq * 4.0) / sampleRate;
        if (secondOctavePhase >= 1.0)
            secondOctavePhase -= 1.0;
    }
}

}
