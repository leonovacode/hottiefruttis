#include "PluginEditor.h"

using juce::Colour;
using juce::Colours;
using juce::Graphics;

// ------------------------------------------------------------------ look and feel
MonoLookAndFeel::MonoLookAndFeel() {
    setColour(juce::ComboBox::backgroundColourId, Colours::white.withAlpha(0.06f));
    setColour(juce::ComboBox::textColourId, Colours::white);
    setColour(juce::ComboBox::outlineColourId, Colours::white.withAlpha(0.3f));
    setColour(juce::ComboBox::arrowColourId, Colours::white);
    setColour(juce::PopupMenu::backgroundColourId, Colour(0xff0c0c0c));
    setColour(juce::PopupMenu::textColourId, Colours::white);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colours::white.withAlpha(0.18f));
    setColour(juce::PopupMenu::highlightedTextColourId, Colours::white);
    setColour(juce::AlertWindow::backgroundColourId, Colour(0xff0c0c0c));
    setColour(juce::AlertWindow::textColourId, Colours::white);
    setColour(juce::AlertWindow::outlineColourId, Colours::white.withAlpha(0.3f));
    setColour(juce::TextEditor::backgroundColourId, Colours::white.withAlpha(0.08f));
    setColour(juce::TextEditor::textColourId, Colours::white);
    setColour(juce::TextEditor::outlineColourId, Colours::white.withAlpha(0.3f));
    setColour(juce::TextEditor::focusedOutlineColourId, Colours::white);
    setColour(juce::Label::textColourId, Colours::white);
}

void MonoLookAndFeel::drawButtonBackground(Graphics& g, juce::Button& b, const Colour&, bool hi, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = b.getToggleState();
    g.setColour(on ? Colours::white.withAlpha(0.92f) : Colours::white.withAlpha(down ? 0.26f : (hi ? 0.14f : 0.06f)));
    g.fillRoundedRectangle(r, 6.f);
    g.setColour(Colours::white.withAlpha(on ? 0.0f : 0.28f));
    g.drawRoundedRectangle(r, 6.f, 1.f);
}

juce::Font MonoLookAndFeel::getTextButtonFont(juce::TextButton&, int h) {
    return juce::Font(juce::FontOptions(juce::jmin(12.5f, (float) h * 0.42f), juce::Font::bold));
}

void MonoLookAndFeel::drawButtonText(Graphics& g, juce::TextButton& b, bool, bool) {
    g.setFont(getTextButtonFont(b, b.getHeight()));
    g.setColour(b.getToggleState() ? Colours::black : Colours::white.withAlpha(b.isEnabled() ? 1.f : 0.4f));
    g.drawFittedText(b.getButtonText(), b.getLocalBounds().reduced(2), juce::Justification::centred, 1);
}

