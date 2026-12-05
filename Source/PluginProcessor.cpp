#include "PluginProcessor.h"
#include "PluginEditor.h"

static const char* kMacroIds[hf::M::Count] = {"liquid", "metallic", "air", "texture", "digital", "movement", "distortion", "mutation"};

juce::AudioProcessorValueTreeState::ParameterLayout HottieProcessor::createLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < hf::M::Count; ++i)
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{kMacroIds[i], 1}, hf::kMacroNames[i],
                                                           juce::NormalisableRange<float>(0.f, 1.f, 0.001f), 0.f));
    l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"level", 1}, "Output Level",
                                                       juce::NormalisableRange<float>(-24.f, 6.f, 0.1f), -3.f));
    l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"voices", 1}, "Voices", 1, 16, 8));
    return l;
}

HottieProcessor::HottieProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout()) {
    for (int i = 0; i < hf::M::Count; ++i) macroParams_[(size_t) i] = apvts.getRawParameterValue(kMacroIds[i]);
    levelParam_ = apvts.getRawParameterValue("level");
    voicesParam_ = apvts.getRawParameterValue("voices");
    for (auto& a : live_) a.store(0.f);
    applyPatch(hf::generate(hf::Cat::Synth, newSeed()), false);   // start with a ready sound
}

bool HottieProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void HottieProcessor::prepareToPlay(double sr, int) {
    synth_.prepare(sr);
}

void HottieProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2) return;

    float base[hf::kNumParams], eff[hf::kNumParams];
    for (int i = 0; i < hf::kNumParams; ++i) base[i] = live_[(size_t) i].load(std::memory_order_relaxed);
    hf::Macros m;
    for (int i = 0; i < hf::M::Count; ++i) m[(size_t) i] = macroParams_[(size_t) i]->load();
    hf::applyMacros(base, liveSeed_.load(), m, eff);
    synth_.setTarget(eff);
    synth_.setLevelDb(levelParam_->load());
    synth_.setMaxVoices((int) voicesParam_->load());

    if (const hf::SampleData* sd = samplePtr_.load(std::memory_order_acquire))
        synth_.setSample({sd->data.data(), (int) sd->data.size(), sd->sr});
    else
        synth_.setSample({});

    float* L = buffer.getWritePointer(0);
    float* R = buffer.getWritePointer(1);
    int pos = 0;
    for (const auto meta : midi) {
        const int t = juce::jlimit(pos, n, meta.samplePosition);
        if (t > pos) { synth_.render(L + pos, R + pos, t - pos); pos = t; }
        const auto msg = meta.getMessage();
        if (msg.isNoteOn()) synth_.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff()) synth_.noteOff(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) synth_.allNotesOff();
    }
    if (pos < n) synth_.render(L + pos, R + pos, n - pos);

    int w = scopeWrite.load(std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
        if (++scopeCounter_ >= 64) { scopeCounter_ = 0; scope[w] = L[i]; w = (w + 1) % kScope; }
    scopeWrite.store(w, std::memory_order_relaxed);
}

// ------------------------------------------------------------------ sound operations
void HottieProcessor::applyPatch(const hf::Patch& p, bool pushUndo) {
    if (pushUndo) { history_.push_back(current_); if (history_.size() > 64) history_.erase(history_.begin()); }
    current_ = p;
    for (int i = 0; i < hf::kNumParams; ++i) live_[(size_t) i].store(p.v[(size_t) i]);
    liveSeed_.store(p.seed);
    category_.store(p.category);
}
void HottieProcessor::doGenerate()   { applyPatch(hf::generate(category_.load(), newSeed()), true); }
void HottieProcessor::doRegenerate() {
    hf::Patch cur = current_; cur.category = category_.load();
    applyPatch(hf::regenerate(cur, newSeed()), true);
}
void HottieProcessor::doMutate()     { applyPatch(hf::mutate(current_, 0.2f, newSeed()), true); }
void HottieProcessor::doRandomize(uint32_t g) {
    if (g == 0) return;
    applyPatch(hf::randomizeGroups(current_, g, newSeed()), true);
}
void HottieProcessor::doUndo() {
    if (history_.empty()) return;
    hf::Patch p = history_.back(); history_.pop_back();
    applyPatch(p, false);
}
void HottieProcessor::doSampleMode(hf::SampleMode mode) {
    const hf::SampleData* sd = samplePtr_.load();
    if (!sd) return;
    applyPatch(hf::fromSample(current_, sd->info, mode, newSeed()), true);
}

juce::String HottieProcessor::getSampleName() const {
    const hf::SampleData* sd = samplePtr_.load();
    return sd ? juce::String(sd->name) : juce::String();
}

bool HottieProcessor::loadSample(const juce::File& f) {
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(f));   // read-only access
    if (!reader || reader->numChannels < 1) return false;
    const int n = (int) std::min<juce::int64>(reader->lengthInSamples, (juce::int64) (reader->sampleRate * 10.0));
    if (n < 16) return false;
    juce::AudioBuffer<float> b((int) reader->numChannels, n);
    reader->read(&b, 0, n, 0, true, true);

    auto sd = std::make_shared<hf::SampleData>();
    sd->sr = (float) reader->sampleRate;
    sd->data.assign((size_t) n, 0.f);
    for (int ch = 0; ch < b.getNumChannels(); ++ch) {
        const float* src = b.getReadPointer(ch);
        for (int i = 0; i < n; ++i) sd->data[(size_t) i] += src[i] / (float) b.getNumChannels();
    }
    sd->info = hf::analyzeSample(sd->data.data(), n, sd->sr);
    sd->name = f.getFileName().toStdString();

    sampleKeep_.push_back(sd);
    if (sampleKeep_.size() > 4) sampleKeep_.erase(sampleKeep_.begin());
    samplePtr_.store(sd.get(), std::memory_order_release);
    samplePath_ = f.getFullPathName();
    return true;
}

// ------------------------------------------------------------------ state (project save / reopen)
void HottieProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (!xml) return;
    auto* pe = xml->createNewChildElement("PATCH");
    pe->setAttribute("name", juce::String(current_.name));
    pe->setAttribute("category", category_.load());
    pe->setAttribute("seed", (juce::int64) current_.seed);
    juce::String vals;
    for (float v : current_.v) vals << juce::String(v, 5) << " ";
    pe->setAttribute("values", vals.trim());
    pe->setAttribute("sample", samplePath_);
    copyXmlToBinary(*xml, dest);
}

void HottieProcessor::setStateInformation(const void* data, int size) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    if (auto* pe = xml->getChildByName("PATCH")) {
        hf::Patch p = hf::Patch::defaults();
        p.name = pe->getStringAttribute("name", "Recalled").toStdString();
        p.category = juce::jlimit(0, hf::Cat::Count - 1, pe->getIntAttribute("category", 0));
        p.seed = (uint32_t) pe->getStringAttribute("seed", "1").getLargeIntValue();
        const auto toks = juce::StringArray::fromTokens(pe->getStringAttribute("values"), " ", "");
        for (int i = 0; i < hf::kNumParams && i < toks.size(); ++i)
            p.v[(size_t) i] = juce::jlimit(0.f, 1.f, toks[i].getFloatValue());
        const juce::String sp = pe->getStringAttribute("sample");
        if (sp.isNotEmpty() && juce::File(sp).existsAsFile()) loadSample(juce::File(sp));
        applyPatch(p, false);
        xml->removeChildElement(pe, true);
    }
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* HottieProcessor::createEditor() { return new HottieEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HottieProcessor(); }
