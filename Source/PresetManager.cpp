#include "PresetManager.h"

PresetManager::PresetManager() {
    root_ = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                .getChildFile("U2U").getChildFile("HottieFruttie").getChildFile("Presets");
    root_.createDirectory();
}

juce::Array<PresetEntry> PresetManager::list() const {
    juce::Array<PresetEntry> out;
    for (const auto& f : root_.findChildFiles(juce::File::findFiles, true, "*.hfpreset"))
        out.add({f.getFileNameWithoutExtension(), f.getParentDirectory().getFileName(), f});
    std::sort(out.begin(), out.end(), [](const PresetEntry& a, const PresetEntry& b) {
        const int c = a.category.compareNatural(b.category);
        return c != 0 ? c < 0 : a.name.compareNatural(b.name) < 0;
    });
    return out;
}

bool PresetManager::save(const hf::Patch& p, const juce::String& name, juce::File* written) const {
    const juce::String clean = juce::File::createLegalFileName(name.trim());
    if (clean.isEmpty()) return false;
    const juce::File dir = root_.getChildFile(hf::kCategoryNames[p.category]);
    if (!dir.createDirectory()) return false;

    auto* params = new juce::DynamicObject();
    for (int i = 0; i < hf::kNumParams; ++i) params->setProperty(hf::kParamNames[i], (double) p.v[(size_t) i]);
    auto* obj = new juce::DynamicObject();
    obj->setProperty("version", 1);
    obj->setProperty("name", clean);
    obj->setProperty("category", hf::kCategoryNames[p.category]);
    obj->setProperty("seed", (juce::int64) p.seed);
    obj->setProperty("params", juce::var(params));

    const juce::File f = dir.getChildFile(clean + ".hfpreset");
    if (written) *written = f;
    return f.replaceWithText(juce::JSON::toString(juce::var(obj)));
}

bool PresetManager::load(const juce::File& f, hf::Patch& out) const {
    const juce::var v = juce::JSON::parse(f);
    auto* obj = v.getDynamicObject();
    if (obj == nullptr) return false;
    hf::Patch p = hf::Patch::defaults();
    const juce::String cat = obj->getProperty("category").toString();
    for (int c = 0; c < hf::Cat::Count; ++c) if (cat == hf::kCategoryNames[c]) p.category = c;
    p.seed = (uint32_t) (juce::int64) obj->getProperty("seed");
    p.name = obj->getProperty("name").toString().toStdString();
    if (auto* params = obj->getProperty("params").getDynamicObject())
        for (int i = 0; i < hf::kNumParams; ++i)
            if (params->hasProperty(hf::kParamNames[i]))
                p.v[(size_t) i] = juce::jlimit(0.f, 1.f, (float) (double) params->getProperty(hf::kParamNames[i]));
    out = p;
    return true;
}

bool PresetManager::rename(const juce::File& f, const juce::String& newName, juce::File* newFile) const {
    hf::Patch p;
    if (!load(f, p)) return false;
    const juce::String clean = juce::File::createLegalFileName(newName.trim());
    if (clean.isEmpty()) return false;
    p.name = clean.toStdString();
    juce::File written;
    if (!save(p, clean, &written)) return false;
    if (written != f) f.deleteFile();
    if (newFile) *newFile = written;
    return true;
}
