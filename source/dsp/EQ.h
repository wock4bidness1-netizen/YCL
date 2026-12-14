#pragma once
#include <cmath>
#include <algorithm>

namespace YCL {
namespace DSP {

class EQ {
public:
    enum class Type {
        Bell,
        LowShelf,
        HighShelf
    };

    struct Band {
        bool enabled = true;
        Type type = Type::Bell;
        float freq = 1000.0f;   // Hz
        float gain = 0.0f;      // dB
        float q = 0.707f;       // Q factor
    };

    EQ() = default;
    ~EQ() = default;

    void prepare(double sampleRate, int maxBlockSize) {
        mSampleRate = static_cast<float>(sampleRate);
        mMaxBlockSize = maxBlockSize;
        reset();
    }

    void setBand(int index, const Band& band) {
        if (index >= 0 && index < 2) {
            mBands[index] = band;
            updateCoefficients(index);
        }
    }

    void setBands(const Band* bands, int count) {
        for (int i = 0; i < std::min(count, 2); ++i) {
            mBands[i] = bands[i];
            updateCoefficients(i);
        }
    }

    void process(float* inOutL, float* inOutR, int numSamples) {
        for (int i = 0; i < numSamples; ++i) {
            float xL = inOutL[i];
            float xR = inOutR[i];

            // Process through both bands in series
            for (int b = 0; b < 2; ++b) {
                if (mBands[b].enabled) {
                    xL = processSample(xL, mStateL[b], b);
                    xR = processSample(xR, mStateR[b], b);
                }
            }

            inOutL[i] = xL;
            inOutR[i] = xR;
        }
    }

    void reset() {
        for (int b = 0; b < 2; ++b) {
            mStateL[b] = {0, 0};
            mStateR[b] = {0, 0};
        }
    }

    // For spectrum analyzer
    float getMagnitudeResponse(float freq, int bandIndex) const {
        if (bandIndex < 0 || bandIndex >= 2) return 1.0f;
        const Band& band = mBands[bandIndex];
        if (!band.enabled) return 1.0f;

        float w = 2.0f * M_PI * freq / mSampleRate;
        float cosw = std::cos(w);
        float sinw = std::sin(w);

        // Evaluate biquad transfer function
        float num = mB[bandIndex][0] + mB[bandIndex][1] * cosw + mB[bandIndex][2] * cosw * cosw;
        float den = 1.0f + mA[bandIndex][1] * cosw + mA[bandIndex][2] * cosw * cosw;

        return std::sqrt((num * num) / (den * den));
    }

private:
    struct State {
        float z1 = 0.0f;
        float z2 = 0.0f;
    };

    Band mBands[2];
    State mStateL[2];
    State mStateR[2];
    float mB[2][3] = {{1, 0, 0}, {1, 0, 0}};
    float mA[2][3] = {{1, 0, 0}, {1, 0, 0}};
    float mSampleRate = 48000.0f;
    int mMaxBlockSize = 1024;

    void updateCoefficients(int bandIndex) {
        const Band& band = mBands[bandIndex];
        float w0 = 2.0f * M_PI * band.freq / mSampleRate;
        float cosw0 = std::cos(w0);
        float sinw0 = std::sin(w0);
        float A = std::pow(10.0f, band.gain / 40.0f);
        float alpha = sinw0 / (2.0f * band.q);

        float b0, b1, b2, a0, a1, a2;

        switch (band.type) {
            case Type::Bell: {
                b0 = 1.0f + alpha * A;
                b1 = -2.0f * cosw0;
                b2 = 1.0f - alpha * A;
                a0 = 1.0f + alpha / A;
                a1 = -2.0f * cosw0;
                a2 = 1.0f - alpha / A;
                break;
            }
            case Type::LowShelf: {
                float S = 1.0f; // Shelf slope
                float beta = std::sqrt((A + 1.0f/A) * (1.0f/S - 1.0f) + 2.0f);
                b0 = A * ((A + 1.0f) - (A - 1.0f) * cosw0 + beta * sinw0);
                b1 = 2.0f * A * ((A - 1.0f) - (A + 1.0f) * cosw0);
                b2 = A * ((A + 1.0f) - (A - 1.0f) * cosw0 - beta * sinw0);
                a0 = (A + 1.0f) + (A - 1.0f) * cosw0 + beta * sinw0;
                a1 = -2.0f * ((A - 1.0f) + (A + 1.0f) * cosw0);
                a2 = (A + 1.0f) + (A - 1.0f) * cosw0 - beta * sinw0;
                break;
            }
            case Type::HighShelf: {
                float S = 1.0f;
                float beta = std::sqrt((A + 1.0f/A) * (1.0f/S - 1.0f) + 2.0f);
                b0 = A * ((A + 1.0f) + (A - 1.0f) * cosw0 + beta * sinw0);
                b1 = -2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosw0);
                b2 = A * ((A + 1.0f) + (A - 1.0f) * cosw0 - beta * sinw0);
                a0 = (A + 1.0f) - (A - 1.0f) * cosw0 + beta * sinw0;
                a1 = 2.0f * ((A - 1.0f) - (A + 1.0f) * cosw0);
                a2 = (A + 1.0f) - (A - 1.0f) * cosw0 - beta * sinw0;
                break;
            }
            default: {
                b0 = 1; b1 = 0; b2 = 0; a0 = 1; a1 = 0; a2 = 0;
            }
        }

        mB[bandIndex][0] = b0 / a0;
        mB[bandIndex][1] = b1 / a0;
        mB[bandIndex][2] = b2 / a0;
        mA[bandIndex][1] = a1 / a0;
        mA[bandIndex][2] = a2 / a0;
    }

    float processSample(float x, State& state, int bandIndex) {
        float y = mB[bandIndex][0] * x + state.z1;
        state.z1 = mB[bandIndex][1] * x - mA[bandIndex][1] * y + state.z2;
        state.z2 = mB[bandIndex][2] * x - mA[bandIndex][2] * y;
        return y;
    }
};

} // namespace DSP
} // namespace YCL