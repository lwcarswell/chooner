#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PitchDetector.h"
#include "ToneEngine.h"

namespace chooner
{

/** Watches the raw pitch estimate from PitchDetector and turns it into a
    stable "locked" note using a debounce (hysteresis) window, so that both
    the screen-reader announcement and the audio feedback only update once
    the input has settled on a new note rather than on every jittery frame.
    Runs entirely on the message thread (JUCE Timer callback).
*/
class NoteAnnouncer : private juce::Timer
{
public:
    NoteAnnouncer (PitchDetector& detector, ToneEngine& toneEngine, juce::AudioProcessorValueTreeState& apvts);
    ~NoteAnnouncer() override;

    void start();
    void stop();

    juce::String getDisplayNoteName() const noexcept { return displayNoteName; }
    double getDisplayCents() const noexcept { return displayCents; }
    bool isInTune() const noexcept { return hasLockedNote && std::abs (displayCents) <= (double) apvts.getRawParameterValue ("centsThreshold")->load(); }
    bool hasLockedANote() const noexcept { return hasLockedNote; }

private:
    void timerCallback() override;

    PitchDetector& detector;
    ToneEngine& toneEngine;
    juce::AudioProcessorValueTreeState& apvts;

    int lastCandidateMidiNote = -1000;
    juce::int64 candidateStableSinceMs = 0;

    int lockedMidiNote = -1000;
    bool hasLockedNote = false;

    juce::String displayNoteName = "-";
    double displayCents = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NoteAnnouncer)
};

}
