#pragma once
#include <cmath>
#include <algorithm>
#include <vector>
#include <random>

namespace YCL {
namespace DSP {

class Reverb {
public:
    enum class Type { Room = 0, Hall = 1, Plate = 2, Chamber = 3 };

    struct Params {
        Type type = Type::Plate;
        float preDelay = 20.0f;   // ms
        float decay = 2.5f;       // seconds
        float size = 60.0f;       // %
        float damping = 40.0f;    // %
        float mix = 30.0f;        // %
        float lowCut = 200.0f;    // Hz
        float highCut = 12000.0f; // Hz
        float width = 70.0f;      // %
    };

    Reverb() = default;
    ~Reverb() = default;

    void prepare(double sampleRate, int maxBlockSize) {
        mSampleRate = static_cast<float>(sampleRate);
        mMaxBlockSize = maxBlockSize;

        // Pre-delay buffer
        int maxPreDelaySamples = static_cast<int>(200.0f * mSampleRate / 1000.0f);
        mPreDelayBufferL.assign(maxPreDelaySamples, 0.0f);
        mPreDelayBufferR.assign(maxPreDelaySamples, 0.0f);
        mPreDelayWritePos = 0;

        // FDN (Feedback Delay Network) - 8 delay lines
        mNumDelayLines = 8;
        mDelayLinesL.assign(mNumDelayLines, std::vector<float>());
        mDelayLinesR.assign(mNumDelayLines, std::vector<float>());
        mDelayWritePos.assign(mNumDelayLines, 0);

        // Initialize delay line lengths (prime numbers for good diffusion)
        int baseLen = static_cast<int>(mSampleRate * 0.1f); // ~100ms base
        const int primeOffsets[8] = { 1117, 1399, 1753, 2017, 2311, 2719, 3001, 3319 };
        for (int i = 0; i < mNumDelayLines; ++i) {
            int len = baseLen + primeOffsets[i];
            mDelayLinesL[i].assign(len, 0.0f);
            mDelayLinesR[i].assign(len, 0.0f);
        }

        // Filters
        mLowCutZ1L = mLowCutZ1R = 0.0f;
        mHighCutZ1L = mHighCutZ1R = 0.0f;
        mDampingZ1L.assign(mNumDelayLines, 0.0f);
        mDampingZ1R.assign(mNumDelayLines, 0.0f);

        // Mixing matrix (Hadamard/orthogonal)
        initMixingMatrix();

        updateParams();
    }

    void setParams(const Params& params) {
        mParams = params;
        updateParams();
    }

    void process(float* inOutL, float* inOutR, int numSamples) {
        float mix = mParams.mix * 0.01f;
        int preDelaySamples = static_cast<int>(mParams.preDelay * mSampleRate / 1000.0f);
        int preDelaySize = static_cast<int>(mPreDelayBufferL.size());

        for (int i = 0; i < numSamples; ++i) {
            // Input with pre-delay
            float inL = inOutL[i];
            float inR = inOutR[i];

            // Write to pre-delay
            mPreDelayBufferL[mPreDelayWritePos] = inL;
            mPreDelayBufferR[mPreDelayWritePos] = inR;

            // Read from pre-delay
            int readPos = mPreDelayWritePos - preDelaySamples;
            if (readPos < 0) readPos += preDelaySize;

            float delayedInL = mPreDelayBufferL[readPos];
            float delayedInR = mPreDelayBufferR[readPos];

            // Input filters
            delayedInL = processHighCut(delayedInL, mHighCutZ1L);
            delayedInL = processLowCut(delayedInL, mLowCutZ1L);
            delayedInR = processHighCut(delayedInR, mHighCutZ1R);
            delayedInR = processLowCut(delayedInR, mLowCutZ1R);

            // Distribute input to delay lines
            float inputs[8];
            for (int d = 0; d < mNumDelayLines; ++d) {
                inputs[d] = (d % 2 == 0) ? delayedInL : delayedInR;
            }

            // FDN processing
            float outputsL[8] = {0};
            float outputsR[8] = {0};

            for (int d = 0; d < mNumDelayLines; ++d) {
                std::vector<float>& lineL = mDelayLinesL[d];
                std::vector<float>& lineR = mDelayLinesR[d];
                int len = static_cast<int>(lineL.size());
                int wp = mDelayWritePos[d];

                // Read
                float outL = lineL[wp];
                float outR = lineR[wp];

                // Damping filter (low-pass in feedback)
                outL = processDamping(outL, mDampingZ1L[d]);
                outR = processDamping(outR, mDampingZ1R[d]);

                // Apply feedback matrix
                float fbL = 0.0f, fbR = 0.0f;
                for (int k = 0; k < mNumDelayLines; ++k) {
                    fbL += mMixingMatrix[d][k] * outputsL[k];
                    fbR += mMixingMatrix[d][k] * outputsR[k];
                }

                // Write new value
                float newL = inputs[d] + fbL * mFeedbackGain;
                float newR = inputs[d] + fbR * mFeedbackGain;

                lineL[wp] = newL;
                lineR[wp] = newR;

                outputsL[d] = outL;
                outputsR[d] = outR;

                mDelayWritePos[d] = (wp + 1) % len;
            }

            // Sum outputs
            float wetL = 0.0f, wetR = 0.0f;
            for (int d = 0; d < mNumDelayLines; ++d) {
                wetL += outputsL[d];
                wetR += outputsR[d];
            }
            wetL *= mOutputGain;
            wetR *= mOutputGain;

            // Stereo width
            float mid = (wetL + wetR) * 0.5f;
            float side = (wetL - wetR) * 0.5f;
            float widthFactor = mParams.width * 0.02f;
            side *= widthFactor;
            wetL = mid + side;
            wetR = mid - side;

            // Mix dry/wet
            inOutL[i] = inL * (1.0f - mix) + wetL * mix;
            inOutR[i] = inR * (1.0f - mix) + wetR * mix;

            mPreDelayWritePos = (mPreDelayWritePos + 1) % preDelaySize;
        }
    }

