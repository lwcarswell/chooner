#include "PitchDetector.h"

namespace chooner
{

namespace
{
    constexpr double minFrequencyHz = 60.0;   // below low guitar E (82.4 Hz), with margin
    constexpr double maxFrequencyHz = 1500.0; // comfortably above the highest fretted notes
    constexpr float yinThreshold = 0.15f;
    constexpr float silenceRmsThreshold = 0.001f; // -60 dBFS
}

PitchDetector::PitchDetector() : Thread ("Chooner Pitch Detector")
{
}

PitchDetector::~PitchDetector()
{
    stopThread (2000);
}

void PitchDetector::prepare (double newSampleRate, int /*maxBlockSize*/)
{
    stopThread (2000);

    sampleRate = newSampleRate;
    tauMax = (int) std::ceil (sampleRate / minFrequencyHz);
    tauMin = juce::jmax (2, (int) std::floor (sampleRate / maxFrequencyHz));
    windowSize = juce::nextPowerOfTwo (tauMax * 2);
    hopSize = windowSize / 4;

    fifo.setTotalSize (juce::nextPowerOfTwo (windowSize * 4));
    fifoBuffer.assign ((size_t) fifo.getTotalSize(), 0.0f);

    slidingWindow.clear();
    slidingWindow.reserve ((size_t) windowSize * 2);
    yinScratch.assign ((size_t) tauMax + 1, 0.0f);

    detectedFrequencyHz.store (0.0);

    startThread (Priority::high);
}

void PitchDetector::reset()
{
    slidingWindow.clear();
    detectedFrequencyHz.store (0.0);
}

void PitchDetector::pushSamples (const float* data, int numSamples)
{
    int start1, size1, start2, size2;
    fifo.prepareToWrite (numSamples, start1, size1, start2, size2);

    if (size1 > 0) std::copy (data, data + size1, fifoBuffer.begin() + start1);
    if (size2 > 0) std::copy (data + size1, data + size1 + size2, fifoBuffer.begin() + start2);

    fifo.finishedWrite (size1 + size2);

    notify();
}

void PitchDetector::run()
{
    while (! threadShouldExit())
    {
        wait (100);

        if (threadShouldExit())
            break;

        auto numReady = fifo.getNumReady();

        if (numReady < hopSize)
            continue;

        int start1, size1, start2, size2;
        fifo.prepareToRead (numReady, start1, size1, start2, size2);

        if (size1 > 0) slidingWindow.insert (slidingWindow.end(), fifoBuffer.begin() + start1, fifoBuffer.begin() + start1 + size1);
        if (size2 > 0) slidingWindow.insert (slidingWindow.end(), fifoBuffer.begin() + start2, fifoBuffer.begin() + start2 + size2);

        fifo.finishedRead (size1 + size2);

        if ((int) slidingWindow.size() > windowSize)
            slidingWindow.erase (slidingWindow.begin(), slidingWindow.end() - windowSize);

        if ((int) slidingWindow.size() < windowSize)
            continue;

        detectedFrequencyHz.store (computeYinFrequency());
    }
}

double PitchDetector::computeYinFrequency() const
{
    const float* buf = slidingWindow.data();

    double rmsSum = 0.0;
    for (int i = 0; i < windowSize; ++i)
        rmsSum += (double) buf[i] * (double) buf[i];
    auto rms = std::sqrt (rmsSum / (double) windowSize);

    if (rms < silenceRmsThreshold)
        return 0.0;

    yinScratch[0] = 1.0f;

    for (int tau = 1; tau <= tauMax; ++tau)
    {
        float sum = 0.0f;
        for (int j = 0; j < tauMax; ++j)
        {
            auto diff = buf[j] - buf[j + tau];
            sum += diff * diff;
        }
        yinScratch[(size_t) tau] = sum;
    }

    float runningSum = 0.0f;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        runningSum += yinScratch[(size_t) tau];
        yinScratch[(size_t) tau] = runningSum <= 0.0f ? 1.0f : yinScratch[(size_t) tau] * (float) tau / runningSum;
    }

    int tauEstimate = -1;
    for (int tau = tauMin; tau <= tauMax; ++tau)
    {
        if (yinScratch[(size_t) tau] < yinThreshold)
        {
            while (tau + 1 <= tauMax && yinScratch[(size_t) (tau + 1)] < yinScratch[(size_t) tau])
                ++tau;

            tauEstimate = tau;
            break;
        }
    }

    if (tauEstimate <= 0)
        return 0.0;

    double betterTau = (double) tauEstimate;

    if (tauEstimate > tauMin && tauEstimate < tauMax)
    {
        auto s0 = yinScratch[(size_t) (tauEstimate - 1)];
        auto s1 = yinScratch[(size_t) tauEstimate];
        auto s2 = yinScratch[(size_t) (tauEstimate + 1)];
        auto denom = 2.0f * (2.0f * s1 - s2 - s0);

        if (std::abs (denom) > 1.0e-9f)
            betterTau += (double) ((s2 - s0) / denom);
    }

    if (betterTau <= 0.0)
        return 0.0;

    return sampleRate / betterTau;
}

}
