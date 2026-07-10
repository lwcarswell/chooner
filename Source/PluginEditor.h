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

    juce::Slider toneVolumeSlider, baseVolumeSlider, octaveOneVolumeSlider, octaveTwoVolumeSlider;
    juce::Label toneVolumeCaption, baseVolumeCaption, octaveOneVolumeCaption, octaveTwoVolumeCaption;

    juce::ComboBox waveTypeCombo;
    juce::Label waveTypeCaption;

    juce::ToggleButton announceNotesToggle;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hysteresisAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> centsAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> referenceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> toneVolumeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> baseVolumeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> octaveOneVolumeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> octaveTwoVolumeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveTypeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> announceNotesAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChoonerAudioProcessorEditor)
};

}