void MonoLookAndFeel::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) {
    const float d = (float) juce::jmin(w, h) - 6.f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f, rad = d * 0.5f;
    const float ang = a0 + pos * (a1 - a0);
    juce::Path track, val;
    track.addCentredArc(cx, cy, rad, rad, 0.f, a0, a1, true);
    val.addCentredArc(cx, cy, rad, rad, 0.f, a0, ang, true);
    g.setColour(Colours::white.withAlpha(0.06f));
    g.fillEllipse(cx - rad, cy - rad, d, d);
    g.setColour(Colours::white.withAlpha(0.22f));
    g.strokePath(track, juce::PathStrokeType(2.f));
    g.setColour(Colours::white);
    g.strokePath(val, juce::PathStrokeType(2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path tick;
    tick.addLineSegment({0.f, -rad * 0.35f, 0.f, -rad * 0.8f}, 0.f);
    g.strokePath(tick, juce::PathStrokeType(2.f), juce::AffineTransform::rotation(ang).translated(cx, cy));
}

void MonoLookAndFeel::drawLinearSlider(Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                       juce::Slider::SliderStyle, juce::Slider&) {
    const float cy = (float) y + (float) h * 0.5f;
    g.setColour(Colours::white.withAlpha(0.22f));
    g.fillRoundedRectangle((float) x, cy - 1.f, (float) w, 2.f, 1.f);
    g.setColour(Colours::white);
    g.fillRoundedRectangle((float) x, cy - 1.f, pos - (float) x, 2.f, 1.f);
    g.fillEllipse(pos - 5.f, cy - 5.f, 10.f, 10.f);
}

// ------------------------------------------------------------------ editor
static const char* kShortCat[hf::Cat::Count] = {"SYNTH", "PLUCK", "BASS", "PAD", "LEAD", "TEXTURE", "FX", "PERC"};
static const char* kGroupNames[5] = {"OSC", "FLT", "ENV", "MOD", "FX"};
static const char* kModeNames[5] = {"SIMILAR", "MUTATE", "EXTREME", "LIQUID", "METALLIC"};
static const char* kMacroIds[hf::M::Count] = {"liquid", "metallic", "air", "texture", "digital", "movement", "distortion", "mutation"};

HottieEditor::HottieEditor(HottieProcessor& p) : AudioProcessorEditor(&p), proc_(p) {
    setLookAndFeel(&lnf_);
    setSize(540, 440);

    for (int i = 0; i < hf::Cat::Count; ++i) {
        cat_[i].setButtonText(kShortCat[i]);
        cat_[i].setClickingTogglesState(true);
        cat_[i].setRadioGroupId(1);
        cat_[i].onClick = [this, i] { proc_.setCategory(i); };
        addAndMakeVisible(cat_[i]);
    }
    refreshCategoryButtons();

    auto after = [this] { refreshCategoryButtons(); repaint(); };
    gen_.onClick = [this, after] { proc_.doGenerate(); after(); };
    regen_.onClick = [this, after] { proc_.doRegenerate(); after(); };
    mut_.onClick = [this, after] { proc_.doMutate(); after(); };
    rnd_.onClick = [this, after] { proc_.doRandomize(groups_); after(); };
    undo_.onClick = [this, after] { proc_.doUndo(); after(); };
    save_.onClick = [this] {
        askName("Save preset", juce::String(proc_.getPatch().name), [this](juce::String n) {
            if (proc_.presets.save(proc_.getPatch(), n)) refreshPresets();
        });
    };
    for (auto* b : {&gen_, &regen_, &mut_, &rnd_, &undo_, &save_, &ren_, &del_}) addAndMakeVisible(*b);

    for (int i = 0; i < 5; ++i) {
        grp_[i].setButtonText(kGroupNames[i]);
        grp_[i].setClickingTogglesState(true);
        grp_[i].setToggleState(true, juce::dontSendNotification);
        grp_[i].onClick = [this, i] {
            if (grp_[i].getToggleState()) groups_ |= (1u << i); else groups_ &= ~(1u << i);
        };
        addAndMakeVisible(grp_[i]);
    }

    for (int i = 0; i < hf::M::Count; ++i) {
        macro_[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        macro_[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        macro_[i].setRotaryParameters(juce::degreesToRadians(225.f), juce::degreesToRadians(495.f), true);
        addAndMakeVisible(macro_[i]);
        macroAtt_[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc_.apvts, kMacroIds[i], macro_[i]);
    }
    for (auto* s : {&level_, &voices_}) {
        s->setSliderStyle(juce::Slider::LinearHorizontal);
        s->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible(*s);
    }
    levelAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc_.apvts, "level", level_);
    voicesAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc_.apvts, "voices", voices_);

    presetBox_.setTextWhenNothingSelected("PRESETS");
    presetBox_.onChange = [this] {
        const int idx = presetBox_.getSelectedId() - 1;
        if (idx >= 0 && idx < entries_.size()) {
            hf::Patch pt;
            if (proc_.presets.load(entries_[idx].file, pt)) { proc_.applyPatch(pt, true); refreshCategoryButtons(); repaint(); }
        }
    };
    addAndMakeVisible(presetBox_);
    ren_.onClick = [this] {
        const int idx = presetBox_.getSelectedId() - 1;
        if (idx < 0 || idx >= entries_.size()) return;
        const auto e = entries_[idx];
        askName("Rename preset", e.name, [this, e](juce::String n) { proc_.presets.rename(e.file, n); refreshPresets(); });
    };
    del_.onClick = [this] {
        const int idx = presetBox_.getSelectedId() - 1;
        if (idx < 0 || idx >= entries_.size()) return;
        const auto e = entries_[idx];
        juce::AlertWindow::showAsync(juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::QuestionIcon)
                                         .withTitle("Delete preset").withMessage("Delete \"" + e.name + "\"?")
                                         .withButton("Delete").withButton("Cancel"),
                                     [this, e](int r) { if (r == 1) { proc_.presets.remove(e.file); refreshPresets(); } });
    };
    refreshPresets();

    addAndMakeVisible(plus_);
    plus_.setClickingTogglesState(true);
    plus_.onClick = [this] { panel_.setVisible(plus_.getToggleState()); };

    addChildComponent(panel_);
    panel_.addAndMakeVisible(panel_.load);
    panel_.load.onClick = [this] { chooseSample(); };
    panel_.addAndMakeVisible(panel_.name);
    panel_.name.setJustificationType(juce::Justification::centredLeft);
    panel_.name.setFont(juce::Font(juce::FontOptions(11.f)));
    panel_.name.setText("no sample loaded", juce::dontSendNotification);
    const hf::SampleMode modes[5] = {hf::SampleMode::Similar, hf::SampleMode::Mutate, hf::SampleMode::Extreme,
                                     hf::SampleMode::Liquid, hf::SampleMode::Metallic};
    for (int i = 0; i < 5; ++i) {
        panel_.mode[i].setButtonText(kModeNames[i]);
        panel_.mode[i].onClick = [this, m = modes[i]] { proc_.doSampleMode(m); repaint(); };
        panel_.addAndMakeVisible(panel_.mode[i]);
    }
    if (proc_.getSampleName().isNotEmpty()) panel_.name.setText(proc_.getSampleName(), juce::dontSendNotification);

    startTimerHz(24);
}

HottieEditor::~HottieEditor() { setLookAndFeel(nullptr); }

void HottieEditor::refreshCategoryButtons() {
    const int c = proc_.getCategory();
    for (int i = 0; i < hf::Cat::Count; ++i) cat_[i].setToggleState(i == c, juce::dontSendNotification);
}

void HottieEditor::refreshPresets() {
    entries_ = proc_.presets.list();
    presetBox_.clear(juce::dontSendNotification);
    int id = 1;
    for (const auto& e : entries_) presetBox_.addItem(e.category + "  /  " + e.name, id++);
}

void HottieEditor::askName(const juce::String& title, const juce::String& initial, std::function<void(juce::String)> done) {
    auto* w = new juce::AlertWindow(title, "", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor("n", initial, "Name:");
    w->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<HottieEditor> safe(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([safe, w, done](int r) {
        if (r == 1 && safe != nullptr) done(w->getTextEditorContents("n"));
    }), true);
}

void HottieEditor::chooseSample() {
    chooser_ = std::make_unique<juce::FileChooser>("Select a WAV sample", juce::File(), "*.wav;*.aif;*.aiff");
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this](const juce::FileChooser& fc) {
        const auto f = fc.getResult();
        if (!f.existsAsFile()) return;
        if (proc_.loadSample(f)) panel_.name.setText(f.getFileName(), juce::dontSendNotification);
        else panel_.name.setText("could not read that file", juce::dontSendNotification);
    });
}

