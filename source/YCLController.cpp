#include "YCLController.h"
#include "YCLProcessor.h"
#include "YCLUIDescription.h"
#include <cmath>
#include <vector>

namespace YCL {

// ---- Static UID ----
const Steinberg::FUID YCLController::uid(0x59434C00, 0x436F6E74, 0x726F6C6C, 0x65724473); // "YCLControllerDs"

// ---- Constructor ----
YCLController::YCLController() = default;

// ---- Destructor ----
YCLController::~YCLController() {
    for (auto* p : mParams) {
        if (p) p->release();
    }
}

// ---- initialize ----
Steinberg::tresult PLUGIN_API YCLController::initialize(Steinberg::FUnknown* context) {
    Steinberg::tresult result = Steinberg::Vst::EditControllerEx1::initialize(context);
    if (result != Steinberg::kResultOk) return result;

    createParameters();
    return Steinberg::kResultOk;
}

// ---- terminate ----
Steinberg::tresult PLUGIN_API YCLController::terminate() {
    return Steinberg::Vst::EditControllerEx1::terminate();
}

// ---- createParameters ----
void YCLController::createParameters() {
    // Global
    mParams[ParamID::kBypass] = createSwitchParameter(ParamID::kBypass, "Bypass", false);
    mParams[ParamID::kInputGain] = createRangeParameter(ParamID::kInputGain, "Input Gain", "dB", -24, 24, 0);
    mParams[ParamID::kOutputGain] = createRangeParameter(ParamID::kOutputGain, "Output Gain", "dB", -24, 24, 0);

    // Gate
    mParams[ParamID::kGateThreshold] = createRangeParameter(ParamID::kGateThreshold, "Gate Threshold", "dB", -60, 0, -40);
    mParams[ParamID::kGateRatio] = createRangeParameter(ParamID::kGateRatio, "Gate Ratio", "ratio", 1, 20, 4);
    mParams[ParamID::kGateAttack] = createRangeParameter(ParamID::kGateAttack, "Gate Attack", "ms", 0.01, 100, 1);
    mParams[ParamID::kGateRelease] = createRangeParameter(ParamID::kGateRelease, "Gate Release", "ms", 1, 2000, 100);
    mParams[ParamID::kGateHold] = createRangeParameter(ParamID::kGateHold, "Gate Hold", "ms", 0.1, 500, 50);

    // Compressor
    mParams[ParamID::kCompThreshold] = createRangeParameter(ParamID::kCompThreshold, "Comp Threshold", "dB", -40, 0, -18);
    mParams[ParamID::kCompRatio] = createRangeParameter(ParamID::kCompRatio, "Comp Ratio", "ratio", 1, 20, 3);
    mParams[ParamID::kCompAttack] = createRangeParameter(ParamID::kCompAttack, "Comp Attack", "ms", 0.01, 100, 3);
    mParams[ParamID::kCompRelease] = createRangeParameter(ParamID::kCompRelease, "Comp Release", "ms", 1, 3000, 150);
    mParams[ParamID::kCompKnee] = createRangeParameter(ParamID::kCompKnee, "Comp Knee", "dB", 0, 24, 6);
    mParams[ParamID::kCompLookahead] = createRangeParameter(ParamID::kCompLookahead, "Comp Lookahead", "ms", 0, 10, 5);
    mParams[ParamID::kCompMakeupGain] = createRangeParameter(ParamID::kCompMakeupGain, "Comp Makeup Gain", "dB", 0, 24, 6);
    mParams[ParamID::kCompAutoMakeup] = createSwitchParameter(ParamID::kCompAutoMakeup, "Comp Auto Makeup", true);

    // EQ - Clearness
    mParams[ParamID::kClearnessFreq] = createRangeParameter(ParamID::kClearnessFreq, "Clearness Freq", "Hz", 100, 1000, 350);
    mParams[ParamID::kClearnessGain] = createRangeParameter(ParamID::kClearnessGain, "Clearness Gain", "dB", -12, 12, 0);
    mParams[ParamID::kClearnessQ] = createRangeParameter(ParamID::kClearnessQ, "Clearness Q", "", 0.1, 10, 1.5);

    // EQ - Shine
    mParams[ParamID::kShineFreq] = createRangeParameter(ParamID::kShineFreq, "Shine Freq", "Hz", 2000, 20000, 12000);
    mParams[ParamID::kShineGain] = createRangeParameter(ParamID::kShineGain, "Shine Gain", "dB", -12, 12, 0);
    mParams[ParamID::kShineQ] = createRangeParameter(ParamID::kShineQ, "Shine Q", "", 0.1, 2, 0.7);

    // Delay
    mParams[ParamID::kDelayTime] = createRangeParameter(ParamID::kDelayTime, "Delay Time", "ms", 1, 3000, 250);
    mParams[ParamID::kDelaySync] = createSwitchParameter(ParamID::kDelaySync, "Delay Sync", true);
    mParams[ParamID::kDelayFeedback] = createRangeParameter(ParamID::kDelayFeedback, "Delay Feedback", "%", 0, 100, 30);
    mParams[ParamID::kDelayMix] = createRangeParameter(ParamID::kDelayMix, "Delay Mix", "%", 0, 100, 25);
    mParams[ParamID::kDelayLowCut] = createRangeParameter(ParamID::kDelayLowCut, "Delay LowCut", "Hz", 20, 500, 200);
    mParams[ParamID::kDelayHighCut] = createRangeParameter(ParamID::kDelayHighCut, "Delay HighCut", "Hz", 2000, 20000, 16000);
    mParams[ParamID::kDelayPingPong] = createSwitchParameter(ParamID::kDelayPingPong, "Delay PingPong", false);
    mParams[ParamID::kDelayWidth] = createRangeParameter(ParamID::kDelayWidth, "Delay Width", "%", 0, 100, 50);

    // Reverb
    std::vector<std::pair<int, const char*>> revTypes = {
        {0, "Room"}, {1, "Hall"}, {2, "Plate"}, {3, "Chamber"}
    };
    mParams[ParamID::kRevType] = createListParameter(ParamID::kRevType, "Reverb Type", revTypes, 2);
    mParams[ParamID::kRevPreDelay] = createRangeParameter(ParamID::kRevPreDelay, "Rev PreDelay", "ms", 0, 200, 20);
    mParams[ParamID::kRevDecay] = createRangeParameter(ParamID::kRevDecay, "Rev Decay", "s", 0.1, 10, 2.5);
    mParams[ParamID::kRevSize] = createRangeParameter(ParamID::kRevSize, "Rev Size", "%", 0, 100, 60);
    mParams[ParamID::kRevDamping] = createRangeParameter(ParamID::kRevDamping, "Rev Damping", "%", 0, 100, 40);
    mParams[ParamID::kRevMix] = createRangeParameter(ParamID::kRevMix, "Rev Mix", "%", 0, 100, 30);
    mParams[ParamID::kRevLowCut] = createRangeParameter(ParamID::kRevLowCut, "Rev LowCut", "Hz", 20, 500, 200);
    mParams[ParamID::kRevHighCut] = createRangeParameter(ParamID::kRevHighCut, "Rev HighCut", "Hz", 2000, 20000, 12000);
    mParams[ParamID::kRevWidth] = createRangeParameter(ParamID::kRevWidth, "Rev Width", "%", 0, 100, 70);

    // Auto-Mix AI
    mParams[ParamID::kAutoMixEnable] = createSwitchParameter(ParamID::kAutoMixEnable, "AutoMix Enable", true);
    mParams[ParamID::kAutoMixAnalyze] = createSwitchParameter(ParamID::kAutoMixAnalyze, "AutoMix Analyze", false);
    std::vector<std::pair<int, const char*>> profiles = {
        {0, "Rap"}, {1, "Pop"}, {2, "Ballad"}, {3, "Spoken"}, {4, "Default"}
    };
    mParams[ParamID::kAutoMixProfile] = createListParameter(ParamID::kAutoMixProfile, "AutoMix Profile", profiles, 0);
    mParams[ParamID::kAutoMixIntensity] = createRangeParameter(ParamID::kAutoMixIntensity, "AutoMix Intensity", "%", 0, 100, 70);

    // Meters (read-only)
    mParams[ParamID::kMeterInputL] = createRangeParameter(ParamID::kMeterInputL, "Input L", "dB", -60, 6, -60, 0, Steinberg::Vst::ParameterInfo::kCanRename | Steinberg::Vst::ParameterInfo::kIsReadOnly);
    mParams[ParamID::kMeterInputR] = createRangeParameter(ParamID::kMeterInputR, "Input R", "dB", -60, 6, -60, 0, Steinberg::Vst::ParameterInfo::kCanRename | Steinberg::Vst::ParameterInfo::kIsReadOnly);
    mParams[ParamID::kMeterOutputL] = createRangeParameter(ParamID::kMeterOutputL, "Output L", "dB", -60, 6, -60, 0, Steinberg::Vst::ParameterInfo::kCanRename | Steinberg::Vst::ParameterInfo::kIsReadOnly);
    mParams[ParamID::kMeterOutputR] = createRangeParameter(ParamID::kMeterOutputR, "Output R", "dB", -60, 6, -60, 0, Steinberg::Vst::ParameterInfo::kCanRename | Steinberg::Vst::ParameterInfo::kIsReadOnly);
    mParams[ParamID::kMeterGainReduction] = createRangeParameter(ParamID::kMeterGainReduction, "Gain Reduction", "dB", -40, 0, 0, 0, Steinberg::Vst::ParameterInfo::kCanRename | Steinberg::Vst::ParameterInfo::kIsReadOnly);
    mParams[ParamID::kMeterLUFS] = createRangeParameter(ParamID::kMeterLUFS, "LUFS", "LUFS", -60, 0, -60, 0, Steinberg::Vst::ParameterInfo::kCanRename | Steinberg::Vst::ParameterInfo::kIsReadOnly);
    mParams[ParamID::kMeterSpectrum] = createRangeParameter(ParamID::kMeterSpectrum, "Spectrum", "", 0, 1, 0, 0, Steinberg::Vst::ParameterInfo::kCanRename | Steinberg::Vst::ParameterInfo::kIsReadOnly);

    // Preset Management
    mParams[ParamID::kPresetLoad] = createSwitchParameter(ParamID::kPresetLoad, "Load Preset", false);
    mParams[ParamID::kPresetSave] = createSwitchParameter(ParamID::kPresetSave, "Save Preset", false);
    std::vector<std::pair<int, const char*>> presetItems = {
        {0, "Rap Vocal"}, {1, "Pop Vocal"}, {2, "Ballad"}, {3, "Spoken Word"}, {4, "Default"}
    };
    mParams[ParamID::kPresetIndex] = createListParameter(ParamID::kPresetIndex, "Preset", presetItems, 0);

    // Register all parameters
    for (int i = 0; i < ParamID::kNumParams; ++i) {
        if (mParams[i]) {
            parameters.addParameter(mParams[i]);
        }
    }
}

// ---- createRangeParameter ----
Steinberg::Vst::Parameter* YCLController::createRangeParameter(Steinberg::Vst::ParamID tag, const char* title, const char* units,
                                                                 double minPlain, double maxPlain, double defaultPlain,
                                                                 int32 stepCount, int32 flags) {
    Steinberg::Vst::RangeParameter* param = new Steinberg::Vst::RangeParameter(
        title,
        tag,
        ParamID::kParamNames[tag],
        units,
        minPlain,
        maxPlain,
        defaultPlain,
        stepCount,
        flags
    );
    param->setPrecision(2);
    return param;
}

// ---- createSwitchParameter ----
Steinberg::Vst::Parameter* YCLController::createSwitchParameter(Steinberg::Vst::ParamID tag, const char* title, bool defaultOn) {
    Steinberg::Vst::RangeParameter* param = new Steinberg::Vst::RangeParameter(
        title,
        tag,
        ParamID::kParamNames[tag],
        "",
        0, 1,
        defaultOn ? 1.0 : 0.0,
        1,
        0
    );
    param->setPrecision(0);
    return param;
}

// ---- createListParameter ----
Steinberg::Vst::Parameter* YCLController::createListParameter(Steinberg::Vst::ParamID tag, const char* title,
                                                              const std::vector<std::pair<int, const char*>>& items, int defaultIndex) {
    auto* param = new Steinberg::Vst::ListParameter(title, tag, ParamID::kParamNames[tag]);
    for (const auto& item : items) {
        param->appendString(item.second);
    }
    param->setNormalized(static_cast<double>(defaultIndex) / (items.size() - 1));
    return param;
}

// ---- setComponentState ----
Steinberg::tresult PLUGIN_API YCLController::setComponentState(Steinberg::IBStream* state) {
    if (!state) return Steinberg::kResultFalse;

    // Read processor state
    int32 paramCount = 0;
    if (state->read(&paramCount, sizeof(paramCount)) != sizeof(paramCount)) return Steinberg::kResultFalse;

    int count = std::min(paramCount, ParamID::kNumParams);
    for (int i = 0; i < count; ++i) {
        Steinberg::Vst::ParamValue value = 0;
        if (state->read(&value, sizeof(value)) != sizeof(value)) return Steinberg::kResultFalse;
        if (mParams[i]) {
            mParams[i]->setNormalized(value);
        }
    }

    Steinberg::TBool bypass = false;
    state->read(&bypass, sizeof(bypass));
    if (mParams[ParamID::kBypass]) {
        mParams[ParamID::kBypass]->setNormalized(bypass ? 1.0 : 0.0);
    }

    return Steinberg::kResultOk;
}

// ---- createView ----
Steinberg::IPlugView* PLUGIN_API YCLController::createView(const char* name) {
    if (name && std::strcmp(name, "editor") == 0) {
        auto* view = new Steinberg::Vst::VSTGUI::VST3Editor(this, "YCL", "YCL.uidesc");
        return view;
    }
    return nullptr;
}

// ---- setState ----
Steinberg::tresult PLUGIN_API YCLController::setState(Steinberg::IBStream* state) {
    return setComponentState(state);
}

// ---- getState ----
Steinberg::tresult PLUGIN_API YCLController::getState(Steinberg::IBStream* state) {
    if (!state) return Steinberg::kResultFalse;

    int32 paramCount = ParamID::kNumParams;
    state->write(&paramCount, sizeof(paramCount));

    for (int i = 0; i < ParamID::kNumParams; ++i) {
        Steinberg::Vst::ParamValue value = mParams[i] ? mParams[i]->getNormalized() : 0.0;
        state->write(&value, sizeof(value));
    }

    Steinberg::TBool bypass = mParams[ParamID::kBypass] ? (mParams[ParamID::kBypass]->getNormalized() > 0.5) : false;
    state->write(&bypass, sizeof(bypass));

    return Steinberg::kResultOk;
}

// ---- setParamNormalized ----
Steinberg::tresult PLUGIN_API YCLController::setParamNormalized(Steinberg::Vst::ParamID tag, Steinberg::Vst::ParamValue value) {
    if (tag >= 0 && tag < ParamID::kNumParams && mParams[tag]) {
        mParams[tag]->setNormalized(value);

        // Handle special parameters
        if (tag == ParamID::kAutoMixAnalyze && value > 0.5) {
            // Trigger analysis via component handler
            if (mProcessor) {
                mProcessor->triggerAutoMixAnalysis();
            }
        } else if (tag == ParamID::kPresetLoad && value > 0.5) {
            // Load preset
            int presetIdx = static_cast<int>(mParams[ParamID::kPresetIndex]->getNormalized() * 4.999f);
            float intensity = static_cast<float>(mParams[ParamID::kAutoMixIntensity]->getNormalized());
            if (mProcessor) {
                mProcessor->applyPreset(presetIdx, intensity);
            }
        }
        return Steinberg::kResultOk;
    }
    return Steinberg::kResultFalse;
}

// ---- getParamStringByValue ----
Steinberg::tresult PLUGIN_API YCLController::getParamStringByValue(Steinberg::Vst::ParamID tag, Steinberg::Vst::ParamValue valueNormalized, Steinberg::Vst::String128 string) {
    if (tag >= 0 && tag < ParamID::kNumParams) {
        const auto& range = ParamID::kParamRanges[tag];
        double plain = range.min + valueNormalized * (range.max - range.min);

        if (tag == ParamID::kCompRatio || tag == ParamID::kGateRatio) {
            snprintf(string, 128, "%.1f:1", plain);
        } else if (tag == ParamID::kDelaySync || tag == ParamID::kCompAutoMakeup || tag == ParamID::kAutoMixEnable || tag == ParamID::kAutoMixAnalyze || tag == ParamID::kDelayPingPong || tag == ParamID::kBypass) {
            snprintf(string, 128, "%s", plain > 0.5 ? "On" : "Off");
        } else if (tag == ParamID::kRevType) {
            const char* types[] = {"Room", "Hall", "Plate", "Chamber"};
            int idx = std::clamp(static_cast<int>(valueNormalized * 3.999f), 0, 3);
            snprintf(string, 128, "%s", types[idx]);
        } else if (tag == ParamID::kAutoMixProfile || tag == ParamID::kPresetIndex) {
            const char* profiles[] = {"Rap", "Pop", "Ballad", "Spoken", "Default"};
            int idx = std::clamp(static_cast<int>(valueNormalized * 4.999f), 0, 4);
            snprintf(string, 128, "%s", profiles[idx]);
        } else if (tag == ParamID::kMeterGainReduction) {
            snprintf(string, 128, "%.1f", -plain); // Show positive for reduction
        } else {
            const char* unit = ParamID::kParamUnits[tag];
            if (unit && unit[0]) {
                snprintf(string, 128, "%.1f %s", plain, unit);
            } else {
                snprintf(string, 128, "%.1f", plain);
            }
        }
        return Steinberg::kResultOk;
    }
    return Steinberg::kResultFalse;
}

// ---- getParamValueByString ----
Steinberg::tresult PLUGIN_API YCLController::getParamValueByString(Steinberg::Vst::ParamID tag, Steinberg::Vst::TChar* string, Steinberg::Vst::ParamValue& valueNormalized) {
    // Simplified: not implementing string parsing for now
    return Steinberg::kResultFalse;
}

// ---- setComponentHandler ----
Steinberg::tresult PLUGIN_API YCLController::setComponentHandler(Steinberg::Vst::IComponentHandler* handler) {
    Steinberg::tresult result = Steinberg::Vst::EditControllerEx1::setComponentHandler(handler);
    if (result == Steinberg::kResultOk) {
        // Get processor reference for direct communication
        Steinberg::FUnknown* unknown = nullptr;
        if (handler->getControllerInstance(Steinberg::Vst::IAudioProcessor::iid, unknown) == Steinberg::kResultOk && unknown) {
            unknown->queryInterface(Steinberg::Vst::IAudioProcessor::iid, (void**)&mProcessor);
            if (mProcessor) mProcessor->release(); // We don't own it
        }
    }
    return result;
}

// ---- updateDelayTempo ----
void YCLController::updateDelayTempo() {
    // Called from UI when tempo changes
    if (mProcessor) {
        // mProcessor->mDelay.setTempo(tempo); // Would need public accessor
    }
}

} // namespace YCL