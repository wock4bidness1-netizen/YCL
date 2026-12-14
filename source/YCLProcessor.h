#pragma once
#include "public.sdk/source/vst/vstaudioprocessor.h"
#include "YCLParameters.h"
#include "dsp/Gate.h"
#include "dsp/Compressor.h"
#include "dsp/EQ.h"
#include "dsp/Delay.h"
#include "dsp/Reverb.h"
#include "dsp/AutoMixAI.h"
#include "dsp/Meters.h"

namespace YCL {

class YCLProcessor : public Steinberg::Vst::AudioProcessor {
public:
    YCLProcessor();
    ~YCLProcessor() override;

    // AudioProcessor
    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) override;
    Steinberg::tresult PLUGIN_API terminate() override;
    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) override;
    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup& setup) override;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) override;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) override;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) override;

    // Parameter access
    void setParamNormalized(Steinberg::Vst::ParamID tag, Steinberg::Vst::ParamValue value);
    Steinberg::Vst::ParamValue getParamNormalized(Steinberg::Vst::ParamID tag) const;

    // Auto-Mix AI
    void triggerAutoMixAnalysis();
    AutoMixAI::AnalysisResult getLastAnalysis() const;
    const AutoMixAI::PresetParams& getPresetParams(int index) const;
    void applyPreset(int index, float intensity);

    // Meters
    Meters::MeterData getMeterData() const;

    // Latency (for lookahead compressor)
    int getLatencySamples() const;

    // VST3 Factory
    static Steinberg::FUnknown* createInstance(void* /*context*/) {
        return (Steinberg::Vst::IAudioProcessor*)new YCLProcessor();
    }

    // Static UID
    static const Steinberg::FUID uid;

private:
    // Parameter storage (normalized 0..1)
    std::array<Steinberg::Vst::ParamValue, ParamID::kNumParams> mParams;

    // DSP Chain
    DSP::Gate mGate;
    DSP::Compressor mCompressor;
    DSP::EQ mEQ;
    DSP::Delay mDelay;
    DSP::Reverb mReverb;
    DSP::AutoMixAI mAutoMix;
    DSP::Meters mMeters;

    // Processing state
    Steinberg::Vst::ProcessSetup mProcessSetup;
    bool mBypass = false;
    float mInputGain = 1.0f;
    float mOutputGain = 1.0f;

    // Temp buffers for in-place processing
    std::vector<float> mTempL;
    std::vector<float> mTempR;

    // Helpers
    void updateDSPParams();
    float normalizedToPlain(Steinberg::Vst::ParamID tag, Steinberg::Vst::ParamValue norm) const;
    Steinberg::Vst::ParamValue plainToNormalized(Steinberg::Vst::ParamID tag, float plain) const;
    void applyGain(float* inOutL, float* inOutR, int numSamples, float gain);
};

} // namespace YCL