void HottieEditor::timerCallback() {
    if (!isShowing()) return;
    repaint(scopeBox_);
}

void HottieEditor::paint(Graphics& g) {
    g.fillAll(Colours::black);
    g.setColour(Colours::white);
    g.setFont(juce::Font(juce::FontOptions(17.f, juce::Font::bold)));
    g.drawText("HOTTIE FRUTTIE", 20, 14, 220, 24, juce::Justification::left);
    g.setColour(Colours::white.withAlpha(0.5f));
    g.setFont(juce::Font(juce::FontOptions(11.f)));
    g.drawText("by U2U", 168, 18, 60, 18, juce::Justification::left);

    g.setColour(Colours::white.withAlpha(0.8f));
    g.setFont(juce::Font(juce::FontOptions(12.f)));
    g.drawText(proc_.getPatchName(), 20, 210, getWidth() - 40, 18, juce::Justification::centred);

    g.setColour(Colours::white.withAlpha(0.05f));
    g.fillRoundedRectangle(scopeBox_.toFloat(), 8.f);
    g.setColour(Colours::white.withAlpha(0.22f));
    g.drawRoundedRectangle(scopeBox_.toFloat().reduced(0.5f), 8.f, 1.f);
    juce::Path path;
    const int w = proc_.scopeWrite.load(std::memory_order_relaxed);
    const auto b = scopeBox_.toFloat().reduced(8.f, 6.f);
    for (int i = 0; i < HottieProcessor::kScope; ++i) {
        const float v = juce::jlimit(-1.f, 1.f, proc_.scope[(w + i) % HottieProcessor::kScope]);
        const float x = b.getX() + b.getWidth() * (float) i / (float) (HottieProcessor::kScope - 1);
        const float y = b.getCentreY() - v * b.getHeight() * 0.5f;
        if (i == 0) path.startNewSubPath(x, y); else path.lineTo(x, y);
    }
    g.setColour(Colours::white.withAlpha(0.9f));
    g.strokePath(path, juce::PathStrokeType(1.2f));

    g.setColour(Colours::white.withAlpha(0.7f));
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    for (int i = 0; i < hf::M::Count; ++i) {
        auto r = macro_[i].getBounds();
        g.drawText(hf::kMacroNames[i], r.getX() - 6, r.getBottom() + 1, r.getWidth() + 12, 12, juce::Justification::centred);
    }
    g.setColour(Colours::white.withAlpha(0.5f));
    g.drawText("LEVEL", level_.getX(), level_.getY() - 11, level_.getWidth(), 10, juce::Justification::left);
    g.drawText("VOICES", voices_.getX(), voices_.getY() - 11, voices_.getWidth(), 10, juce::Justification::left);
    g.drawText("RANDOMIZE:", 20, 182, 70, 18, juce::Justification::left);
}

