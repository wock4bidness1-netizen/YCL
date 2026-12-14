# YCL Vocal Auto-Mix Plugin

**VST3 plugin for FL Studio** — Automatic vocal mixing with AI-assisted preset matching.

## Features

| Module | Description |
|--------|-------------|
| **Gate** | Noise gate with adjustable threshold, ratio, attack/release/hold |
| **Compressor** | Lookahead compressor (5ms) with soft knee, auto makeup gain |
| **Clearness EQ** | Bell filter for low-mid cleanup (200–500 Hz mud reduction) |
| **Shine EQ** | High-shelf for air/presence (10–16 kHz) |
| **Delay** | Tempo-synced (1/4, 1/8, 1/16...) + free time, ping-pong, stereo width |
| **Reverb** | Algorithmic FDN (Room/Hall/Plate/Chamber) with damping, pre-delay |
| **Auto-Mix AI** | Analyzes vocal → detects style (Rap/Pop/Ballad/Spoken) → applies preset |

## Signal Chain

```
Input → Gate → Compressor → Clearness EQ → Shine EQ → Delay → Reverb → Output
```

## Requirements

- **Windows 10/11** (64-bit)
- **Visual Studio 2022** with C++ workload
- **CMake 3.20+**
- **VST3 SDK** (set `VST3_SDK_PATH` env var or place at `../vst3sdk`)
- **Git** (for VSTGUI submodule)

## Quick Build

```cmd
# 1. Clone with submodules
git clone --recursive https://github.com/yourrepo/YCL.git
cd YCL

# 2. Set VST3 SDK path (one time)
setx VST3_SDK_PATH "C:\path\to\vst3sdk"

# 3. Build
build.bat
```

Output: `build/Release/YCL.vst3`

## Install in FL Studio

1. Copy `YCL.vst3` folder to:
   ```
   %LOCALAPPDATA%\Programs\Common\VST3\
   ```
2. Or run: `cmake --build build --target copy_to_flstudio`
3. In FL Studio: **Plugin Manager → Refresh → Rescan**

## Auto-Mix AI Workflow

1. Load vocal track in FL Studio
2. Open YCL on the track
3. Click **ANALYZE** (plays ~3-5 seconds of audio)
4. Plugin detects: **Rap / Pop / Ballad / Spoken Word**
5. Adjust **INTENSITY** (0–100%) to blend preset with current settings
6. Click **LOAD** to apply

## Factory Presets

| Preset | Best For | Character |
|--------|----------|-----------|
| **Rap Vocal** | Hip-hop, trap | Tight gate, fast comp, bright shine, ping-pong delay |
| **Pop Vocal** | Pop, R&B | Balanced, warm reverb, moderate delay |
| **Ballad** | Slow, emotional | Gentle gate, slow comp, large reverb, wide delay |
| **Spoken Word** | Podcast, voiceover | Aggressive gate, heavy comp, minimal FX |
| **Default** | General use | Neutral starting point |

## UI Theme

**Black + Hot Pink** — Single-page layout, all controls visible:
- 21 parameter knobs
- 6 level meters (In L/R, Out L/R, GR, LUFS)
- 32-band real-time spectrum analyzer
- Preset browser with factory presets

## Parameter Automation

All parameters use stable IDs (`ycl.comp.threshold`, etc.) — automation persists across updates.

## Latency

**Lookahead compressor adds 5ms latency** (compensated by FL Studio automatically).

## Development

### Structure
```
YCL/
├── CMakeLists.txt
├── build.bat
├── source/
│   ├── YCLProcessor.h/.cpp      # Audio processing
│   ├── YCLController.h/.cpp     # Parameters, state
│   ├── YCLUIDescription.h/.cpp  # VSTGUI integration
│   ├── YCLFactory.cpp           # Plugin entry point
│   ├── YCLParameters.h          # Parameter definitions
│   ├── YCLVersion.h
│   ├── dsp/                     # DSP modules
│   │   ├── Gate.h
│   │   ├── Compressor.h
│   │   ├── EQ.h
│   │   ├── Delay.h
│   │   ├── Reverb.h
│   │   ├── AutoMixAI.h
│   │   └── Meters.h
│   └── ui/                      # Custom VSTGUI views
│       ├── Knob.h/.cpp
│       ├── MeterView.h/.cpp
│       └── PresetManager.h/.cpp
└── resources/
    ├── YCL.uidesc               # UI layout (XML)
    └── presets/                 # Factory presets (.vstpreset)
```

### Adding a Preset
1. Create XML in `resources/presets/`
2. Add to `AutoMixAI::initFactoryPresets()` in `AutoMixAI.h`
3. Rebuild

## License

Personal use only. For commercial licensing, contact YCL Audio.

---

**YCL** — Your vocal, auto-mixed. 🎤✨