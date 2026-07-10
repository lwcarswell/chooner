#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace chooner
{

class ChoonerAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ChoonerAudioProcessorEditor (ChoonerAudioProcessor&);
    ~ChoonerAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    juce::Slider& configureSlider (juce::Slider& slider, juce::Label& label, const juce::String& title, const juce::String& labelText);

    ChoonerAudioProcessor& processorRef;

    juce::Label noteLabel;
    juce::String lastAnnouncedNote;

    juce::Slider hysteresisSlider, centsSlider, referenceSlider;
    juce::Label hysteresisCaption, centsCaption, referenceCaption;

    juce::ComboBox waveTypeCombo;
    juce::Label waveTypeCaption;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hysteresisAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> centsAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> referenceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveTypeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChoonerAudioProcessorEditor)
};

}
