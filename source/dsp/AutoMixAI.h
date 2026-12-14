#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>

namespace YCL {
namespace DSP {

class AutoMixAI {
public:
    enum class Profile : int {
        Rap = 0,
        Pop = 1,
        Ballad = 2,
        Spoken = 3,
        Default = 4,
        Count = 5
    };

    struct AnalysisResult {
        Profile detectedProfile = Profile::Default;
        float confidence = 0.0f;
        float rmsLevel = -60.0f;
        float peakLevel = -60.0f;
        float crestFactor = 0.0f;
        float spectralCentroid = 0.0f;
        float spectralFlatness = 0.0f;
        float zeroCrossingRate = 0.0f;
        float lowMidEnergy = 0.0f;   // 200-500 Hz
        float presenceEnergy = 0.0f; // 2-5 kHz
        float airEnergy = 0.0f;      // 10-16 kHz
        float dynamicRange = 0.0f;
    };

    struct PresetParams {
        // Gate
        float gateThreshold = -40.0f;
        float gateRatio = 4.0f;
        float gateAttack = 1.0f;
        float gateRelease = 100.0f;
        float gateHold = 50.0f;

        // Compressor
        float compThreshold = -18.0f;
        float compRatio = 3.0f;
        float compAttack = 3.0f;
        float compRelease = 150.0f;
        float compKnee = 6.0f;
        float compLookahead = 5.0f;
        float compMakeupGain = 6.0f;
        bool compAutoMakeup = true;

        // EQ Clearness
        float clearnessFreq = 350.0f;
        float clearnessGain = -3.0f;
        float clearnessQ = 1.5f;

        // EQ Shine
        float shineFreq = 12000.0f;
        float shineGain = 3.0f;
        float shineQ = 0.7f;

        // Delay
        float delayTime = 250.0f;
        bool delaySync = true;
        float delayFeedback = 30.0f;
        float delayMix = 25.0f;
        float delayLowCut = 200.0f;
        float delayHighCut = 16000.0f;
        bool delayPingPong = false;
        float delayWidth = 50.0f;

        // Reverb
        int revType = 2; // Plate
        float revPreDelay = 20.0f;
        float revDecay = 2.5f;
        float revSize = 60.0f;
        float revDamping = 40.0f;
        float revMix = 30.0f;
        float revLowCut = 200.0f;
        float revHighCut = 12000.0f;
        float revWidth = 70.0f;
    };

    AutoMixAI() = default;
    ~AutoMixAI() = default;

    void prepare(double sampleRate, int maxBlockSize) {
        mSampleRate = static_cast<float>(sampleRate);
        mMaxBlockSize = maxBlockSize;
        mAnalysisBuffer.clear();
        mAnalysisBuffer.reserve(mSampleRate * 5); // 5 seconds max
        mIsAnalyzing = false;
        mAnalysisPos = 0;
        initFactoryPresets();
    }

    void startAnalysis() {
        mIsAnalyzing = true;
        mAnalysisBuffer.clear();
        mAnalysisPos = 0;
    }

    void feedAnalysis(const float* inL, const float* inR, int numSamples) {
        if (!mIsAnalyzing) return;

        for (int i = 0; i < numSamples; ++i) {
            float mono = (inL[i] + inR[i]) * 0.5f;
            mAnalysisBuffer.push_back(mono);
            if (static_cast<int>(mAnalysisBuffer.size()) >= mSampleRate * 5) {
                mIsAnalyzing = false; // Max 5 seconds
                break;
            }
        }
    }

    AnalysisResult analyze() {
        AnalysisResult result;
        if (mAnalysisBuffer.empty()) return result;

        // Basic level analysis
        float sumSq = 0.0f, peak = 0.0f;
        for (float s : mAnalysisBuffer) {
            float absS = std::abs(s);
            sumSq += s * s;
            peak = std::max(peak, absS);
        }
        float rms = std::sqrt(sumSq / mAnalysisBuffer.size());
        result.rmsLevel = rms > 0.0f ? 20.0f * std::log10(rms) : -60.0f;
        result.peakLevel = peak > 0.0f ? 20.0f * std::log10(peak) : -60.0f;
        result.crestFactor = result.peakLevel - result.rmsLevel;

        // Spectral analysis (simple FFT-like using Goertzel for key bands)
        result.spectralCentroid = computeSpectralCentroid();
        result.spectralFlatness = computeSpectralFlatness();
        result.zeroCrossingRate = computeZCR();

        // Band energies
        result.lowMidEnergy = computeBandEnergy(200.0f, 500.0f);
        result.presenceEnergy = computeBandEnergy(2000.0f, 5000.0f);
        result.airEnergy = computeBandEnergy(10000.0f, 16000.0f);

        // Dynamic range (simplified)
        result.dynamicRange = result.crestFactor;

        // Classify profile
        result.detectedProfile = classifyProfile(result);
        result.confidence = computeConfidence(result, result.detectedProfile);

        mLastResult = result;
        mIsAnalyzing = false;
        return result;
    }

