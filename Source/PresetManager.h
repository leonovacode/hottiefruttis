#pragma once
#include <juce_core/juce_core.h>
#include "Engine/Patch.h"

struct PresetEntry {
    juce::String name, category;
    juce::File file;
};

// Presets are small JSON files: <AppData>/U2U/HottieFruttie/Presets/<CATEGORY>/<name>.hfpreset
class PresetManager {
public:
    PresetManager();
    juce::File root() const { return root_; }
    juce::Array<PresetEntry> list() const;
    bool save(const hf::Patch& p, const juce::String& name, juce::File* written = nullptr) const;
    bool load(const juce::File& f, hf::Patch& out) const;
    bool rename(const juce::File& f, const juce::String& newName, juce::File* newFile = nullptr) const;
    bool remove(const juce::File& f) const { return f.deleteFile(); }
private:
    juce::File root_;
};
