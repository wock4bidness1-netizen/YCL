#pragma once
#include "vstgui/lib/cstring.h"
#include "vstgui/lib/cfile.h"
#include "vstgui/lib/cstream.h"
#include <vector>
#include <string>
#include <filesystem>

namespace YCL {
namespace UI {

class PresetManager {
public:
    struct Preset {
        VSTGUI::UTF8String name;
        int index = 0;
        bool isFactory = true;
        std::vector<uint8_t> data; // Raw VST3 preset data
    };

    PresetManager() = default;
    ~PresetManager() = default;

    // Factory presets
    void loadFactoryPresets();

    // User presets
    std::vector<Preset> getUserPresets() const;
    bool saveUserPreset(const VSTGUI::UTF8String& name, const std::vector<uint8_t>& data);
    bool deleteUserPreset(int index);
    std::vector<uint8_t> loadUserPreset(int index) const;

    // Combined list for UI
    std::vector<Preset> getAllPresets() const;

    // Paths
    static std::filesystem::path getUserPresetsDir();
    static std::filesystem::path getFactoryPresetsDir();

private:
    std::vector<Preset> mFactoryPresets;
    mutable std::vector<Preset> mUserPresetsCache;
    mutable bool mUserPresetsLoaded = false;

    void loadUserPresets() const;
    std::vector<uint8_t> createFactoryPresetData(int presetIndex) const;
};

} // namespace UI
} // namespace YCL