    const AnalysisResult& getLastResult() const { return mLastResult; }

    const PresetParams& getPreset(Profile profile) const {
        return mPresets[static_cast<int>(profile)];
    }

    const PresetParams& getPreset(int index) const {
        return mPresets[std::clamp(index, 0, static_cast<int>(Profile::Count) - 1)];
    }

    bool isAnalyzing() const { return mIsAnalyzing; }
    float getAnalysisProgress() const {
        if (!mIsAnalyzing) return 1.0f;
        return std::min(1.0f, static_cast<float>(mAnalysisBuffer.size()) / (mSampleRate * 5.0f));
    }

private:
    void initFactoryPresets() {
        // ---- RAP VOCAL ----
        mPresets[0] = {
            .gateThreshold = -45.0f, .gateRatio = 6.0f, .gateAttack = 0.5f, .gateRelease = 50.0f, .gateHold = 20.0f,
            .compThreshold = -12.0f, .compRatio = 4.0f, .compAttack = 1.0f, .compRelease = 80.0f, .compKnee = 4.0f,
            .compLookahead = 5.0f, .compMakeupGain = 8.0f, .compAutoMakeup = true,
            .clearnessFreq = 300.0f, .clearnessGain = -4.0f, .clearnessQ = 2.0f,
            .shineFreq = 10000.0f, .shineGain = 4.0f, .shineQ = 0.7f,
            .delayTime = 375.0f, .delaySync = true, .delayFeedback = 25.0f, .delayMix = 20.0f,
            .delayLowCut = 300.0f, .delayHighCut = 12000.0f, .delayPingPong = true, .delayWidth = 60.0f,
            .revType = 2, .revPreDelay = 15.0f, .revDecay = 1.8f, .revSize = 50.0f, .revDamping = 50.0f,
            .revMix = 25.0f, .revLowCut = 300.0f, .revHighCut = 10000.0f, .revWidth = 60.0f
        };

        // ---- POP VOCAL ----
        mPresets[1] = {
            .gateThreshold = -40.0f, .gateRatio = 4.0f, .gateAttack = 2.0f, .gateRelease = 150.0f, .gateHold = 50.0f,
            .compThreshold = -18.0f, .compRatio = 3.0f, .compAttack = 5.0f, .compRelease = 200.0f, .compKnee = 8.0f,
            .compLookahead = 5.0f, .compMakeupGain = 6.0f, .compAutoMakeup = true,
            .clearnessFreq = 350.0f, .clearnessGain = -2.0f, .clearnessQ = 1.5f,
            .shineFreq = 12000.0f, .shineGain = 3.0f, .shineQ = 0.7f,
            .delayTime = 500.0f, .delaySync = true, .delayFeedback = 35.0f, .delayMix = 30.0f,
            .delayLowCut = 200.0f, .delayHighCut = 16000.0f, .delayPingPong = false, .delayWidth = 50.0f,
            .revType = 1, .revPreDelay = 30.0f, .revDecay = 3.0f, .revSize = 70.0f, .revDamping = 30.0f,
            .revMix = 35.0f, .revLowCut = 200.0f, .revHighCut = 12000.0f, .revWidth = 70.0f
        };

        // ---- BALLAD VOCAL ----
        mPresets[2] = {
            .gateThreshold = -50.0f, .gateRatio = 3.0f, .gateAttack = 10.0f, .gateRelease = 500.0f, .gateHold = 100.0f,
            .compThreshold = -22.0f, .compRatio = 2.5f, .compAttack = 20.0f, .compRelease = 500.0f, .compKnee = 12.0f,
            .compLookahead = 5.0f, .compMakeupGain = 5.0f, .compAutoMakeup = true,
            .clearnessFreq = 400.0f, .clearnessGain = -1.0f, .clearnessQ = 1.0f,
            .shineFreq = 14000.0f, .shineGain = 2.0f, .shineQ = 0.5f,
            .delayTime = 750.0f, .delaySync = true, .delayFeedback = 40.0f, .delayMix = 25.0f,
            .delayLowCut = 150.0f, .delayHighCut = 18000.0f, .delayPingPong = true, .delayWidth = 80.0f,
            .revType = 1, .revPreDelay = 50.0f, .revDecay = 4.5f, .revSize = 85.0f, .revDamping = 20.0f,
            .revMix = 40.0f, .revLowCut = 150.0f, .revHighCut = 14000.0f, .revWidth = 85.0f
        };

        // ---- SPOKEN WORD ----
        mPresets[3] = {
            .gateThreshold = -35.0f, .gateRatio = 8.0f, .gateAttack = 1.0f, .gateRelease = 100.0f, .gateHold = 30.0f,
            .compThreshold = -15.0f, .compRatio = 5.0f, .compAttack = 2.0f, .compRelease = 100.0f, .compKnee = 3.0f,
            .compLookahead = 5.0f, .compMakeupGain = 10.0f, .compAutoMakeup = true,
            .clearnessFreq = 250.0f, .clearnessGain = -5.0f, .clearnessQ = 2.5f,
            .shineFreq = 8000.0f, .shineGain = 2.0f, .shineQ = 1.0f,
            .delayTime = 0.0f, .delaySync = false, .delayFeedback = 0.0f, .delayMix = 0.0f,
            .delayLowCut = 300.0f, .delayHighCut = 8000.0f, .delayPingPong = false, .delayWidth = 0.0f,
            .revType = 0, .revPreDelay = 10.0f, .revDecay = 0.8f, .revSize = 30.0f, .revDamping = 60.0f,
            .revMix = 10.0f, .revLowCut = 300.0f, .revHighCut = 8000.0f, .revWidth = 30.0f
        };

        // ---- DEFAULT ----
        mPresets[4] = {
            .gateThreshold = -40.0f, .gateRatio = 4.0f, .gateAttack = 1.0f, .gateRelease = 100.0f, .gateHold = 50.0f,
            .compThreshold = -18.0f, .compRatio = 3.0f, .compAttack = 3.0f, .compRelease = 150.0f, .compKnee = 6.0f,
            .compLookahead = 5.0f, .compMakeupGain = 6.0f, .compAutoMakeup = true,
            .clearnessFreq = 350.0f, .clearnessGain = 0.0f, .clearnessQ = 1.5f,
            .shineFreq = 12000.0f, .shineGain = 0.0f, .shineQ = 0.7f,
            .delayTime = 250.0f, .delaySync = true, .delayFeedback = 30.0f, .delayMix = 25.0f,
            .delayLowCut = 200.0f, .delayHighCut = 16000.0f, .delayPingPong = false, .delayWidth = 50.0f,
            .revType = 2, .revPreDelay = 20.0f, .revDecay = 2.5f, .revSize = 60.0f, .revDamping = 40.0f,
            .revMix = 30.0f, .revLowCut = 200.0f, .revHighCut = 12000.0f, .revWidth = 70.0f
        };
    }