void HottieEditor::resized() {
    const int m = 20, W = getWidth() - 2 * m;
    plus_.setBounds(getWidth() - m - 26, 14, 26, 24);

    const int cw = W / hf::Cat::Count;
    for (int i = 0; i < hf::Cat::Count; ++i) cat_[i].setBounds(m + i * cw + 1, 52, cw - 2, 26);

    gen_.setBounds(m, 90, W * 55 / 100 - 4, 44);
    regen_.setBounds(m + W * 55 / 100, 90, W - W * 55 / 100, 44);

    const int bw = W / 4;
    mut_.setBounds(m, 142, bw - 4, 28);
    rnd_.setBounds(m + bw, 142, bw - 4, 28);
    undo_.setBounds(m + 2 * bw, 142, bw - 4, 28);
    save_.setBounds(m + 3 * bw, 142, bw, 28);

    for (int i = 0; i < 5; ++i) grp_[i].setBounds(m + 80 + i * 46, 182, 42, 18);

    scopeBox_ = {m, 234, W, 56};

    const int mw = W / hf::M::Count;
    for (int i = 0; i < hf::M::Count; ++i) macro_[i].setBounds(m + i * mw + 6, 302, mw - 12, mw - 12);

    presetBox_.setBounds(m, 394, 230, 26);
    ren_.setBounds(m + 236, 394, 40, 26);
    del_.setBounds(m + 280, 394, 40, 26);
    level_.setBounds(m + 340, 398, 100, 20);
    voices_.setBounds(m + 340 + 108, 398, 52, 20);

    panel_.setBounds(m, 206, W, 188);
    panel_.load.setBounds(16, 40, 120, 28);
    panel_.name.setBounds(146, 40, W - 162, 28);
    const int pw = (W - 32) / 5;
    for (int i = 0; i < 5; ++i) panel_.mode[i].setBounds(16 + i * pw, 84, pw - 6, 32);
}
