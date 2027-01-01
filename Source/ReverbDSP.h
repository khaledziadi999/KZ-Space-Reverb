#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace kz {

constexpr float kPi = 3.14159265358979323846f;

inline float flushDenormal(float x) noexcept
{
    return (std::fabs(x) < 1.0e-20f) ? 0.0f : x;
}

class OnePoleSmoother {
public:
    void prepare(double sampleRate, float timeMs = 15.0f) noexcept
    {
        const double tau = std::max(0.001, static_cast<double>(timeMs) * 0.001);
        coeff = static_cast<float>(1.0 - std::exp(-1.0 / (tau * std::max(1.0, sampleRate))));
    }

    void reset(float initialValue) noexcept
    {
        current = initialValue;
        target = initialValue;
    }

    void setTarget(float newTarget) noexcept
    {
        target = newTarget;
    }

    float next() noexcept
    {
        current += coeff * (target - current);
        current = flushDenormal(current);
        return current;
    }

private:
    float coeff = 0.01f;
    float current = 0.0f;
    float target = 0.0f;
};

class BiquadFilter {
public:
    void reset() noexcept
    {
        z1 = 0.0f;
        z2 = 0.0f;
    }

    void setHighPass(double sampleRate, float freqHz, float q = 0.7071f) noexcept
    {
        const float clamped = std::clamp(freqHz, 15.0f, static_cast<float>(sampleRate * 0.45));
        const float w0 = 2.0f * kPi * clamped / static_cast<float>(sampleRate);
        const float cosW0 = std::cos(w0);
        const float alpha = std::sin(w0) / (2.0f * q);

        const float a0 = 1.0f + alpha;
        b0 = ((1.0f + cosW0) * 0.5f) / a0;
        b1 = -(1.0f + cosW0) / a0;
        b2 = ((1.0f + cosW0) * 0.5f) / a0;
        a1 = (-2.0f * cosW0) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setLowPass(double sampleRate, float freqHz, float q = 0.7071f) noexcept
    {
        const float clamped = std::clamp(freqHz, 50.0f, static_cast<float>(sampleRate * 0.45));
        const float w0 = 2.0f * kPi * clamped / static_cast<float>(sampleRate);
        const float cosW0 = std::cos(w0);
        const float alpha = std::sin(w0) / (2.0f * q);

        const float a0 = 1.0f + alpha;
        b0 = ((1.0f - cosW0) * 0.5f) / a0;
        b1 = (1.0f - cosW0) / a0;
        b2 = ((1.0f - cosW0) * 0.5f) / a0;
        a1 = (-2.0f * cosW0) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    float process(float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = flushDenormal(b1 * x - a1 * y + z2);
        z2 = flushDenormal(b2 * x - a2 * y);
        return y;
    }

private:
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;
};

class DelayLine {
public:
    void prepare(int maxSamples)
    {
        const int sz = std::max(8, maxSamples + 4);
        buffer.assign(static_cast<size_t>(sz), 0.0f);
        writeIndex = 0;
    }

    void clear() noexcept
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        writeIndex = 0;
    }

    float process(float input, float delaySamples) noexcept
    {
        const int size = static_cast<int>(buffer.size());
        if (size <= 0)
            return input;

        buffer[static_cast<size_t>(writeIndex)] = input;

        const float clampedDelay = std::clamp(delaySamples, 0.0f, static_cast<float>(size - 2));
        float readPos = static_cast<float>(writeIndex) - clampedDelay;
        if (readPos < 0.0f)
            readPos += static_cast<float>(size);

        const int idx0 = static_cast<int>(readPos) % size;
        const int idx1 = (idx0 + 1) % size;
        const float frac = readPos - std::floor(readPos);

        const float out = buffer[static_cast<size_t>(idx0)] * (1.0f - frac)
                        + buffer[static_cast<size_t>(idx1)] * frac;

        writeIndex = (writeIndex + 1) % size;
        return out;
    }

private:
    std::vector<float> buffer;
    int writeIndex = 0;
};

class CombFilter {
public:
    void prepare(int delayLength)
    {
        const int sz = std::max(4, delayLength);
        buffer.assign(static_cast<size_t>(sz), 0.0f);
        index = 0;
        filterStore = 0.0f;
    }

    void clear() noexcept
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        index = 0;
        filterStore = 0.0f;
    }

    float process(float input, float feedback, float damp1, float damp2) noexcept
    {
        const float output = buffer[static_cast<size_t>(index)];
        filterStore = flushDenormal(output * damp2 + filterStore * damp1);
        buffer[static_cast<size_t>(index)] = flushDenormal(input + filterStore * feedback);

        if (++index >= static_cast<int>(buffer.size()))
            index = 0;

        return output;
    }

private:
    std::vector<float> buffer;
    int index = 0;
    float filterStore = 0.0f;
};