    Profile classifyProfile(const AnalysisResult& r) {
        // Heuristic classification based on spectral/temporal features
        float score[5] = {0};

        // Rap: high ZCR, high presence, low air, moderate dynamic range, low-mid energy
        score[0] = (r.zeroCrossingRate > 0.15f ? 2.0f : 0.0f) +
                   (r.presenceEnergy > -20.0f ? 2.0f : 0.0f) +
                   (r.airEnergy < -30.0f ? 1.0f : 0.0f) +
                   (r.dynamicRange > 12.0f && r.dynamicRange < 20.0f ? 1.5f : 0.0f) +
                   (r.lowMidEnergy > -25.0f ? 1.0f : 0.0f);

        // Pop: balanced, good presence, good air, moderate ZCR
        score[1] = (r.presenceEnergy > -22.0f ? 1.5f : 0.0f) +
                   (r.airEnergy > -28.0f ? 1.5f : 0.0f) +
                   (r.zeroCrossingRate > 0.08f && r.zeroCrossingRate < 0.2f ? 1.5f : 0.0f) +
                   (r.spectralCentroid > 2000.0f && r.spectralCentroid < 4000.0f ? 1.0f : 0.0f) +
                   (r.dynamicRange > 8.0f && r.dynamicRange < 15.0f ? 1.0f : 0.0f);

        // Ballad: low ZCR, high air, low dynamic range, high spectral centroid
        score[2] = (r.zeroCrossingRate < 0.1f ? 2.0f : 0.0f) +
                   (r.airEnergy > -25.0f ? 2.0f : 0.0f) +
                   (r.dynamicRange < 10.0f ? 1.5f : 0.0f) +
                   (r.spectralCentroid > 2500.0f ? 1.0f : 0.0f) +
                   (r.crestFactor < 12.0f ? 1.0f : 0.0f);

        // Spoken: very low air, low presence, low ZCR, high low-mid
        score[3] = (r.airEnergy < -35.0f ? 2.0f : 0.0f) +
                   (r.presenceEnergy < -25.0f ? 1.5f : 0.0f) +
                   (r.zeroCrossingRate < 0.08f ? 1.5f : 0.0f) +
                   (r.lowMidEnergy > -20.0f ? 1.5f : 0.0f) +
                   (r.spectralCentroid < 1500.0f ? 1.0f : 0.0f);

        // Default: fallback
        score[4] = 1.0f;

        int bestIdx = 0;
        for (int i = 1; i < 5; ++i) {
            if (score[i] > score[bestIdx]) bestIdx = i;
        }
        return static_cast<Profile>(bestIdx);
    }