    void reset() {
        for (auto& line : mDelayLinesL) std::fill(line.begin(), line.end(), 0.0f);
        for (auto& line : mDelayLinesR) std::fill(line.begin(), line.end(), 0.0f);
        std::fill(mPreDelayBufferL.begin(), mPreDelayBufferL.end(), 0.0f);
        std::fill(mPreDelayBufferR.begin(), mPreDelayBufferR.end(), 0.0f);
        std::fill(mDelayWritePos.begin(), mDelayWritePos.end(), 0);
        mPreDelayWritePos = 0;
        mLowCutZ1L = mLowCutZ1R = 0.0f;
        mHighCutZ1L = mHighCutZ1R = 0.0f;
        std::fill(mDampingZ1L.begin(), mDampingZ1L.end(), 0.0f);
        std::fill(mDampingZ1R.begin(), mDampingZ1R.end(), 0.0f);
    }

private:
    void updateParams() {
        // Feedback gain from decay time
        // Target: energy decays by 60dB in mParams.decay seconds
        float rt60 = mParams.decay;
        float avgDelay = 0.0f;
        for (int d = 0; d < mNumDelayLines; ++d) {
            avgDelay += static_cast<float>(mDelayLinesL[d].size());
        }
        avgDelay /= mNumDelayLines;
        avgDelay /= mSampleRate;

        // Gain per pass
        mFeedbackGain = std::pow(10.0f, -3.0f * avgDelay / rt60);
        mFeedbackGain = std::clamp(mFeedbackGain, 0.0f, 0.99f);

        // Size scales delay lengths
        float sizeFactor = 0.5f + mParams.size * 0.01f;
        // (Delay lines are fixed, we scale feedback instead)

        // Damping
        float dampingFreq = 200.0f + (1.0f - mParams.damping * 0.01f) * 18000.0f;
        mDampingCoeff = std::exp(-2.0f * M_PI * dampingFreq / mSampleRate);

        // Output gain compensation
        mOutputGain = 0.15f * (1.0f + mParams.size * 0.01f);

        // Input filters
        float wcLow = 2.0f * M_PI * mParams.lowCut / mSampleRate;
        mLowCutCoeff = wcLow / (wcLow + 1.0f);

        float wcHigh = 2.0f * M_PI * mParams.highCut / mSampleRate;
        mHighCutCoeff = 1.0f / (wcHigh + 1.0f);
    }

    void initMixingMatrix() {
        // Scaled Hadamard matrix for 8x8
        mMixingMatrix.assign(8, std::vector<float>(8, 0.0f));
        float scale = 1.0f / std::sqrt(8.0f);

        for (int i = 0; i < 8; ++i) {
            for (int j = 0; j < 8; ++j) {
                // Hadamard: H[i][j] = (-1)^(popcount(i&j))
                int bits = __builtin_popcount(i & j);
                mMixingMatrix[i][j] = (bits % 2 == 0) ? scale : -scale;
            }
        }
    }

    float processLowCut(float x, float& z1) {
        // High-pass
        float y = x - z1;
        z1 = x - mLowCutCoeff * y;
        return y;
    }

    float processHighCut(float x, float& z1) {
        // Low-pass
        float y = mHighCutCoeff * x + (1.0f - mHighCutCoeff) * z1;
        z1 = y;
        return y;
    }

    float processDamping(float x, float& z1) {
        // Low-pass damping
        float y = (1.0f - mDampingCoeff) * x + mDampingCoeff * z1;
        z1 = y;
        return y;
    }

    Params mParams;
    float mSampleRate = 48000.0f;
    int mMaxBlockSize = 1024;

    // Pre-delay
    std::vector<float> mPreDelayBufferL;
    std::vector<float> mPreDelayBufferR;
    int mPreDelayWritePos = 0;

    // FDN
    int mNumDelayLines = 8;
    std::vector<std::vector<float>> mDelayLinesL;
    std::vector<std::vector<float>> mDelayLinesR;
    std::vector<int> mDelayWritePos;
    std::vector<std::vector<float>> mMixingMatrix;
    float mFeedbackGain = 0.5f;
    float mOutputGain = 0.15f;

    // Filters
    float mLowCutCoeff = 0.0f;
    float mHighCutCoeff = 0.0f;
    float mDampingCoeff = 0.0f;
    float mLowCutZ1L = 0.0f, mLowCutZ1R = 0.0f;
    float mHighCutZ1L = 0.0f, mHighCutZ1R = 0.0f;
    std::vector<float> mDampingZ1L;
    std::vector<float> mDampingZ1R;
};

} // namespace DSP
} // namespace YCL