#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>

namespace YCL {
namespace DSP {

class Meters {
public:
    static constexpr int kSpectrumBands = 32;

    struct MeterData {
        float inputL = -60.0f;      // dBFS
        float inputR = -60.0f;
        float outputL = -60.0f;
        float outputR = -60.0f;
        float gainReduction = 0.0f; // dB (positive = reduction)
        float lufs = -60.0f;        // LUFS integrated
        std::array<float, kSpectrumBands> spectrum{};
    };

    Meters() = default;
    ~Meters() = default;

    void prepare(double sampleRate, int maxBlockSize) {
        mSampleRate = static_cast<float>(sampleRate);

        // LUFS (EBU R128) - K-weighting filters
        initKWeighting();

        // Spectrum analyzer - 1/3 octave bands
        initSpectrumBands();

        reset();
    }

    void processInput(const float* inL, const float* inR, int numSamples) {
        // Peak/RMS for input meters
        float sumSqL = 0.0f, sumSqR = 0.0f;
        float peakL = mPeakInputL, peakR = mPeakInputR;

        for (int i = 0; i < numSamples; ++i) {
            float xL = inL[i];
            float xR = inR[i];
            sumSqL += xL * xL;
            sumSqR += xR * xR;
            peakL = std::max(peakL, std::abs(xL));
            peakR = std::max(peakR, std::abs(xR));
        }

        float rmsL = std::sqrt(sumSqL / numSamples);
        float rmsR = std::sqrt(sumSqR / numSamples);

        // Ballistics: peak hold + decay
        mPeakInputL = peakL;
        mPeakInputR = peakR;

        // RMS with smoothing (300ms time constant)
        float rmsCoeff = std::exp(-1.0f / (0.3f * mSampleRate / numSamples));
        mRmsInputL = rmsL + (mRmsInputL - rmsL) * rmsCoeff;
        mRmsInputR = rmsR + (mRmsInputR - rmsR) * rmsCoeff;

        // Update spectrum
        updateSpectrum(inL, inR, numSamples);

        // LUFS momentary
        updateLUFS(inL, inR, numSamples);
    }

    void processOutput(const float* outL, const float* outR, int numSamples) {
        float peakL = 0.0f, peakR = 0.0f;
        for (int i = 0; i < numSamples; ++i) {
            peakL = std::max(peakL, std::abs(outL[i]));
            peakR = std::max(peakR, std::abs(outR[i]));
        }
        mPeakOutputL = peakL;
        mPeakOutputR = peakR;
    }

    void setGainReduction(float grDb) {
        mGainReduction = std::clamp(grDb, -40.0f, 0.0f);
    }

    MeterData getMeterData() const {
        MeterData data;
        data.inputL = mRmsInputL > 0.0f ? 20.0f * std::log10(mRmsInputL) : -60.0f;
        data.inputR = mRmsInputR > 0.0f ? 20.0f * std::log10(mRmsInputR) : -60.0f;
        data.outputL = mPeakOutputL > 0.0f ? 20.0f * std::log10(mPeakOutputL) : -60.0f;
        data.outputR = mPeakOutputR > 0.0f ? 20.0f * std::log10(mPeakOutputR) : -60.0f;
        data.gainReduction = -mGainReduction; // Positive for display
        data.lufs = mIntegratedLUFS;
        data.spectrum = mSpectrumDb;
        return data;
    }

    void reset() {
        mPeakInputL = mPeakInputR = 0.0f;
        mRmsInputL = mRmsInputR = 0.0f;
        mPeakOutputL = mPeakOutputR = 0.0f;
        mGainReduction = 0.0f;
        mIntegratedLUFS = -60.0f;
        mLUFSMomentary = -60.0f;
        mLUFSShortTerm = -60.0f;
        mSpectrumBands.fill({0, 0});
        mSpectrumDb.fill(-60.0f);
        mSpectrumSmoothing.fill(0.0f);
    }

private:
    // K-weighting filter coefficients (pre-computed for common sample rates)
    struct Biquad {
        float b0=1, b1=0, b2=0, a1=0, a2=0;
        float z1=0, z2=0;
    };

    void initKWeighting() {
        // Pre-warped bilinear transform for 48kHz
        // High-shelf ~1.5kHz, +4dB
        // High-pass ~38Hz
        // Simplified: two biquads in series
        float fs = mSampleRate;

        // High-pass 38Hz, Q=0.707
        float w0 = 2.0f * M_PI * 38.0f / fs;
        float cosw0 = std::cos(w0);
        float sinw0 = std::sin(w0);
        float alpha = sinw0 / (2.0f * 0.707f);
        mKWeightHP = {
            (1 + cosw0) * 0.5f, -(1 + cosw0), (1 + cosw0) * 0.5f,
            1 + alpha, -2 * cosw0, 1 - alpha, 0, 0
        };

        // High-shelf 1.5kHz, +4dB, Q=0.707
        float A = std::pow(10.0f, 4.0f / 40.0f);
        w0 = 2.0f * M_PI * 1500.0f / fs;
        cosw0 = std::cos(w0);
        sinw0 = std::sin(w0);
        float beta = std::sqrt((A*A + 1.0f/A) * (1.0f/0.707f - 1.0f) + 2.0f);
        float a0 = (A+1) + (A-1)*cosw0 + beta*sinw0;
        mKWeightHS = {
            A * ((A+1) - (A-1)*cosw0 + beta*sinw0) / a0,
            2*A * ((A-1) - (A+1)*cosw0) / a0,
            A * ((A+1) - (A-1)*cosw0 - beta*sinw0) / a0,
            ((A+1) + (A-1)*cosw0 + beta*sinw0) / a0,
            -2 * ((A-1) + (A+1)*cosw0) / a0,
            ((A+1) + (A-1)*cosw0 - beta*sinw0) / a0, 0, 0
        };
    }

