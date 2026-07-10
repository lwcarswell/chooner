#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace chooner
{

ChoonerAudioProcessor::ChoonerAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout()),
      noteAnnouncer (pitchDetector, toneEngine, apvts)
{
}

ChoonerAudioProcessor::~ChoonerAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ChoonerAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "hysteresisMs", 1 },
        "Hysteresis",
        juce::NormalisableRange<float> (50.0f, 500.0f, 1.0f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "centsThreshold", 1 },
        "In-Tune Threshold",
        juce::NormalisableRange<float> (1.0f, 25.0f, 0.1f),
        6.0f,
        juce::AudioParameterFloatAttributes().withLabel ("cents")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "referenceHz", 1 },
        "Reference Pitch",
        juce::NormalisableRange<float> (400.0f, 480.0f, 0.1f),
        440.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "waveType", 1 },
        "Wave Type",
        juce::StringArray { "Square", "Sawtooth", "Sine", "Triangle" },
        1)); // Sawtooth

    return { params.begin(), params.end() };
}

void ChoonerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    pitchDetector.prepare (sampleRate, samplesPerBlock);
    toneEngine.prepare (sampleRate, samplesPerBlock);
    monoAnalysisBuffer.setSize (1, samplesPerBlock);

    noteAnnouncer.start();
}

void ChoonerAudioProcessor::releaseResources()
{
    noteAnnouncer.stop();
}

bool ChoonerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOutput = layouts.getMainOutputChannelSet();

    if (mainOutput != juce::AudioChannelSet::mono() && mainOutput != juce::AudioChannelSet::stereo())
        return false;

    return mainOutput == layouts.getMainInputChannelSet();
}

void ChoonerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();

    monoAnalysisBuffer.setSize (1, numSamples, false, false, true);
    monoAnalysisBuffer.clear();

    for (int ch = 0; ch < numChannels; ++ch)
        monoAnalysisBuffer.addFrom (0, 0, buffer, ch, 0, numSamples, 1.0f / (float) juce::jmax (1, numChannels));

    auto* monoData = monoAnalysisBuffer.getReadPointer (0);
    pitchDetector.pushSamples (monoData, numSamples);

    double rmsSum = 0.0;
    for (int i = 0; i < numSamples; ++i)
        rmsSum += (double) monoData[i] * (double) monoData[i];

    auto rms = (float) std::sqrt (rmsSum / (double) juce::jmax (1, numSamples));
    toneEngine.setInputLevel (rms);

    // Guard against a NaN/out-of-range restored parameter value: truncating a
    // non-finite float to int is undefined behaviour.
    auto waveTypeRaw = apvts.getRawParameterValue ("waveType")->load();
    auto waveTypeIndex = std::isfinite (waveTypeRaw) ? (int) juce::jlimit (0.0f, 3.0f, waveTypeRaw) : 0;
    toneEngine.setWaveType (static_cast<ToneEngine::WaveType> (waveTypeIndex));

    // Input is left untouched aside from the tone added on top, so the dry
    // signal passes through with no added latency.
    toneEngine.renderAdd (buffer);
}

juce::AudioProcessorEditor* ChoonerAudioProcessor::createEditor()
{
    return new ChoonerAudioProcessorEditor (*this);
}

void ChoonerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ChoonerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new chooner::ChoonerAudioProcessor();
}
