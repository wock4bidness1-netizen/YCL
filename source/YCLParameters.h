#pragma once
#include <vst3sdk/pluginterfaces/vst/ivstparameter.h>

namespace YCL {
namespace ParamID {

// ---- Parameter Tags (for automation) ----
enum Tag : Steinberg::Vst::ParamID {
    // Global
    kBypass = 0,
    kInputGain,
    kOutputGain,

    // Gate
    kGateThreshold,
    kGateRatio,
    kGateAttack,
    kGateRelease,
    kGateHold,

    // Compressor (Lookahead)
    kCompThreshold,
    kCompRatio,
    kCompAttack,
    kCompRelease,
    kCompKnee,
    kCompLookahead,
    kCompMakeupGain,
    kCompAutoMakeup,

    // EQ - Clearness (Low-Mid)
    kClearnessFreq,
    kClearnessGain,
    kClearnessQ,

    // EQ - Shine (High Shelf)
    kShineFreq,
    kShineGain,
    kShineQ,

    // Delay
    kDelayTime,
    kDelaySync,
    kDelayFeedback,
    kDelayMix,
    kDelayLowCut,
    kDelayHighCut,
    kDelayPingPong,
    kDelayWidth,

    // Reverb
    kRevType,
    kRevPreDelay,
    kRevDecay,
    kRevSize,
    kRevDamping,
    kRevMix,
    kRevLowCut,
    kRevHighCut,
    kRevWidth,

    // Auto-Mix AI
    kAutoMixEnable,
    kAutoMixAnalyze,
    kAutoMixProfile,
    kAutoMixIntensity,

    // Meters (read-only)
    kMeterInputL,
    kMeterInputR,
    kMeterOutputL,
    kMeterOutputR,
    kMeterGainReduction,
    kMeterLUFS,
    kMeterSpectrum,

    // Preset Management
    kPresetLoad,
    kPresetSave,
    kPresetIndex,