class AllpassFilter {
public:
    void prepare(int delayLength, float feedbackVal = 0.5f)
    {
        const int sz = std::max(4, delayLength);
        buffer.assign(static_cast<size_t>(sz), 0.0f);
        index = 0;
        feedback = feedbackVal;
    }

    void clear() noexcept
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        index = 0;
    }

    float process(float input) noexcept
    {
        const float bufOut = buffer[static_cast<size_t>(index)];
        const float output = -input + bufOut;
        buffer[static_cast<size_t>(index)] = flushDenormal(input + bufOut * feedback);

        if (++index >= static_cast<int>(buffer.size()))
            index = 0;

        return output;
    }

private:
    std::vector<float> buffer;
    int index = 0;
    float feedback = 0.5f;
};

struct ReverbParams {
    float mix = 0.30f;          // 0.0 .. 1.0
    float decay = 0.65f;        // 0.0 .. 1.0
    float preDelayMs = 20.0f;   // 0.0 .. 200.0
    float damping = 0.45f;      // 0.0 .. 1.0
    float lowCutHz = 180.0f;    // 20.0 .. 1000.0
    float highCutHz = 8000.0f;  // 1000.0 .. 20000.0
    float width = 1.0f;         // 0.0 .. 1.0
};

class StereoReverbDSP {
public:
    static constexpr int kNumCombs = 8;
    static constexpr int kNumAllpasses = 4;

    void prepare(double newSampleRate)
    {
        sampleRate = std::max(8000.0, newSampleRate);
        const double scale = sampleRate / 44100.0;

        // Prime-based comb & allpass tunings scaled to host sample rate
        constexpr std::array<int, kNumCombs> kCombTuning = {
            1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617
        };
        constexpr std::array<int, kNumAllpasses> kAllpassTuning = {
            556, 441, 341, 225
        };
        constexpr int kStereoSpread = 23;

        for (int i = 0; i < kNumCombs; ++i) {
            const int lenL = std::max(8, static_cast<int>(std::round(kCombTuning[static_cast<size_t>(i)] * scale)));
            const int lenR = std::max(8, static_cast<int>(std::round((kCombTuning[static_cast<size_t>(i)] + kStereoSpread) * scale)));
            combsL[static_cast<size_t>(i)].prepare(lenL);
            combsR[static_cast<size_t>(i)].prepare(lenR);
        }

        for (int i = 0; i < kNumAllpasses; ++i) {
            const int lenL = std::max(8, static_cast<int>(std::round(kAllpassTuning[static_cast<size_t>(i)] * scale)));
            const int lenR = std::max(8, static_cast<int>(std::round((kAllpassTuning[static_cast<size_t>(i)] + kStereoSpread) * scale)));
            allpassesL[static_cast<size_t>(i)].prepare(lenL, 0.5f);
            allpassesR[static_cast<size_t>(i)].prepare(lenR, 0.5f);
        }

        // Input diffusers for smooth transient bloom
        inDiffL[0].prepare(std::max(8, static_cast<int>(std::round(142.0 * scale))), 0.625f);
        inDiffL[1].prepare(std::max(8, static_cast<int>(std::round(107.0 * scale))), 0.625f);
        inDiffR[0].prepare(std::max(8, static_cast<int>(std::round(151.0 * scale))), 0.625f);
        inDiffR[1].prepare(std::max(8, static_cast<int>(std::round(113.0 * scale))), 0.625f);

        // Pre-delay up to 250 ms
        const int maxPreDelaySamples = static_cast<int>(std::ceil(sampleRate * 0.25));
        preDelayL.prepare(maxPreDelaySamples);
        preDelayR.prepare(maxPreDelaySamples);

        mixSmooth.prepare(sampleRate, 20.0f);
        decaySmooth.prepare(sampleRate, 25.0f);
        dampSmooth.prepare(sampleRate, 20.0f);
        preDelaySmooth.prepare(sampleRate, 35.0f);
        widthSmooth.prepare(sampleRate, 20.0f);

        reset();
        updateParams(currentParams, true);
    }

    void reset() noexcept
    {
        for (auto& c : combsL) c.clear();
        for (auto& c : combsR) c.clear();
        for (auto& a : allpassesL) a.clear();
        for (auto& a : allpassesR) a.clear();
        for (auto& d : inDiffL) d.clear();
        for (auto& d : inDiffR) d.clear();
        preDelayL.clear();
        preDelayR.clear();
        hpL.reset();
        hpR.reset();
        lpL.reset();
        lpR.reset();
    }

