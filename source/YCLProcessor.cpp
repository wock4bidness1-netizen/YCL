#include "YCLProcessor.h"
#include "YCLVersion.h"
#include <cmath>
#include <algorithm>

namespace YCL {

// ---- Static UID ----
const Steinberg::FUID YCLProcessor::uid(0x59434C00, 0x506C7567, 0x696E4473, 0x70417564); // "YCLPlugInDspAudio"

// ---- Constructor ----
YCLProcessor::YCLProcessor() {
    // Initialize parameters to defaults
    for (int i = 0; i < ParamID::kNumParams; ++i) {
        mParams[i] = ParamID::kParamDefaults[i];
    }
    mBypass = false;
    mInputGain = 1.0f;
    mOutputGain = 1.0f;
}

// ---- Destructor ----
YCLProcessor::~YCLProcessor() = default;

// ---- initialize ----
Steinberg::tresult PLUGIN_API YCLProcessor::initialize(Steinberg::FUnknown* context) {
    Steinberg::tresult result = Steinberg::Vst::AudioProcessor::initialize(context);
    if (result != Steinberg::kResultOk) return result;

    // Audio I/O: stereo in, stereo out
    addAudioInput(Steinberg::Vst::kStereo, "Stereo In");
    addAudioOutput(Steinberg::Vst::kStereo, "Stereo Out");

    return Steinberg::kResultOk;
}

// ---- terminate ----
Steinberg::tresult PLUGIN_API YCLProcessor::terminate() {
    return Steinberg::Vst::AudioProcessor::terminate();
}

// ---- setActive ----
Steinberg::tresult PLUGIN_API YCLProcessor::setActive(Steinberg::TBool state) {
    if (state) {
        // Allocate temp buffers
        int maxBlockSize = mProcessSetup.maxSamplesPerBlock;
        mTempL.resize(maxBlockSize);
        mTempR.resize(maxBlockSize);

        // Prepare DSP
        double sr = mProcessSetup.sampleRate;
        mGate.prepare(sr, maxBlockSize);
        mCompressor.prepare(sr, maxBlockSize);
        mEQ.prepare(sr, maxBlockSize);
        mDelay.prepare(sr, maxBlockSize);
        mReverb.prepare(sr, maxBlockSize);
        mAutoMix.prepare(sr, maxBlockSize);
        mMeters.prepare(sr, maxBlockSize);

        // Apply current params
        updateDSPParams();
    } else {
        mTempL.clear();
        mTempR.clear();
    }
    return Steinberg::Vst::AudioProcessor::setActive(state);
}

// ---- setupProcessing ----
Steinberg::tresult PLUGIN_API YCLProcessor::setupProcessing(Steinberg::Vst::ProcessSetup& setup) {
    mProcessSetup = setup;
    if (isActive()) {
        // Re-prepare with new sample rate / block size
        setActive(false);
        setActive(true);
    }
    return Steinberg::kResultOk;
}

// ---- process ----
Steinberg::tresult PLUGIN_API YCLProcessor::process(Steinberg::Vst::ProcessData& data) {
    if (data.numInputs == 0 || data.numOutputs == 0) return Steinberg::kResultOk;

    Steinberg::Vst::AudioBusBuffers* inBus = data.inputs;
    Steinberg::Vst::AudioBusBuffers* outBus = data.outputs;

    if (inBus->numChannels < 2 || outBus->numChannels < 2) return Steinberg::kResultOk;

    int32 numSamples = data.numSamples;
    float* inL = inBus->channelBuffers32[0];
    float* inR = inBus->channelBuffers32[1];
    float* outL = outBus->channelBuffers32[0];
    float* outR = outBus->channelBuffers32[1];

    // Copy input to temp (in-place processing)
    std::copy(inL, inL + numSamples, mTempL.begin());
    std::copy(inR, inR + numSamples, mTempR.begin());

    // Input meters (pre-processing)
    mMeters.processInput(mTempL.data(), mTempR.data(), numSamples);

    // Bypass check
    if (!mBypass) {
        // Apply input gain
        applyGain(mTempL.data(), mTempR.data(), numSamples, mInputGain);

        // Signal chain: Gate → Compressor → EQ → Delay → Reverb
        mGate.process(mTempL.data(), mTempR.data(), numSamples);
        mCompressor.process(mTempL.data(), mTempR.data(), numSamples);
        mEQ.process(mTempL.data(), mTempR.data(), numSamples);
        mDelay.process(mTempL.data(), mTempR.data(), numSamples);
        mReverb.process(mTempL.data(), mTempR.data(), numSamples);

        // Apply output gain
        applyGain(mTempL.data(), mTempR.data(), numSamples, mOutputGain);
    }

    // Copy to output
    std::copy(mTempL.begin(), mTempL.begin() + numSamples, outL);
    std::copy(mTempR.begin(), mTempR.begin() + numSamples, outR);

    // Output meters (post-processing)
    mMeters.processOutput(outL, outR, numSamples);

    // Gain reduction meter (from compressor)
    mMeters.setGainReduction(mCompressor.getGainReductionDb());

    // Auto-Mix analysis feed (if analyzing)
    if (mAutoMix.isAnalyzing()) {
        mAutoMix.feedAnalysis(inL, inR, numSamples);
    }

    return Steinberg::kResultOk;
}

// ---- setState ----
Steinberg::tresult PLUGIN_API YCLProcessor::setState(Steinberg::IBStream* state) {
    if (!state) return Steinberg::kResultFalse;

    // Read parameter count
    int32 paramCount = 0;
    if (state->read(&paramCount, sizeof(paramCount)) != sizeof(paramCount)) return Steinberg::kResultFalse;

    int count = std::min(paramCount, ParamID::kNumParams);
    for (int i = 0; i < count; ++i) {
        Steinberg::Vst::ParamValue value = 0;
        if (state->read(&value, sizeof(value)) != sizeof(value)) return Steinberg::kResultFalse;
        mParams[i] = value;
    }

    // Read bypass
    Steinberg::TBool bypass = false;
    state->read(&bypass, sizeof(bypass));
    mBypass = bypass;

    updateDSPParams();
    return Steinberg::kResultOk;
}

// ---- getState ----
Steinberg::tresult PLUGIN_API YCLProcessor::getState(Steinberg::IBStream* state) {
    if (!state) return Steinberg::kResultFalse;

    int32 paramCount = ParamID::kNumParams;
    state->write(&paramCount, sizeof(paramCount));

    for (int i = 0; i < ParamID::kNumParams; ++i) {
        state->write(&mParams[i], sizeof(mParams[i]));
    }

    Steinberg::TBool bypass = mBypass;
    state->write(&bypass, sizeof(bypass));

    return Steinberg::kResultOk;
}

// ---- Parameter Access ----
void YCLProcessor::setParamNormalized(Steinberg::Vst::ParamID tag, Steinberg::Vst::ParamValue value) {
    if (tag >= 0 && tag < ParamID::kNumParams) {
        mParams[tag] = std::clamp(value, 0.0, 1.0);

        // Update DSP params immediately for real-time response
        switch (tag) {
            case ParamID::kBypass:
                mBypass = value > 0.5;
                break;
            case ParamID::kInputGain:
                mInputGain = std::pow(10.0f, normalizedToPlain(tag, value) / 20.0f);
                break;
            case ParamID::kOutputGain:
                mOutputGain = std::pow(10.0f, normalizedToPlain(tag, value) / 20.0f);
                break;
            case ParamID::kAutoMixAnalyze:
                if (value > 0.5 && !mAutoMix.isAnalyzing()) {
                    triggerAutoMixAnalysis();
                }
                break;
            default:
                updateDSPParams();
                break;
        }
    }
}

Steinberg::Vst::ParamValue YCLProcessor::getParamNormalized(Steinberg::Vst::ParamID tag) const {
    if (tag >= 0 && tag < ParamID::kNumParams) {
        return mParams[tag];
    }
    return 0.0;
}

// ---- Auto-Mix AI ----
void YCLProcessor::triggerAutoMixAnalysis() {
    mAutoMix.startAnalysis();
}

AutoMixAI::AnalysisResult YCLProcessor::getLastAnalysis() const {
    return mAutoMix.getLastResult();
}

const AutoMixAI::PresetParams& YCLProcessor::getPresetParams(int index) const {
    return mAutoMix.getPreset(index);
}

void YCLProcessor::applyPreset(int index, float intensity) {
    const auto& preset = mAutoMix.getPreset(index);
    // Apply with intensity blending (current * (1-intensity) + preset * intensity)
    // This is handled by the controller/UI layer
}

// ---- Meters ----
Meters::MeterData YCLProcessor::getMeterData() const {
    return mMeters.getMeterData();
}

// ---- Latency ----
int YCLProcessor::getLatencySamples() const {
    return mCompressor.getLatencySamples();
}

// ---- Helpers ----
void YCLProcessor::updateDSPParams() {
    // Gate
    DSP::Gate::Params gateParams;
    gateParams.threshold = normalizedToPlain(ParamID::kGateThreshold, mParams[ParamID::kGateThreshold]);
    gateParams.ratio = normalizedToPlain(ParamID::kGateRatio, mParams[ParamID::kGateRatio]);
    gateParams.attack = normalizedToPlain(ParamID::kGateAttack, mParams[ParamID::kGateAttack]);
    gateParams.release = normalizedToPlain(ParamID::kGateRelease, mParams[ParamID::kGateRelease]);
    gateParams.hold = normalizedToPlain(ParamID::kGateHold, mParams[ParamID::kGateHold]);
    mGate.setParams(gateParams);

    // Compressor
    DSP::Compressor::Params compParams;
    compParams.threshold = normalizedToPlain(ParamID::kCompThreshold, mParams[ParamID::kCompThreshold]);
    compParams.ratio = normalizedToPlain(ParamID::kCompRatio, mParams[ParamID::kCompRatio]);
    compParams.attack = normalizedToPlain(ParamID::kCompAttack, mParams[ParamID::kCompAttack]);
    compParams.release = normalizedToPlain(ParamID::kCompRelease, mParams[ParamID::kCompRelease]);
    compParams.knee = normalizedToPlain(ParamID::kCompKnee, mParams[ParamID::kCompKnee]);
    compParams.lookahead = normalizedToPlain(ParamID::kCompLookahead, mParams[ParamID::kCompLookahead]);
    compParams.makeupGain = normalizedToPlain(ParamID::kCompMakeupGain, mParams[ParamID::kCompMakeupGain]);
    compParams.autoMakeup = mParams[ParamID::kCompAutoMakeup] > 0.5;
    mCompressor.setParams(compParams);

    // EQ - Clearness (Band 0: Bell, cut low-mid)
    DSP::EQ::Band clearnessBand;
    clearnessBand.enabled = true;
    clearnessBand.type = DSP::EQ::Type::Bell;
    clearnessBand.freq = normalizedToPlain(ParamID::kClearnessFreq, mParams[ParamID::kClearnessFreq]);
    clearnessBand.gain = normalizedToPlain(ParamID::kClearnessGain, mParams[ParamID::kClearnessGain]);
    clearnessBand.q = normalizedToPlain(ParamID::kClearnessQ, mParams[ParamID::kClearnessQ]);
    mEQ.setBand(0, clearnessBand);

    // EQ - Shine (Band 1: High Shelf)
    DSP::EQ::Band shineBand;
    shineBand.enabled = true;
    shineBand.type = DSP::EQ::Type::HighShelf;
    shineBand.freq = normalizedToPlain(ParamID::kShineFreq, mParams[ParamID::kShineFreq]);
    shineBand.gain = normalizedToPlain(ParamID::kShineGain, mParams[ParamID::kShineGain]);
    shineBand.q = normalizedToPlain(ParamID::kShineQ, mParams[ParamID::kShineQ]);
    mEQ.setBand(1, shineBand);

    // Delay
    DSP::Delay::Params delayParams;
    delayParams.time = normalizedToPlain(ParamID::kDelayTime, mParams[ParamID::kDelayTime]);
    delayParams.sync = mParams[ParamID::kDelaySync] > 0.5;
    // Map 0..1 to note values: 1/4, 1/8, 1/16, 1/32, 1/2, 1, 2
    float syncVal = mParams[ParamID::kDelaySync] > 0.5 ? 1.0f : 0.0f; // simplified
    delayParams.feedback = normalizedToPlain(ParamID::kDelayFeedback, mParams[ParamID::kDelayFeedback]);
    delayParams.mix = normalizedToPlain(ParamID::kDelayMix, mParams[ParamID::kDelayMix]);
    delayParams.lowCut = normalizedToPlain(ParamID::kDelayLowCut, mParams[ParamID::kDelayLowCut]);
    delayParams.highCut = normalizedToPlain(ParamID::kDelayHighCut, mParams[ParamID::kDelayHighCut]);
    delayParams.pingPong = mParams[ParamID::kDelayPingPong] > 0.5;
    delayParams.width = normalizedToPlain(ParamID::kDelayWidth, mParams[ParamID::kDelayWidth]);
    mDelay.setParams(delayParams);

    // Reverb
    DSP::Reverb::Params revParams;
    revParams.type = static_cast<DSP::Reverb::Type>(static_cast<int>(mParams[ParamID::kRevType] * 3.999f));
    revParams.preDelay = normalizedToPlain(ParamID::kRevPreDelay, mParams[ParamID::kRevPreDelay]);
    revParams.decay = normalizedToPlain(ParamID::kRevDecay, mParams[ParamID::kRevDecay]);
    revParams.size = normalizedToPlain(ParamID::kRevSize, mParams[ParamID::kRevSize]);
    revParams.damping = normalizedToPlain(ParamID::kRevDamping, mParams[ParamID::kRevDamping]);
    revParams.mix = normalizedToPlain(ParamID::kRevMix, mParams[ParamID::kRevMix]);
    revParams.lowCut = normalizedToPlain(ParamID::kRevLowCut, mParams[ParamID::kRevLowCut]);
    revParams.highCut = normalizedToPlain(ParamID::kRevHighCut, mParams[ParamID::kRevHighCut]);
    revParams.width = normalizedToPlain(ParamID::kRevWidth, mParams[ParamID::kRevWidth]);
    mReverb.setParams(revParams);

    // Tempo for delay sync (from host via controller)
    // mDelay.setTempo(mTempo); // Set by controller
}

float YCLProcessor::normalizedToPlain(Steinberg::Vst::ParamID tag, Steinberg::Vst::ParamValue norm) const {
    const auto& range = ParamID::kParamRanges[tag];
    return static_cast<float>(range.min + norm * (range.max - range.min));
}

Steinberg::Vst::ParamValue YCLProcessor::plainToNormalized(Steinberg::Vst::ParamID tag, float plain) const {
    const auto& range = ParamID::kParamRanges[tag];
    float denom = range.max - range.min;
    return denom > 0.0f ? (plain - range.min) / denom : 0.0;
}

void YCLProcessor::applyGain(float* inOutL, float* inOutR, int numSamples, float gain) {
    for (int i = 0; i < numSamples; ++i) {
        inOutL[i] *= gain;
        inOutR[i] *= gain;
    }
}

} // namespace YCL