    kNumParams
};

// ---- Parameter Names (stable IDs for VST3) ----
inline const char* const kParamNames[kNumParams] = {
    "ycl.bypass",
    "ycl.input_gain",
    "ycl.output_gain",
    "ycl.gate.threshold",
    "ycl.gate.ratio",
    "ycl.gate.attack",
    "ycl.gate.release",
    "ycl.gate.hold",
    "ycl.comp.threshold",
    "ycl.comp.ratio",
    "ycl.comp.attack",
    "ycl.comp.release",
    "ycl.comp.knee",
    "ycl.comp.lookahead",
    "ycl.comp.makeup_gain",
    "ycl.comp.auto_makeup",
    "ycl.clearness.freq",
    "ycl.clearness.gain",
    "ycl.clearness.q",
    "ycl.shine.freq",
    "ycl.shine.gain",
    "ycl.shine.q",
    "ycl.delay.time",
    "ycl.delay.sync",
    "ycl.delay.feedback",
    "ycl.delay.mix",
    "ycl.delay.lowcut",
    "ycl.delay.highcut",
    "ycl.delay.pingpong",
    "ycl.delay.width",
    "ycl.reverb.type",
    "ycl.reverb.pre_delay",
    "ycl.reverb.decay",
    "ycl.reverb.size",
    "ycl.reverb.damping",
    "ycl.reverb.mix",
    "ycl.reverb.lowcut",
    "ycl.reverb.highcut",
    "ycl.reverb.width",
    "ycl.automix.enable",
    "ycl.automix.analyze",
    "ycl.automix.profile",
    "ycl.automix.intensity",
    "ycl.meter.input_l",
    "ycl.meter.input_r",
    "ycl.meter.output_l",
    "ycl.meter.output_r",
    "ycl.meter.gr",
    "ycl.meter.lufs",
    "ycl.meter.spectrum",
    "ycl.preset.load",
    "ycl.preset.save",
    "ycl.preset.index"
};

// ---- Parameter Units ----
inline const char* const kParamUnits[kNumParams] = {
    "",           // bypass
    "dB",         // input_gain
    "dB",         // output_gain
    "dB",         // gate.threshold
    "ratio",      // gate.ratio
    "ms",         // gate.attack
    "ms",         // gate.release
    "ms",         // gate.hold
    "dB",         // comp.threshold
    "ratio",      // comp.ratio
    "ms",         // comp.attack
    "ms",         // comp.release
    "dB",         // comp.knee
    "ms",         // comp.lookahead
    "dB",         // comp.makeup_gain
    "",           // comp.auto_makeup
    "Hz",         // clearness.freq
    "dB",         // clearness.gain
    "",           // clearness.q
    "Hz",         // shine.freq
    "dB",         // shine.gain
    "",           // shine.q
    "ms",         // delay.time
    "",           // delay.sync
    "%",          // delay.feedback
    "%",          // delay.mix
    "Hz",         // delay.lowcut
    "Hz",         // delay.highcut
    "",           // delay.pingpong
    "%",          // delay.width
    "",           // reverb.type
    "ms",         // reverb.pre_delay
    "s",          // reverb.decay
    "%",          // reverb.size
    "%",          // reverb.damping
    "%",          // reverb.mix
    "Hz",         // reverb.lowcut
    "Hz",         // reverb.highcut
    "%",          // reverb.width
    "",           // automix.enable
    "",           // automix.analyze
    "",           // automix.profile
    "%",          // automix.intensity
    "dB",         // meter.input_l
    "dB",         // meter.input_r
    "dB",         // meter.output_l
    "dB",         // meter.output_r
    "dB",         // meter.gr
    "LUFS",       // meter.lufs
    "",           // meter.spectrum
    "",           // preset.load
    "",           // preset.save
    ""            // preset.index
};

// ---- Parameter Default Values (normalized 0..1) ----
inline const double kParamDefaults[kNumParams] = {
    0.0,    // bypass
    0.75,   // input_gain (0 dB)
    0.75,   // output_gain (0 dB)
    0.15,   // gate.threshold (-40 dB)
    0.6,    // gate.ratio (4:1)
    0.1,    // gate.attack (1 ms)
    0.3,    // gate.release (100 ms)
    0.2,    // gate.hold (50 ms)
    0.4,    // comp.threshold (-18 dB)
    0.5,    // comp.ratio (3:1)
    0.15,   // comp.attack (3 ms)
    0.4,    // comp.release (150 ms)
    0.5,    // comp.knee (6 dB)
    0.3,    // comp.lookahead (5 ms)
    0.6,    // comp.makeup_gain (6 dB)
    0.5,    // comp.auto_makeup (on)
    0.3,    // clearness.freq (350 Hz)
    0.5,    // clearness.gain (0 dB)
    0.4,    // clearness.q (1.5)
    0.7,    // shine.freq (12 kHz)
    0.5,    // shine.gain (0 dB)
    0.5,    // shine.q (0.7)
    0.4,    // delay.time (250 ms)
    1.0,    // delay.sync (on)
    0.3,    // delay.feedback (30%)
    0.25,   // delay.mix (25%)
    0.05,   // delay.lowcut (200 Hz)
    0.95,   // delay.highcut (16 kHz)
    0.0,    // delay.pingpong (off)
    0.5,    // delay.width (50%)
    0.2,    // reverb.type (Plate)
    0.1,    // reverb.pre_delay (20 ms)
    0.5,    // reverb.decay (2.5 s)
    0.6,    // reverb.size (60%)
    0.4,    // reverb.damping (40%)
    0.3,    // reverb.mix (30%)
    0.05,   // reverb.lowcut (200 Hz)
    0.9,    // reverb.highcut (12 kHz)
    0.7,    // reverb.width (70%)
    1.0,    // automix.enable (on)
    0.0,    // automix.analyze (trigger)
    0.0,    // automix.profile (Rap)
    0.7,    // automix.intensity (70%)
    0.0,    // meter.input_l
    0.0,    // meter.input_r
    0.0,    // meter.output_l
    0.0,    // meter.output_r
    0.0,    // meter.gr
    0.0,    // meter.lufs
    0.0,    // meter.spectrum
    0.0,    // preset.load
    0.0,    // preset.save
    0.0     // preset.index
};

// ---- Parameter Value Ranges (for UI mapping) ----
struct ParamRange { double min, max; };
inline const ParamRange kParamRanges[kNumParams] = {
    {0, 1},       // bypass
    {-24, 24},    // input_gain dB
    {-24, 24},    // output_gain dB
    {-60, 0},     // gate.threshold dB
    {1, 20},      // gate.ratio (1:1 to 20:1)
    {0.01, 100},  // gate.attack ms
    {1, 2000},    // gate.release ms
    {0.1, 500},   // gate.hold ms
    {-40, 0},     // comp.threshold dB
    {1, 20},      // comp.ratio
    {0.01, 100},  // comp.attack ms
    {1, 3000},    // comp.release ms
    {0, 24},      // comp.knee dB
    {0, 10},      // comp.lookahead ms
    {0, 24},      // comp.makeup_gain dB
    {0, 1},       // comp.auto_makeup
    {100, 1000},  // clearness.freq Hz
    {-12, 12},    // clearness.gain dB
    {0.1, 10},    // clearness.q
    {2000, 20000},// shine.freq Hz
    {-12, 12},    // shine.gain dB
    {0.1, 2},     // shine.q
    {1, 3000},    // delay.time ms
    {0, 1},       // delay.sync
    {0, 100},     // delay.feedback %
    {0, 100},     // delay.mix %
    {20, 500},    // delay.lowcut Hz
    {2000, 20000},// delay.highcut Hz
    {0, 1},       // delay.pingpong
    {0, 100},     // delay.width %
    {0, 3},       // reverb.type (0=Room,1=Hall,2=Plate,3=Chamber)
    {0, 200},     // reverb.pre_delay ms
    {0.1, 10},    // reverb.decay s
    {0, 100},     // reverb.size %
    {0, 100},     // reverb.damping %
    {0, 100},     // reverb.mix %
    {20, 500},    // reverb.lowcut Hz
    {2000, 20000},// reverb.highcut Hz
    {0, 100},     // reverb.width %
    {0, 1},       // automix.enable
    {0, 1},       // automix.analyze
    {0, 4},       // automix.profile (0=Rap,1=Pop,2=Ballad,3=Spoken,4=Default)
    {0, 100},     // automix.intensity %
    {-60, 6},     // meter.input_l dBFS
    {-60, 6},     // meter.input_r dBFS
    {-60, 6},     // meter.output_l dBFS
    {-60, 6},     // meter.output_r dBFS
    {-40, 0},     // meter.gr dB
    {-60, 0},     // meter.lufs LUFS
    {0, 1},       // meter.spectrum (normalized)
    {0, 1},       // preset.load
    {0, 1},       // preset.save
    {0, 4}        // preset.index
};

// ---- Parameter Step Count (for discrete params) ----
inline const int kParamSteps[kNumParams] = {
    2,    // bypass
    0,    // input_gain (continuous)
    0,    // output_gain
    0,    // gate.threshold
    0,    // gate.ratio
    0,    // gate.attack
    0,    // gate.release
    0,    // gate.hold
    0,    // comp.threshold
    0,    // comp.ratio
    0,    // comp.attack
    0,    // comp.release
    0,    // comp.knee
    0,    // comp.lookahead
    0,    // comp.makeup_gain
    2,    // comp.auto_makeup
    0,    // clearness.freq
    0,    // clearness.gain
    0,    // clearness.q
    0,    // shine.freq
    0,    // shine.gain
    0,    // shine.q
    0,    // delay.time
    2,    // delay.sync
    0,    // delay.feedback
    0,    // delay.mix
    0,    // delay.lowcut
    0,    // delay.highcut
    2,    // delay.pingpong
    0,    // delay.width
    4,    // reverb.type
    0,    // reverb.pre_delay
    0,    // reverb.decay
    0,    // reverb.size
    0,    // reverb.damping
    0,    // reverb.mix
    0,    // reverb.lowcut
    0,    // reverb.highcut
    0,    // reverb.width
    2,    // automix.enable
    2,    // automix.analyze
    5,    // automix.profile
    0,    // automix.intensity
    0,    // meter.input_l
    0,    // meter.input_r
    0,    // meter.output_l
    0,    // meter.output_r
    0,    // meter.gr
    0,    // meter.lufs
    0,    // meter.spectrum
    0,    // preset.load
    0,    // preset.save
    5     // preset.index
};

} // namespace ParamID
} // namespace YCL