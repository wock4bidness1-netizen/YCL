#pragma once
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "public.sdk/source/vst/vstparameters.h"
#include "YCLParameters.h"
#include "YCLProcessor.h"

namespace YCL {

class YCLController : public Steinberg::Vst::EditControllerEx1 {
public:
    YCLController();
    ~YCLController() override;

    // EditController
    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) override;
    Steinberg::tresult PLUGIN_API terminate() override;
    Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream* state) override;
    Steinberg::IPlugView* PLUGIN_API createView(const char* name) override;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) override;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) override;

    // Parameter handling
    Steinberg::tresult PLUGIN_API setParamNormalized(Steinberg::Vst::ParamID tag, Steinberg::Vst::ParamValue value) override;
    Steinberg::tresult PLUGIN_API getParamStringByValue(Steinberg::Vst::ParamID tag, Steinberg::Vst::ParamValue valueNormalized, Steinberg::Vst::String128 string) override;
    Steinberg::tresult PLUGIN_API getParamValueByString(Steinberg::Vst::ParamID tag, Steinberg::Vst::TChar* string, Steinberg::Vst::ParamValue& valueNormalized) override;

    // Component handler (for processor communication)
    Steinberg::tresult PLUGIN_API setComponentHandler(Steinberg::Vst::IComponentHandler* handler) override;

    // VST3 Factory
    static Steinberg::FUnknown* createInstance(void* /*context*/) {
        return (Steinberg::Vst::IEditController*)new YCLController();
    }

    // Static UID
    static const Steinberg::FUID uid;

private:
    // Parameter objects for VST3
    Steinberg::Vst::Parameter* mParams[ParamID::kNumParams] = {nullptr};

    // Processor reference (via component handler)
    YCLProcessor* mProcessor = nullptr;

    // Helper to create parameters
    void createParameters();
    Steinberg::Vst::Parameter* createRangeParameter(Steinberg::Vst::ParamID tag, const char* title, const char* units,
                                                      double minPlain, double maxPlain, double defaultPlain,
                                                      int32 stepCount = 0, int32 flags = 0);
    Steinberg::Vst::Parameter* createSwitchParameter(Steinberg::Vst::ParamID tag, const char* title, bool defaultOn);
    Steinberg::Vst::Parameter* createListParameter(Steinberg::Vst::ParamID tag, const char* title,
                                                   const std::vector<std::pair<int, const char*>>& items, int defaultIndex);

    // Sync tempo to delay
    void updateDelayTempo();
};

} // namespace YCL