#pragma once
#include <cmath>
#include <algorithm>
#include <vector>

namespace YCL {
namespace DSP {

class Compressor {
public:
    struct Params {
        float threshold = -18.0f;   // dB
        float ratio = 3.0f;         // 1:1 to 20:1
        float attack = 3.0f;        // ms
        float release = 150.0f;     // ms
        float knee = 6.0f;          // dB
        float lookahead = 5.0f;     // ms
        float makeupGain = 6.0f;    // dB
        bool autoMakeup = true;
    };

    Compressor() = default;
    ~Compressor() = default;

    void prepare(double sampleRate, int maxBlockSize) {
        mSampleRate = static_cast<float>(sampleRate);
        mMaxBlockSize = maxBlockSize;
        mLookaheadSamples = static_cast<int>(mParams.lookahead * mSampleRate / 1000.0f);
        mLookaheadBuffer.assign(2 * (mLookaheadSamples + maxBlockSize), 0.0f);
        mWritePos = 0;
        mAttackCoeff = calcCoeff(mParams.attack);
        mReleaseCoeff = calcCoeff(mParams.release);
        mEnvelope = 0.0f;
        mGain = 1.0f;
        mMakeupGainLinear = 1.0f;
        updateMakeupGain();
    }

    void setParams(const Params& params) {
        bool lookaheadChanged = std::abs(params.lookahead - mParams.lookahead) > 0.1f;
        mParams = params;
        mAttackCoeff = calcCoeff(params.attack);
        mReleaseCoeff = calcCoeff(params.release);
        if (lookaheadChanged || mLookaheadSamples == 0) {
            mLookaheadSamples = static_cast<int>(params.lookahead * mSampleRate / 1000.0f);
            int newSize = 2 * (mLookaheadSamples + mMaxBlockSize);
            if (newSize != static_cast<int>(mLookaheadBuffer.size())) {
                mLookaheadBuffer.assign(newSize, 0.0f);
                mWritePos = 0;
            }
        }
        updateMakeupGain();
    }

    void process(float* inOutL, float* inOutR, int numSamples) {
        int bufferSize = static_cast<int>(mLookaheadBuffer.size()) / 2;

        for (int i = 0; i < numSamples; ++i) {
            // Write current input to lookahead buffer
            mLookaheadBuffer[mWritePos] = inOutL[i];
            mLookaheadBuffer[mWritePos + bufferSize] = inOutR[i];

            // Read delayed signal (lookahead)
            int readPos = mWritePos - mLookaheadSamples;
            if (readPos < 0) readPos += bufferSize;

            float delayedL = mLookaheadBuffer[readPos];
            float delayedR = mLookaheadBuffer[readPos + bufferSize];

            // Sidechain from delayed signal (lookahead detection)
            float sidechain = (std::abs(delayedL) + std::abs(delayedR)) * 0.5f;
            float levelDb = sidechain > 0.0f ? 20.0f * std::log10(sidechain) : -120.0f;

            // Compression with soft knee
            float gainDb = computeGainDb(levelDb);
            float targetGain = std::pow(10.0f, gainDb / 20.0f);

            // Envelope follower
            if (targetGain < mEnvelope) {
                mEnvelope = targetGain + (mEnvelope - targetGain) * mAttackCoeff;
            } else {
                mEnvelope = targetGain + (mEnvelope - targetGain) * mReleaseCoeff;
            }

            mGain = std::clamp(mEnvelope * mMakeupGainLinear, 0.0f, 10.0f);

            // Apply to current (non-delayed) signal
            inOutL[i] *= mGain;
            inOutR[i] *= mGain;

            mWritePos = (mWritePos + 1) % bufferSize;
        }
    }

    float getGainReductionDb() const {
        float gr = mGain / mMakeupGainLinear;
        return gr > 0.0f ? 20.0f * std::log10(gr) : -60.0f;
    }

    float getEnvelope() const { return mEnvelope; }
    int getLatencySamples() const { return mLookaheadSamples; }

    void reset() {
        std::fill(mLookaheadBuffer.begin(), mLookaheadBuffer.end(), 0.0f);
        mWritePos = 0;
        mEnvelope = 1.0f;
        mGain = 1.0f;
    }

private:
    float computeGainDb(float levelDb) const {
        if (levelDb <= mParams.threshold - mParams.knee * 0.5f) {
            // Below knee - linear
            return 0.0f;
        } else if (levelDb >= mParams.threshold + mParams.knee * 0.5f) {
            // Above knee - compressed
            float overThreshold = levelDb - mParams.threshold;
            return -overThreshold * (1.0f - 1.0f / mParams.ratio);
        } else {
            // Within knee - soft transition
            float x = (levelDb - mParams.threshold) / mParams.knee + 0.5f; // 0..1
            float x2 = x * x;
            float x3 = x2 * x;
            // Smoothstep: 3x^2 - 2x^3
            float smooth = 3.0f * x2 - 2.0f * x3;
            float overThreshold = levelDb - mParams.threshold;
            float compressedDb = -overThreshold * (1.0f - 1.0f / mParams.ratio);
            return compressedDb * smooth;
        }
    }

    float calcCoeff(float timeMs) const {
        if (timeMs <= 0.0f) return 0.0f;
        return std::exp(-1.0f / (timeMs * 0.001f * mSampleRate));
    }

    void updateMakeupGain() {
        if (mParams.autoMakeup) {
            // Estimate makeup gain based on threshold and ratio
            // Approximate: makeup ≈ -threshold * (1 - 1/ratio) * 0.5
            float estimatedGr = -mParams.threshold * (1.0f - 1.0f / mParams.ratio) * 0.5f;
            mMakeupGainLinear = std::pow(10.0f, estimatedGr / 20.0f);
        } else {
            mMakeupGainLinear = std::pow(10.0f, mParams.makeupGain / 20.0f);
        }
    }

    Params mParams;
    float mSampleRate = 48000.0f;
    int mMaxBlockSize = 1024;
    int mLookaheadSamples = 0;
    std::vector<float> mLookaheadBuffer;
    int mWritePos = 0;
    int mBufferSize = 0;
    float mAttackCoeff = 0.0f;
    float mReleaseCoeff = 0.0f;
    float mEnvelope = 1.0f;
    float mGain = 1.0f;
    float mMakeupGainLinear = 1.0f;
};

} // namespace DSP
} // namespace YCL