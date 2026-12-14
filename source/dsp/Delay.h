#pragma once
#include <cmath>
#include <algorithm>
#include <vector>

namespace YCL {
namespace DSP {

class Delay {
public:
    struct Params {
        float time = 250.0f;      // ms (when not synced)
        bool sync = true;         // tempo sync
        float noteValue = 0.5f;   // 1/4, 1/8, 1/16, etc. (0.25, 0.5, 1.0, 2.0)
        float feedback = 30.0f;   // %
        float mix = 25.0f;        // %
        float lowCut = 200.0f;    // Hz
        float highCut = 16000.0f; // Hz
        bool pingPong = false;
        float width = 50.0f;      // %
    };

    Delay() = default;
    ~Delay() = default;

    void prepare(double sampleRate, int maxBlockSize) {
        mSampleRate = static_cast<float>(sampleRate);
        mMaxBlockSize = maxBlockSize;
        mMaxDelaySamples = static_cast<int>(3000.0f * mSampleRate / 1000.0f); // 3s max
        mDelayBufferL.assign(mMaxDelaySamples, 0.0f);
        mDelayBufferR.assign(mMaxDelaySamples, 0.0f);
        mWritePos = 0;
        mLowCutZ1L = mLowCutZ1R = 0.0f;
        mHighCutZ1L = mHighCutZ1R = 0.0f;
        updateCoefficients();
    }

    void setParams(const Params& params) {
        mParams = params;
        updateCoefficients();
    }

    void setTempo(float bpm) {
        mTempo = bpm > 0.0f ? bpm : 120.0f;
    }

    void process(float* inOutL, float* inOutR, int numSamples) {
        float delaySamples = getCurrentDelaySamples();
        int intDelay = static_cast<int>(delaySamples);
        float frac = delaySamples - intDelay;

        for (int i = 0; i < numSamples; ++i) {
            // Read with linear interpolation
            float delayedL = readInterpolated(mDelayBufferL, mWritePos - intDelay, frac);
            float delayedR = readInterpolated(mDelayBufferR, mWritePos - intDelay, frac);

            // Ping-pong: swap L/R on each feedback iteration
            if (mParams.pingPong) {
                std::swap(delayedL, delayedR);
            }

            // Filter in feedback path
            delayedL = processLowCut(delayedL, mLowCutZ1L);
            delayedL = processHighCut(delayedL, mHighCutZ1L);
            delayedR = processLowCut(delayedR, mLowCutZ1R);
            delayedR = processHighCut(delayedR, mHighCutZ1R);

            // Feedback
            float fb = mParams.feedback * 0.01f;
            float inputL = inOutL[i] + delayedL * fb;
            float inputR = inOutR[i] + delayedR * fb;

            // Write to buffer
            mDelayBufferL[mWritePos] = inputL;
            mDelayBufferR[mWritePos] = inputR;

            // Mix dry/wet
            float mix = mParams.mix * 0.01f;
            inOutL[i] = inOutL[i] * (1.0f - mix) + delayedL * mix;
            inOutR[i] = inOutR[i] * (1.0f - mix) + delayedR * mix;

            // Stereo width on wet signal
            if (mParams.width != 50.0f) {
                float mid = (inOutL[i] + inOutR[i]) * 0.5f;
                float side = (inOutL[i] - inOutR[i]) * 0.5f;
                float widthFactor = mParams.width * 0.02f; // 0..2
                side *= widthFactor;
                inOutL[i] = mid + side;
                inOutR[i] = mid - side;
            }

            mWritePos = (mWritePos + 1) % mMaxDelaySamples;
        }
    }

    void reset() {
        std::fill(mDelayBufferL.begin(), mDelayBufferL.end(), 0.0f);
        std::fill(mDelayBufferR.begin(), mDelayBufferR.end(), 0.0f);
        mWritePos = 0;
        mLowCutZ1L = mLowCutZ1R = 0.0f;
        mHighCutZ1L = mHighCutZ1R = 0.0f;
    }

private:
    float getCurrentDelaySamples() const {
        if (mParams.sync && mTempo > 0.0f) {
            // noteValue: 1.0 = whole, 0.5 = half, 0.25 = quarter, 0.125 = eighth, etc.
            float beatMs = 60000.0f / mTempo;
            float noteMs = beatMs * 4.0f * mParams.noteValue; // 4 beats per whole note
            return noteMs * mSampleRate / 1000.0f;
        }
        return mParams.time * mSampleRate / 1000.0f;
    }

    void updateCoefficients() {
        // Low cut (high-pass) - 1st order
        float wcLow = 2.0f * M_PI * mParams.lowCut / mSampleRate;
        mLowCutCoeff = wcLow / (wcLow + 1.0f);

        // High cut (low-pass) - 1st order
        float wcHigh = 2.0f * M_PI * mParams.highCut / mSampleRate;
        mHighCutCoeff = 1.0f / (wcHigh + 1.0f);
    }

    float readInterpolated(const std::vector<float>& buffer, int pos, float frac) const {
        int size = static_cast<int>(buffer.size());
        int pos0 = pos % size;
        if (pos0 < 0) pos0 += size;
        int pos1 = (pos0 + 1) % size;
        float y0 = buffer[pos0];
        float y1 = buffer[pos1];
        return y0 + frac * (y1 - y0);
    }

    float processLowCut(float x, float& z1) {
        // High-pass: y = coeff * (x - x_prev + y_prev)
        float y = mLowCutCoeff * (x - z1 + z1); // simplified
        // Proper 1st order HP:
        float y = x - z1;
        z1 = x - mLowCutCoeff * y;
        return y;
    }

    float processHighCut(float x, float& z1) {
        // Low-pass: y = coeff * x + (1 - coeff) * y_prev
        float y = mHighCutCoeff * x + (1.0f - mHighCutCoeff) * z1;
        z1 = y;
        return y;
    }

    Params mParams;
    float mSampleRate = 48000.0f;
    int mMaxBlockSize = 1024;
    int mMaxDelaySamples = 0;
    std::vector<float> mDelayBufferL;
    std::vector<float> mDelayBufferR;
    int mWritePos = 0;
    float mTempo = 120.0f;

    float mLowCutCoeff = 0.0f;
    float mHighCutCoeff = 0.0f;
    float mLowCutZ1L = 0.0f, mLowCutZ1R = 0.0f;
    float mHighCutZ1L = 0.0f, mHighCutZ1R = 0.0f;
};

} // namespace DSP
} // namespace YCL