    float computeConfidence(const AnalysisResult& r, Profile profile) {
        // Simplified confidence based on how well features match
        float baseConfidence = 0.6f;
        switch (profile) {
            case Profile::Rap:
                if (r.zeroCrossingRate > 0.15f && r.presenceEnergy > -20.0f) baseConfidence += 0.25f;
                break;
            case Profile::Pop:
                if (r.presenceEnergy > -22.0f && r.airEnergy > -28.0f) baseConfidence += 0.25f;
                break;
            case Profile::Ballad:
                if (r.zeroCrossingRate < 0.1f && r.airEnergy > -25.0f) baseConfidence += 0.25f;
                break;
            case Profile::Spoken:
                if (r.airEnergy < -35.0f && r.lowMidEnergy > -20.0f) baseConfidence += 0.25f;
                break;
            default:
                baseConfidence = 0.4f;
        }
        return std::clamp(baseConfidence, 0.0f, 1.0f);
    }

    float computeSpectralCentroid() {
        // Simplified: weighted average of band energies
        const int numBands = 8;
        float bandFreqs[numBands] = {100, 250, 500, 1000, 2000, 4000, 8000, 16000};
        float bandEnergies[numBands] = {0};

        for (float s : mAnalysisBuffer) {
            // Very rough band detection using zero-crossing intervals
            // In reality, you'd use FFT. This is a placeholder.
        }

        // Placeholder: return estimate based on zero-crossing rate
        float zcr = computeZCR();
        return 500.0f + zcr * 8000.0f; // Rough mapping
    }

    float computeSpectralFlatness() {
        // Placeholder
        return 0.5f;
    }

    float computeZCR() {
        if (mAnalysisBuffer.size() < 2) return 0.0f;
        int crossings = 0;
        for (size_t i = 1; i < mAnalysisBuffer.size(); ++i) {
            if ((mAnalysisBuffer[i] >= 0.0f) != (mAnalysisBuffer[i-1] >= 0.0f)) {
                crossings++;
            }
        }
        return static_cast<float>(crossings) / mAnalysisBuffer.size();
    }

    float computeBandEnergy(float lowFreq, float highFreq) {
        // Placeholder: simplified band energy using filtered RMS
        // Real implementation would use FFT or filter bank
        float sumSq = 0.0f;
        int count = 0;
        for (float s : mAnalysisBuffer) {
            sumSq += s * s;
            count++;
        }
        float rms = count > 0 ? std::sqrt(sumSq / count) : 0.0f;
        return rms > 0.0f ? 20.0f * std::log10(rms) : -60.0f;
    }

    float mSampleRate = 48000.0f;
    int mMaxBlockSize = 1024;
    std::vector<float> mAnalysisBuffer;
    bool mIsAnalyzing = false;
    int mAnalysisPos = 0;
    AnalysisResult mLastResult;
    PresetParams mPresets[static_cast<int>(Profile::Count)];
};

} // namespace DSP
} // namespace YCL