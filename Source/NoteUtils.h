#pragma once

#include <juce_core/juce_core.h>
#include <cmath>

namespace chooner
{

struct NoteInfo
{
    int midiNote = 69;
    juce::String name = "A4";
    double targetFrequencyHz = 440.0;
    double cents = 0.0;
};

inline double frequencyToMidiNote (double frequencyHz, double referenceHz)
{
    return 69.0 + 12.0 * std::log2 (frequencyHz / referenceHz);
}

inline double midiNoteToFrequency (double midiNote, double referenceHz)
{
    return referenceHz * std::pow (2.0, (midiNote - 69.0) / 12.0);
}

inline juce::String midiNoteName (int midiNote)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    auto pitchClass = ((midiNote % 12) + 12) % 12;
    auto octave = midiNote / 12 - 1;
    return juce::String (names[pitchClass]) + juce::String (octave);
}

/** Resolves a detected frequency to the nearest note, along with the signed
    deviation in cents (negative = flat, positive = sharp).
*/
inline NoteInfo nearestNote (double frequencyHz, double referenceHz)
{
    NoteInfo info;

    if (frequencyHz <= 0.0)
        return info;

    auto exactMidiNote = frequencyToMidiNote (frequencyHz, referenceHz);
    auto roundedMidiNote = (int) std::lround (exactMidiNote);

    info.midiNote = roundedMidiNote;
    info.name = midiNoteName (roundedMidiNote);
    info.targetFrequencyHz = midiNoteToFrequency ((double) roundedMidiNote, referenceHz);
    info.cents = (exactMidiNote - (double) roundedMidiNote) * 100.0;

    return info;
}

}
