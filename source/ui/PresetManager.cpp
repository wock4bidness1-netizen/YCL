#include "PresetManager.h"
#include "YCLParameters.h"
#include "vstgui/lib/cfile.h"
#include "vstgui/lib/cstream.h"
#include <fstream>
#include <filesystem>

namespace YCL {
namespace UI {

void PresetManager::loadFactoryPresets() {
    mFactoryPresets.clear();

    // Factory preset names matching AutoMixAI profiles
    const char* factoryNames[] = {
        "Rap Vocal",
        "Pop Vocal",
        "Ballad",
        "Spoken Word",
        "Default"
    };

    for (int i = 0; i < 5; ++i) {
        Preset p;
        p.name = factoryNames[i];
        p.index = i;
        p.isFactory = true;
        p.data = createFactoryPresetData(i);
        mFactoryPresets.push_back(std::move(p));
    }
}

std::vector<PresetManager::Preset> PresetManager::getAllPresets() const {
    std::vector<Preset> all = mFactoryPresets;
    auto user = getUserPresets();
    all.insert(all.end(), user.begin(), user.end());
    return all;
}

std::vector<PresetManager::Preset> PresetManager::getUserPresets() const {
    if (!mUserPresetsLoaded) {
        loadUserPresets();
    }
    return mUserPresetsCache;
}

void PresetManager::loadUserPresets() const {
    mUserPresetsCache.clear();
    mUserPresetsLoaded = true;

    std::filesystem::path dir = getUserPresetsDir();
    if (!std::filesystem::exists(dir)) {
        std::filesystem::create_directories(dir);
        return;
    }

    int index = 0;
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (entry.path().extension() == ".vstpreset") {
            Preset p;
            p.name = entry.path().stem().string().c_str();
            p.index = index++;
            p.isFactory = false;

            // Load preset data
            std::ifstream file(entry.path(), std::ios::binary);
            if (file) {
                file.seekg(0, std::ios::end);
                size_t size = file.tellg();
                file.seekg(0, std::ios::beg);
                p.data.resize(size);
                file.read(reinterpret_cast<char*>(p.data.data()), size);
            }

            mUserPresetsCache.push_back(std::move(p));
        }
    }
}

bool PresetManager::saveUserPreset(const VSTGUI::UTF8String& name, const std::vector<uint8_t>& data) {
    std::filesystem::path dir = getUserPresetsDir();
    std::filesystem::create_directories(dir);

    // Sanitize filename
    std::string safeName = name.toUTF8();
    for (char& c : safeName) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<' || c == '>' || c == '|') {
            c = '_';
        }
    }

    std::filesystem::path filePath = dir / (safeName + ".vstpreset");

    std::ofstream file(filePath, std::ios::binary);
    if (!file) return false;

    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    return file.good();
}

bool PresetManager::deleteUserPreset(int index) {
    auto presets = getUserPresets();
    if (index < 0 || index >= static_cast<int>(presets.size())) return false;

    std::filesystem::path dir = getUserPresetsDir();
    std::string safeName = presets[index].name.toUTF8();
    for (char& c : safeName) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<' || c == '>' || c == '|') {
            c = '_';
        }
    }

    std::filesystem::path filePath = dir / (safeName + ".vstpreset");
    if (std::filesystem::exists(filePath)) {
        std::filesystem::remove(filePath);
        mUserPresetsLoaded = false; // Force reload
        return true;
    }
    return false;
}

std::vector<uint8_t> PresetManager::loadUserPreset(int index) const {
    auto presets = getUserPresets();
    if (index < 0 || index >= static_cast<int>(presets.size())) return {};

    std::filesystem::path dir = getUserPresetsDir();
    std::string safeName = presets[index].name.toUTF8();
    for (char& c : safeName) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<' || c == '>' || c == '|') {
            c = '_';
        }
    }

    std::filesystem::path filePath = dir / (safeName + ".vstpreset");
    std::ifstream file(filePath, std::ios::binary);
    if (!file) return {};

    file.seekg(0, std::ios::end);
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> data(size);
    file.read(reinterpret_cast<char*>(data.data()), size);
    return data;
}

std::filesystem::path PresetManager::getUserPresetsDir() {
    // %APPDATA%/YCL/Presets
    char* appData = nullptr;
    size_t len = 0;
    _dupenv_s(&appData, &len, "APPDATA");
    std::filesystem::path base = appData ? appData : ".";
    if (appData) free(appData);
    return base / "YCL" / "Presets";
}

std::filesystem::path PresetManager::getFactoryPresetsDir() {
    // Same as user for now, or could be in plugin bundle
    return getUserPresetsDir() / "Factory";
}

std::vector<uint8_t> PresetManager::createFactoryPresetData(int presetIndex) const {
    // Create a minimal VST3 preset chunk with parameter values
    // This is a simplified version - real implementation would serialize full state
    std::vector<uint8_t> data;

    // Simple format: [paramCount][param1][param2]... each as float32
    int paramCount = ParamID::kNumParams;
    data.resize(sizeof(int) + paramCount * sizeof(float));

    int* header = reinterpret_cast<int*>(data.data());
    *header = paramCount;

    float* params = reinterpret_cast<float*>(data.data() + sizeof(int));

    // Default values
    for (int i = 0; i < paramCount; ++i) {
        params[i] = static_cast<float>(ParamID::kParamDefaults[i]);
    }

    // Override with factory preset values
    // This would need the actual preset parameter values from AutoMixAI
    // For now, just return defaults

    return data;
}

} // namespace UI
} // namespace YCL