#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <vector>

namespace chooner
{

/** Estimates the fundamental frequency of a monophonic signal using the YIN
    algorithm. Audio-thread callers only ever push samples into a lock-free
    FIFO; the actual analysis (which needs a window of tens of milliseconds
    of audio) runs on a background thread so it never blocks the audio callback.
*/
class PitchDetector : private juce::Thread
{
public:
    PitchDetector();
    ~PitchDetector() override;

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    /** Audio-thread only: copies a block of (mono) input samples into the
        analysis FIFO and wakes the background thread once enough new
        samples have arrived to justify another analysis pass.
    */
    void pushSamples (const float* data, int numSamples);

    /** Returns 0.0 when no clear pitch has been detected (silence/noise). */
    double getDetectedFrequencyHz() const noexcept { return detectedFrequencyHz.load (std::memory_order_relaxed); }

private:
    void run() override;
    double computeYinFrequency() const;

    double sampleRate = 44100.0;
    int tauMin = 2, tauMax = 128, windowSize = 256, hopSize = 64;

    juce::AbstractFifo fifo { 1 << 15 };
    std::vector<float> fifoBuffer;

    std::vector<float> slidingWindow;
    mutable std::vector<float> yinScratch;

    std::atomic<double> detectedFrequencyHz { 0.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchDetector)
};

}
