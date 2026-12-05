#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// Black & white, soft-glass look. No images, no gradients, no shaders.
class MonoLookAndFeel : public juce::LookAndFeel_V4 {
public:
    MonoLookAndFeel();
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;
};

class HottieEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit HottieEditor(HottieProcessor&);
    ~HottieEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshPresets();
    void refreshCategoryButtons();
    void askName(const juce::String& title, const juce::String& initial, std::function<void(juce::String)> done);
    void chooseSample();

    HottieProcessor& proc_;
    MonoLookAndFeel lnf_;

    juce::TextButton cat_[hf::Cat::Count], gen_{"GENERATE"}, regen_{"REGENERATE"}, mut_{"MUTATE"}, rnd_{"RANDOMIZE"},
        undo_{"UNDO"}, save_{"SAVE"}, plus_{"+"}, ren_{"REN"}, del_{"DEL"}, grp_[5];
    juce::Slider macro_[hf::M::Count], level_, voices_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> macroAtt_[hf::M::Count], levelAtt_, voicesAtt_;
    juce::ComboBox presetBox_;
    juce::Array<PresetEntry> entries_;

    // sample panel
    struct SamplePanel : public juce::Component {
        juce::TextButton load{"LOAD WAV..."}, mode[5];
        juce::Label name;
        void paint(juce::Graphics& g) override {
            g.fillAll(juce::Colour(0xf0000000));
            g.setColour(juce::Colours::white.withAlpha(0.3f));
            g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 8.f, 1.f);
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(juce::FontOptions(11.f, juce::Font::bold)));
            g.drawText("SAMPLE MUTATION", 16, 12, 200, 16, juce::Justification::left);
            g.setColour(juce::Colours::white.withAlpha(0.5f));
            g.setFont(juce::Font(juce::FontOptions(10.f)));
            g.drawFittedText("Load a short WAV (kick, snare, vocal...). The file is only read, never modified. "
                             "Pick a mode to build a new sound from it; GENERATE and macros keep working.",
                             16, getHeight() - 52, getWidth() - 32, 40, juce::Justification::topLeft, 3);
        }
    } panel_;

    std::unique_ptr<juce::FileChooser> chooser_;
    juce::Rectangle<int> scopeBox_;
    juce::Rectangle<int> macroLabelRow_;
    uint32_t groups_ = hf::GAll;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HottieEditor)
};
