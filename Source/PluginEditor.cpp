#include "PluginEditor.h"
#include "PlatformAnnouncer.h"

namespace chooner
{

ChoonerAudioProcessorEditor::ChoonerAudioProcessorEditor (ChoonerAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    noteLabel.setJustificationType (juce::Justification::centred);
    noteLabel.setFont (juce::Font (juce::FontOptions (48.0f, juce::Font::bold)));
    noteLabel.setText ("-", juce::dontSendNotification);
    noteLabel.setTitle ("Nearest note");
    noteLabel.setAccessible (true);
    addAndMakeVisible (noteLabel);

    auto& apvts = processorRef.getValueTreeState();

    configureSlider (hysteresisSlider, hysteresisCaption, "Hysteresis time", "Hysteresis (ms)");
    hysteresisAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "hysteresisMs", hysteresisSlider);

    configureSlider (centsSlider, centsCaption, "In-tune threshold", "In-Tune Threshold (cents)");
    centsAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "centsThreshold", centsSlider);

    configureSlider (referenceSlider, referenceCaption, "Reference pitch", "Reference Pitch (Hz)");
    referenceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "referenceHz", referenceSlider);

    configureSlider (toneVolumeSlider, toneVolumeCaption, "Tone volume", "Tone Volume (dB)");
    toneVolumeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "toneVolumeDb", toneVolumeSlider);

    configureSlider (baseVolumeSlider, baseVolumeCaption, "Base volume", "Base Volume (dB)");
    baseVolumeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "baseVolumeDb", baseVolumeSlider);

    configureSlider (octaveOneVolumeSlider, octaveOneVolumeCaption, "Octave 1 volume", "Octave 1 Volume (dB)");
    octaveOneVolumeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "octaveOneVolumeDb", octaveOneVolumeSlider);

    configureSlider (octaveTwoVolumeSlider, octaveTwoVolumeCaption, "Octave 2 volume", "Octave 2 Volume (dB)");
    octaveTwoVolumeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "octaveTwoVolumeDb", octaveTwoVolumeSlider);

    waveTypeCombo.addItem ("Square", 1);
    waveTypeCombo.addItem ("Sawtooth", 2);
    waveTypeCombo.addItem ("Sine", 3);
    waveTypeCombo.addItem ("Triangle", 4);
    waveTypeCombo.setTitle ("Wave type");
    waveTypeCombo.setAccessible (true);
    addAndMakeVisible (waveTypeCombo);
    waveTypeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "waveType", waveTypeCombo);

    waveTypeCaption.setText ("Wave Type", juce::dontSendNotification);
    waveTypeCaption.setJustificationType (juce::Justification::centred);
    waveTypeCaption.setFont (juce::Font (juce::FontOptions (14.0f)));
    waveTypeCaption.attachToComponent (&waveTypeCombo, false);
    addAndMakeVisible (waveTypeCaption);

    announceNotesToggle.setButtonText ("Announce Notes");
    announceNotesToggle.setTitle ("Announce notes");
    announceNotesToggle.setAccessible (true);
    addAndMakeVisible (announceNotesToggle);
    announceNotesAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "announceNotes", announceNotesToggle);

    setSize (560, 620);
    startTimerHz (15);
}

ChoonerAudioProcessorEditor::~ChoonerAudioProcessorEditor()
{
    stopTimer();
}

juce::Slider& ChoonerAudioProcessorEditor::configureSlider (juce::Slider& slider, juce::Label& label,
                                                             const juce::String& title, const juce::String& labelText)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 100, 20);
    slider.setTitle (title);
    slider.setAccessible (true);
    addAndMakeVisible (slider);

    label.setText (labelText, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::FontOptions (14.0f)));
    label.attachToComponent (&slider, false);
    addAndMakeVisible (label);

    return slider;
}

void ChoonerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void ChoonerAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16);

    noteLabel.setBounds (area.removeFromTop (100));

    area.removeFromTop (24); // space for the wave type caption label
    waveTypeCombo.setBounds (area.removeFromTop (24).withSizeKeepingCentre (160, 24));

    area.removeFromTop (8);
    announceNotesToggle.setBounds (area.removeFromTop (24).withSizeKeepingCentre (200, 24));

    area.removeFromTop (24); // space for slider caption labels

    auto behaviourSliderArea = area.removeFromTop (140);
    auto behaviourSliderWidth = behaviourSliderArea.getWidth() / 3;

    hysteresisSlider.setBounds (behaviourSliderArea.removeFromLeft (behaviourSliderWidth).reduced (8));
    centsSlider.setBounds (behaviourSliderArea.removeFromLeft (behaviourSliderWidth).reduced (8));
    referenceSlider.setBounds (behaviourSliderArea.reduced (8));

    area.removeFromTop (24); // space for volume slider caption labels

    auto volumeSliderArea = area.removeFromTop (140);
    auto volumeSliderWidth = volumeSliderArea.getWidth() / 4;

    toneVolumeSlider.setBounds (volumeSliderArea.removeFromLeft (volumeSliderWidth).reduced (8));
    baseVolumeSlider.setBounds (volumeSliderArea.removeFromLeft (volumeSliderWidth).reduced (8));
    octaveOneVolumeSlider.setBounds (volumeSliderArea.removeFromLeft (volumeSliderWidth).reduced (8));
    octaveTwoVolumeSlider.setBounds (volumeSliderArea.reduced (8));
}

void ChoonerAudioProcessorEditor::timerCallback()
{
    auto& announcer = processorRef.getNoteAnnouncer();

    if (! announcer.hasLockedANote())
    {
        noteLabel.setText ("-", juce::dontSendNotification);
        return;
    }

    auto cents = announcer.getDisplayCents();

    juce::String text = announcer.getDisplayNoteName();
    text << "   " << (cents >= 0.0 ? "+" : "") << juce::String (cents, 1) << " cents";

    if (announcer.isInTune())
        text << "  (in tune)";

    noteLabel.setText (text, juce::dontSendNotification);

    auto noteName = announcer.getDisplayNoteName();
    auto announceEnabled = announceNotesToggle.getToggleState();

    if (announceEnabled && noteName != lastAnnouncedNote)
    {
        lastAnnouncedNote = noteName;

        announceToScreenReader (*this, noteName);

        // Also fire a value-changed notification directly on this label's own
        // accessibility element, as a supplementary channel while the editor
        // is open (some hosts/AT combinations pick this up even if the
        // announcement API above doesn't reach VoiceOver for some reason).
        if (auto* handler = noteLabel.getAccessibilityHandler())
            handler->notifyAccessibilityEvent (juce::AccessibilityEvent::valueChanged);
    }
    else if (! announceEnabled)
    {
        lastAnnouncedNote = noteName;
    }
}

}