    void updateParams(const ReverbParams& p, bool snap = false) noexcept
    {
        currentParams = p;

        const float mixClamped = std::clamp(p.mix, 0.0f, 1.0f);
        const float decayClamped = std::clamp(p.decay, 0.0f, 1.0f);
        // Musical curve: maps 0..1 to comb feedback 0.68..0.975
        const float shapedDecay = 0.68f + 0.295f * std::pow(decayClamped, 0.72f);
        const float dampClamped = std::clamp(p.damping, 0.0f, 1.0f) * 0.78f;
        const float preDelaySamples = std::clamp(p.preDelayMs, 0.0f, 200.0f) * 0.001f * static_cast<float>(sampleRate);
        const float widthClamped = std::clamp(p.width, 0.0f, 1.0f);

        if (snap) {
            mixSmooth.reset(mixClamped);
            decaySmooth.reset(shapedDecay);
            dampSmooth.reset(dampClamped);
            preDelaySmooth.reset(preDelaySamples);
            widthSmooth.reset(widthClamped);
        } else {
            mixSmooth.setTarget(mixClamped);
            decaySmooth.setTarget(shapedDecay);
            dampSmooth.setTarget(dampClamped);
            preDelaySmooth.setTarget(preDelaySamples);
            widthSmooth.setTarget(widthClamped);
        }

        if (snap || std::fabs(p.lowCutHz - lastLowCutHz) > 0.1f) {
            lastLowCutHz = p.lowCutHz;
            hpL.setHighPass(sampleRate, p.lowCutHz);
            hpR.setHighPass(sampleRate, p.lowCutHz);
        }

        if (snap || std::fabs(p.highCutHz - lastHighCutHz) > 0.5f) {
            lastHighCutHz = p.highCutHz;
            lpL.setLowPass(sampleRate, p.highCutHz);
            lpR.setLowPass(sampleRate, p.highCutHz);
        }
    }

    void processStereo(float* leftChannel, float* rightChannel, int numSamples) noexcept
    {
        constexpr float kInputGain = 0.015f;
        constexpr float kWetScale = 3.0f;

        for (int s = 0; s < numSamples; ++s) {
            const float dryL = leftChannel[s];
            const float dryR = rightChannel[s];

            const float mix = mixSmooth.next();
            const float feedback = decaySmooth.next();
            const float damp1 = dampSmooth.next();
            const float damp2 = 1.0f - damp1;
            const float preDelaySamps = preDelaySmooth.next();
            const float width = widthSmooth.next();

            // Pre-delay stereo input
            const float pdL = preDelayL.process(dryL, preDelaySamps);
            const float pdR = preDelayR.process(dryR, preDelaySamps);

            // Feed scaled stereo-blended signal through input diffusers
            float inL = (pdL * 0.7f + pdR * 0.3f) * kInputGain;
            float inR = (pdR * 0.7f + pdL * 0.3f) * kInputGain;

            inL = inDiffL[1].process(inDiffL[0].process(inL));
            inR = inDiffR[1].process(inDiffR[0].process(inR));

            // Parallel comb filter bank
            float outL = 0.0f;
            float outR = 0.0f;
            for (int i = 0; i < kNumCombs; ++i) {
                outL += combsL[static_cast<size_t>(i)].process(inL, feedback, damp1, damp2);
                outR += combsR[static_cast<size_t>(i)].process(inR, feedback, damp1, damp2);
            }

            // Series output allpass diffusers
            for (int i = 0; i < kNumAllpasses; ++i) {
                outL = allpassesL[static_cast<size_t>(i)].process(outL);
                outR = allpassesR[static_cast<size_t>(i)].process(outR);
            }

            // Wet tone shaping (Low Cut & High Cut)
            outL = lpL.process(hpL.process(outL * kWetScale));
            outR = lpR.process(hpR.process(outR * kWetScale));

            // Stereo width via Mid/Side blending
            const float wet1 = width * 0.5f + 0.5f;
            const float wet2 = (1.0f - width) * 0.5f;
            const float wideL = outL * wet1 + outR * wet2;
            const float wideR = outR * wet1 + outL * wet2;

            // Smooth equal-power-inspired dry/wet blend
            const float dryGain = std::cos(mix * kPi * 0.5f);
            const float wetGain = std::sin(mix * kPi * 0.5f);

            leftChannel[s] = dryL * dryGain + wideL * wetGain;
            rightChannel[s] = dryR * dryGain + wideR * wetGain;
        }
    }

private:
    double sampleRate = 44100.0;
    ReverbParams currentParams;
    float lastLowCutHz = -1.0f;
    float lastHighCutHz = -1.0f;

    std::array<CombFilter, kNumCombs> combsL;
    std::array<CombFilter, kNumCombs> combsR;
    std::array<AllpassFilter, kNumAllpasses> allpassesL;
    std::array<AllpassFilter, kNumAllpasses> allpassesR;
    std::array<AllpassFilter, 2> inDiffL;
    std::array<AllpassFilter, 2> inDiffR;

    DelayLine preDelayL;
    DelayLine preDelayR;

    BiquadFilter hpL, hpR;
    BiquadFilter lpL, lpR;

    OnePoleSmoother mixSmooth;
    OnePoleSmoother decaySmooth;
    OnePoleSmoother dampSmooth;
    OnePoleSmoother preDelaySmooth;
    OnePoleSmoother widthSmooth;
};

} // namespace kz
