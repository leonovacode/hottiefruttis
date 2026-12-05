#pragma once
#include <atomic>
#include <memory>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Engine/Synth.h"
#include "Engine/Generator.h"
#include "Engine/SampleData.h"
#include "PresetManager.h"

class HottieProcessor : public juce::AudioProcessor {
public:
    HottieProcessor();
    ~HottieProcessor() override = default;

    // ---- AudioProcessor
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Hottie Fruttie by U2U"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // ---- sound operations (message thread only)
    void doGenerate();
    void doRegenerate();
    void doMutate();
    void doRandomize(uint32_t groups);
    void doUndo();
    void applyPatch(const hf::Patch& p, bool pushUndo);
    void doSampleMode(hf::SampleMode mode);
    bool loadSample(const juce::File& f);
    void setCategory(int c) { category_.store(c); }
    int getCategory() const { return category_.load(); }
    juce::String getPatchName() const { return juce::String(current_.name); }
    const hf::Patch& getPatch() const { return current_; }
    bool hasUndo() const { return !history_.empty(); }
    juce::String getSampleName() const;

    // waveform for the editor
    static constexpr int kScope = 512;
    float scope[kScope] = {};
    std::atomic<int> scopeWrite{0};

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    uint32_t newSeed() { return (uint32_t) juce::Random::getSystemRandom().nextInt() | 1u; }

    hf::Synth synth_;
    hf::Patch current_ = hf::Patch::defaults();
    std::vector<hf::Patch> history_;
    std::array<std::atomic<float>, hf::kNumParams> live_;
    std::atomic<uint32_t> liveSeed_{1};
    std::atomic<int> category_{0};

    std::atomic<const hf::SampleData*> samplePtr_{nullptr};
    std::vector<std::shared_ptr<hf::SampleData>> sampleKeep_;   // keeps recent buffers alive (audio thread uses raw ptr)
    juce::String samplePath_;

    std::array<std::atomic<float>*, hf::M::Count> macroParams_{};
    std::atomic<float>* levelParam_ = nullptr;
    std::atomic<float>* voicesParam_ = nullptr;
    int scopeCounter_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HottieProcessor)
};
