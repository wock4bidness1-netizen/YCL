#include "YCLProcessor.h"
#include "YCLController.h"
#include "YCLUIDescription.h"
#include "ui/YCLView.h"
#include "public.sdk/source/main/pluginfactoryvst3.h"
#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ipluginbase.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

// ---- Plugin Factory ----
BEGIN_FACTORY_DEF("YCL Audio",
                  "https://ycl-audio.example.com",
                  "support@ycl-audio.example.com",
                  PFactoryInfo::kClassesDiscardable | PFactoryInfo::kClassesLoadOnDemand)

// Processor
DEF_CLASS2(INLINE_UID_FROM_FUID(YCL::YCLProcessor::uid),
           PClassInfo::kManyInstances,
           kVstAudioEffectClass,
           "YCL",
           Vst::kFx | Vst::kDynamics | Vst::kEQ | Vst::kDelay | Vst::kReverb,
           "1.0.0",
           "VST 3",
           YCL::YCLProcessor::createInstance)

// Controller
DEF_CLASS2(INLINE_UID_FROM_FUID(YCL::YCLController::uid),
           PClassInfo::kManyInstances,
           kVstComponentControllerClass,
           "YCL Controller",
           0,
           "1.0.0",
           "VST 3",
           YCL::YCLController::createInstance)

// View
DEF_CLASS2(INLINE_UID_FROM_FUID(YCL::UI::YCLUIDescription::uid),
           PClassInfo::kManyInstances,
           kVstViewClass,
           "YCL View",
           0,
           "1.0.0",
           "VST 3",
           [] (void*) -> FUnknown* { return new YCL::UI::YCLUIDescription(); })

END_FACTORY

// ---- Module Entry/Exit ----
bool InitModule() {
    // Initialize VSTGUI
    VSTGUI::init();
    return true;
}

bool DeinitModule() {
    VSTGUI::exit();
    return true;
}