#pragma once
#include <cmath>
#include <algorithm>

namespace YCL {
namespace DSP {

class Gate {
public:
    struct Params {
        float threshold = -40.0f;  // dB
        float ratio = 4.0f;        // 1:1 to 20:1
        float attack = 1.0f;       // ms
        float release = 100.0f;    // ms
        float hold = 50.0f;        // ms
    };

    Gate() = default;
    ~Gate() = default;

    void prepare(double sampleRate, int maxBlockSize) {
        mSampleRate = static_cast<float>(sampleRate);
        mAttackCoeff = calcCoeff(mParams.attack);
        mReleaseCoeff = calcCoeff(mParams.release);
        mHoldSamples = static_cast<int>(mParams.hold * mSampleRate / 1000.0f);
        mEnvelope = 0.0f;
        mHoldCounter = 0;
        mGain = 1.0f;
    }

    void setParams(const Params& params) {
        mParams = params;
        mAttackCoeff = calcCoeff(params.attack);
        mReleaseCoeff = calcCoeff(params.release);
        mHoldSamples = static_cast<int>(params.hold * mSampleRate / 1000.0f);
    }

    void process(float* inOutL, float* inOutR, int numSamples) {
        for (int i = 0; i < numSamples; ++i) {
            // Sidechain: mono sum for detection
            float sidechain = (std::abs(inOutL[i]) + std::abs(inOutR[i])) * 0.5f;
            float levelDb = sidechain > 0.0f ? 20.0f * std::log10(sidechain) : -120.0f;

            // Gate logic
            float targetGain = 1.0f;
            if (levelDb < mParams.threshold) {
                // Below threshold - apply attenuation
                float overThreshold = levelDb - mParams.threshold; // negative
                float attenuationDb = overThreshold * (1.0f - 1.0f / mParams.ratio);
                targetGain = std::pow(10.0f, attenuationDb / 20.0f);

                // Attack: gate closes fast
                mEnvelope = targetGain + (mEnvelope - targetGain) * mAttackCoeff;
                mHoldCounter = mHoldSamples;
            } else {
                // Above threshold - open gate
                if (mHoldCounter > 0) {
                    mHoldCounter--;
                    targetGain = 1.0f;
                } else {
                    // Release: gate opens slowly
                    targetGain = 1.0f;
                }
                mEnvelope = targetGain + (mEnvelope - targetGain) * mReleaseCoeff;
            }

            mGain = std::clamp(mEnvelope, 0.0f, 1.0f);

            inOutL[i] *= mGain;
            inOutR[i] *= mGain;
        }
    }

    float getGainReductionDb() const {
        return mGain > 0.0f ? 20.0f * std::log10(mGain) : -60.0f;
    }

    float getEnvelope() const { return mEnvelope; }

    void reset() {
        mEnvelope = 1.0f;
        mGain = 1.0f;
        mHoldCounter = 0;
    }

private:
    float calcCoeff(float timeMs) const {
        if (timeMs <= 0.0f) return 0.0f;
        return std::exp(-1.0f / (timeMs * 0.001f * mSampleRate));
    }

    Params mParams;
    float mSampleRate = 48000.0f;
    float mAttackCoeff = 0.0f;
    float mReleaseCoeff = 0.0f;
    int mHoldSamples = 0;
    int mHoldCounter = 0;
    float mEnvelope = 1.0f;
    float mGain = 1.0f;
};

} // namespace DSP
} // namespace YCL