    void initSpectrumBands() {
        // 1/3 octave bands from 20Hz to 20kHz
        float centerFreqs[kSpectrumBands] = {
            20, 25, 31.5, 40, 50, 63, 80, 100,
            125, 160, 200, 250, 315, 400, 500, 630,
            800, 1000, 1250, 1600, 2000, 2500, 3150, 4000,
            5000, 6300, 8000, 10000, 12500, 16000, 20000, 25000
        };

        for (int i = 0; i < kSpectrumBands; ++i) {
            float fc = centerFreqs[i];
            float bw = fc * 0.23f; // 1/3 octave bandwidth factor
            float w0 = 2.0f * M_PI * fc / mSampleRate;
            float cosw0 = std::cos(w0);
            float sinw0 = std::sin(w0);
            float alpha = sinw0 * std::sinh(M_PI * bw / fc / 2.0f); // Approximation
            // Bandpass biquad
            float b0 = alpha;
            float b1 = 0;
            float b2 = -alpha;
            float a0 = 1 + alpha;
            float a1 = -2 * cosw0;
            float a2 = 1 - alpha;
            mSpectrumBands[i] = {b0/a0, b1/a0, b2/a0, a1/a0, a2/a0, 0, 0};
        }
    }

    float processBiquad(float x, Biquad& bq) {
        float y = bq.b0 * x + bq.z1;
        bq.z1 = bq.b1 * x - bq.a1 * y + bq.z2;
        bq.z2 = bq.b2 * x - bq.a2 * y;
        return y;
    }

    void updateLUFS(const float* inL, const float* inR, int numSamples) {
        float sumSq = 0.0f;
        for (int i = 0; i < numSamples; ++i) {
            float xL = processBiquad(inL[i], mKWeightHP);
            xL = processBiquad(xL, mKWeightHS);
            float xR = processBiquad(inR[i], mKWeightHP);
            xR = processBiquad(xR, mKWeightHS);
            sumSq += (xL * xL + xR * xR) * 0.5f;
        }
        float meanSq = sumSq / numSamples;
        if (meanSq > 0.0f) {
            float lufs = -0.691f + 10.0f * std::log10(meanSq); // EBU R128 offset
            // Momentary (400ms)
            float momentaryCoeff = std::exp(-1.0f / (0.4f * mSampleRate / numSamples));
            mLUFSMomentary = lufs + (mLUFSMomentary - lufs) * momentaryCoeff;
            // Short term (3s)
            float shortCoeff = std::exp(-1.0f / (3.0f * mSampleRate / numSamples));
            mLUFSShortTerm = lufs + (mLUFSShortTerm - lufs) * shortCoeff;
            // Integrated (infinite)
            mIntegratedLUFS = lufs + (mIntegratedLUFS - lufs) * 0.999f;
        }
    }

    void updateSpectrum(const float* inL, const float* inR, int numSamples) {
        float smoothingCoeff = std::exp(-1.0f / (0.1f * mSampleRate / numSamples)); // 100ms
        for (int b = 0; b < kSpectrumBands; ++b) {
            float sumSq = 0.0f;
            Biquad& bq = mSpectrumBands[b];
            for (int i = 0; i < numSamples; ++i) {
                float x = (inL[i] + inR[i]) * 0.5f;
                float y = processBiquad(x, bq);
                sumSq += y * y;
            }
            float rms = std::sqrt(sumSq / numSamples);
            float db = rms > 0.0f ? 20.0f * std::log10(rms) : -60.0f;
            mSpectrumDb[b] = db + (mSpectrumDb[b] - db) * smoothingCoeff;
        }
    }

    float mSampleRate = 48000.0f;

    // Input meters
    float mPeakInputL = 0.0f, mPeakInputR = 0.0f;
    float mRmsInputL = 0.0f, mRmsInputR = 0.0f;

    // Output meters
    float mPeakOutputL = 0.0f, mPeakOutputR = 0.0f;

    // Gain reduction
    float mGainReduction = 0.0f;

    // LUFS
    Biquad mKWeightHP, mKWeightHS;
    float mIntegratedLUFS = -60.0f;
    float mLUFSMomentary = -60.0f;
    float mLUFSShortTerm = -60.0f;

    // Spectrum
    struct BiquadFull { float b0, b1, b2, a1, a2, z1, z2; };
    std::array<BiquadFull, kSpectrumBands> mSpectrumBands;
    std::array<float, kSpectrumBands> mSpectrumDb;
    std::array<float, kSpectrumBands> mSpectrumSmoothing;
};

} // namespace DSP
} // namespace YCL