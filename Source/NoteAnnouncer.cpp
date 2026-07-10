#include "NoteAnnouncer.h"
#include "NoteUtils.h"

namespace chooner
{

namespace
{
    // The one-octave-up layer starts fading in over a much wider window than the
    // configured in-tune threshold, so it acts as an early "getting warmer" cue;
    // the two-octaves-up layer is reserved for the tight threshold itself.
    constexpr double wideWindowMultiplier = 8.0;
}

NoteAnnouncer::NoteAnnouncer (PitchDetector& detectorIn, ToneEngine& toneEngineIn, juce::AudioProcessorValueTreeState& apvtsIn)
    : detector (detectorIn), toneEngine (toneEngineIn), apvts (apvtsIn)
{
}

NoteAnnouncer::~NoteAnnouncer()
{
    stop();
}

void NoteAnnouncer::start()
{
    startTimerHz (30);
}

void NoteAnnouncer::stop()
{
    stopTimer();
}

void NoteAnnouncer::timerCallback()
{
    auto rawFrequencyHz = detector.getDetectedFrequencyHz();

    if (rawFrequencyHz <= 0.0)
    {
        lastCandidateMidiNote = -1000;
        return;
    }

    auto referenceHzRaw = (double) apvts.getRawParameterValue ("referenceHz")->load();
    auto referenceHz = std::isfinite (referenceHzRaw) ? referenceHzRaw : 440.0;

    // A malformed or hand-edited session/preset could restore a NaN parameter
    // value (NormalisableRange's clamp doesn't catch NaN), and truncating a NaN
    // float to an integer is undefined behaviour, so guard it explicitly.
    auto hysteresisMsRaw = apvts.getRawParameterValue ("hysteresisMs")->load();
    auto hysteresisMs = (juce::int64) (std::isfinite (hysteresisMsRaw) ? hysteresisMsRaw : 100.0f);
    auto centsThreshold = (double) apvts.getRawParameterValue ("centsThreshold")->load();

    auto now = (juce::int64) juce::Time::getMillisecondCounter();

    auto candidate = nearestNote (rawFrequencyHz, referenceHz);

    if (candidate.midiNote != lastCandidateMidiNote)
    {
        lastCandidateMidiNote = candidate.midiNote;
        candidateStableSinceMs = now;
    }

    if (candidate.midiNote != lockedMidiNote && (now - candidateStableSinceMs) >= hysteresisMs)
    {
        lockedMidiNote = candidate.midiNote;
        hasLockedNote = true;
        displayNoteName = candidate.name;

        toneEngine.setTargetFrequencyHz (candidate.targetFrequencyHz);
        toneEngine.setNoteValid (true);

        // The actual screen-reader announcement is fired from PluginEditor
        // instead of here: it needs a live Component to anchor the platform
        // announcement to the plugin's own window (see PlatformAnnouncer.h),
        // and NoteAnnouncer has no UI to anchor to when no editor is open.
    }

    if (! hasLockedNote)
        return;

    auto lockedFrequencyHz = midiNoteToFrequency ((double) lockedMidiNote, referenceHz);
    displayCents = 1200.0 * std::log2 (rawFrequencyHz / lockedFrequencyHz);

    auto absCents = std::abs (displayCents);
    auto wideWindowCents = centsThreshold * wideWindowMultiplier;

    auto oneOctaveUpAmount = wideWindowCents > 0.0 ? 1.0 - (absCents / wideWindowCents) : 0.0;
    auto twoOctavesUpAmount = centsThreshold > 0.0 ? 1.0 - (absCents / centsThreshold) : 0.0;

    toneEngine.setOctaveBlend ((float) juce::jlimit (0.0, 1.0, oneOctaveUpAmount),
                               (float) juce::jlimit (0.0, 1.0, twoOctavesUpAmount));
}

}
