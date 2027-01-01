#include "PluginEditor.h"
#include <cmath>

namespace {
const juce::Colour kBgTop        (0xFF0E1118);
const juce::Colour kBgBottom     (0xFF171C28);
const juce::Colour kPanelBg      (0xFF1B2130);
const juce::Colour kPanelBorder  (0xFF2B344A);
const juce::Colour kAccentPurple (0xFF8B5CF6);
const juce::Colour kAccentCyan   (0xFF38BDF8);
const juce::Colour kTextPrimary  (0xFFF1F5F9);
const juce::Colour kTextMuted    (0xFF94A3B8);
}

DarkReverbLookAndFeel::DarkReverbLookAndFeel()
{
    setColour(juce::ComboBox::backgroundColourId, kPanelBg);
    setColour(juce::ComboBox::outlineColourId, kPanelBorder);
    setColour(juce::ComboBox::textColourId, kTextPrimary);
    setColour(juce::ComboBox::arrowColourId, kAccentCyan);
    setColour(juce::PopupMenu::backgroundColourId, kPanelBg);
    setColour(juce::PopupMenu::textColourId, kTextPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kAccentPurple);
    setColour(juce::Slider::textBoxTextColourId, kTextPrimary);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xFF111520));
}

void DarkReverbLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                             juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const bool isAccent = slider.getProperties().getWithDefault("accent", false);
    const auto arcColour = isAccent ? kAccentPurple : kAccentCyan;

    // Background track arc
    juce::Path trackArc;
    trackArc.addCentredArc(centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f,
                           rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xFF283044));
    g.strokePath(trackArc, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active value arc
    juce::Path valueArc;
    valueArc.addCentredArc(centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f,
                           rotaryStartAngle, angle, true);
    g.setColour(arcColour);
    g.strokePath(valueArc, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Metallic inner knob cap
    const float innerR = radius * 0.72f;
    juce::ColourGradient capGrad(juce::Colour(0xFF2A3245), centre.x, centre.y - innerR,
                                 juce::Colour(0xFF141824), centre.x, centre.y + innerR, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

    g.setColour(juce::Colour(0xFF3A455E));
    g.drawEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.2f);

    // Indicator pointer line
    juce::Path pointer;
    const float pointerLength = innerR * 0.58f;
    const float pointerThickness = 2.6f;
    pointer.addRoundedRectangle(-pointerThickness * 0.5f, -innerR + 4.0f, pointerThickness, pointerLength, 1.2f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(kTextPrimary);
    g.fillPath(pointer);
}

void StereoLevelMeter::setLevels(float leftRms, float rightRms) noexcept
{
    const float targetL = juce::jlimit(0.0f, 1.0f, juce::Decibels::gainToDecibels(leftRms, -60.0f) / 60.0f + 1.0f);
    const float targetR = juce::jlimit(0.0f, 1.0f, juce::Decibels::gainToDecibels(rightRms, -60.0f) / 60.0f + 1.0f);

    levelL = (targetL > levelL) ? targetL : levelL * 0.86f;
    levelR = (targetR > levelR) ? targetR : levelR * 0.86f;
    repaint();
}

void StereoLevelMeter::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(juce::Colour(0xFF111520));
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    auto inner = bounds.reduced(8.0f, 10.0f);
    const float barW = (inner.getWidth() - 6.0f) * 0.5f;

    auto drawBar = [&](float xPos, float level) {
        juce::Rectangle<float> track(xPos, inner.getY(), barW, inner.getHeight());
        g.setColour(juce::Colour(0xFF1E2536));
        g.fillRoundedRectangle(track, 3.0f);

        const float fillH = track.getHeight() * level;
        if (fillH > 1.0f) {
            juce::Rectangle<float> fill(xPos, track.getBottom() - fillH, barW, fillH);
            juce::ColourGradient grad(kAccentPurple, xPos, track.getY(),
                                      kAccentCyan, xPos, track.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(fill, 3.0f);
        }
    };

    drawBar(inner.getX(), levelL);
    drawBar(inner.getX() + barW + 6.0f, levelR);
}

KZSpaceReverbAudioProcessorEditor::KZSpaceReverbAudioProcessorEditor(KZSpaceReverbAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel);

    presetBox.addItemList(KZSpaceReverbAudioProcessor::getFactoryPresetNames(), 1);
    presetBox.setSelectedId(audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.applyFactoryPreset(idx);
    };
    addAndMakeVisible(presetBox);
    addAndMakeVisible(meter);

    setupKnob(decaySlider,    decayLabel,    "DECAY",     " %",  false);
    setupKnob(preDelaySlider, preDelayLabel, "PRE-DELAY", " ms", false);
    setupKnob(dampingSlider,  dampingLabel,  "DAMPING",   " %",  false);
    setupKnob(mixSlider,      mixLabel,      "MIX",       " %",  true);

    setupKnob(lowCutSlider,   lowCutLabel,   "LOW CUT",   " Hz", false);
    setupKnob(highCutSlider,  highCutLabel,  "HIGH CUT",  " Hz", false);
    setupKnob(widthSlider,    widthLabel,    "WIDTH",     " %",  false);

    decayAttachment    = std::make_unique<SliderAttachment>(audioProcessor.apvts, "decay",    decaySlider);
    preDelayAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "predelay", preDelaySlider);
    dampingAttachment  = std::make_unique<SliderAttachment>(audioProcessor.apvts, "damping",  dampingSlider);
    mixAttachment      = std::make_unique<SliderAttachment>(audioProcessor.apvts, "mix",      mixSlider);
    lowCutAttachment   = std::make_unique<SliderAttachment>(audioProcessor.apvts, "lowcut",   lowCutSlider);
    highCutAttachment  = std::make_unique<SliderAttachment>(audioProcessor.apvts, "highcut",  highCutSlider);
    widthAttachment    = std::make_unique<SliderAttachment>(audioProcessor.apvts, "width",    widthSlider);

    setSize(700, 410);
    startTimerHz(30);
}

KZSpaceReverbAudioProcessorEditor::~KZSpaceReverbAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void KZSpaceReverbAudioProcessorEditor::setupKnob(juce::Slider& slider, juce::Label& label,
                                                  const juce::String& text, const juce::String& suffix,
                                                  bool isAccent)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 78, 22);
    slider.setTextValueSuffix(suffix);
    slider.getProperties().set("accent", isAccent);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, isAccent ? kAccentPurple.brighter(0.25f) : kTextMuted);
    label.setFont(juce::Font(12.5f, juce::Font::bold));
    addAndMakeVisible(label);
}

void KZSpaceReverbAudioProcessorEditor::timerCallback()
{
    meter.setLevels(audioProcessor.getOutputLevelLeft(),
                    audioProcessor.getOutputLevelRight());
}

void KZSpaceReverbAudioProcessorEditor::paint(juce::Graphics& g)
{
    juce::ColourGradient bg(kBgTop, 0.0f, 0.0f, kBgBottom, 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(bg);
    g.fillAll();

    // Header bar
    auto headerArea = getLocalBounds().removeFromTop(68);
    g.setColour(juce::Colour(0xFF131824));
    g.fillRect(headerArea);
    g.setColour(kPanelBorder);
    g.drawHorizontalLine(headerArea.getBottom() - 1, 0.0f, static_cast<float>(getWidth()));

    // Accent badge
    g.setColour(kAccentPurple);
    g.fillRoundedRectangle(22.0f, 19.0f, 4.0f, 30.0f, 2.0f);

    g.setColour(kTextPrimary);
    g.setFont(juce::Font(20.0f, juce::Font::bold));
    g.drawText("KZ SPACE REVERB", 36, 15, 280, 24, juce::Justification::centredLeft);

    g.setColour(kTextMuted);
    g.setFont(juce::Font(11.5f, juce::Font::plain));
    g.drawText("ALGORITHMIC STEREO REVERB  |  VST3", 36, 38, 300, 16, juce::Justification::centredLeft);

    // Subtle panel cards behind rows
    g.setColour(kPanelBg.withAlpha(0.75f));
    g.fillRoundedRectangle(20.0f, 84.0f, 660.0f, 148.0f, 12.0f);
    g.fillRoundedRectangle(20.0f, 246.0f, 660.0f, 144.0f, 12.0f);

    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(20.0f, 84.0f, 660.0f, 148.0f, 12.0f, 1.0f);
    g.drawRoundedRectangle(20.0f, 246.0f, 660.0f, 144.0f, 12.0f, 1.0f);
}

void KZSpaceReverbAudioProcessorEditor::resized()
{
    presetBox.setBounds(getWidth() - 230, 20, 208, 28);

    auto layoutCell = [](juce::Rectangle<int> cell, juce::Slider& slider, juce::Label& label) {
        label.setBounds(cell.removeFromTop(20));
        slider.setBounds(cell.reduced(4, 2));
    };

    // Row 1: 4 primary controls
    auto row1 = juce::Rectangle<int>(28, 92, 644, 134);
    const int colW1 = row1.getWidth() / 4;
    layoutCell(row1.removeFromLeft(colW1), decaySlider,    decayLabel);
    layoutCell(row1.removeFromLeft(colW1), preDelaySlider, preDelayLabel);
    layoutCell(row1.removeFromLeft(colW1), dampingSlider,  dampingLabel);
    layoutCell(row1,                       mixSlider,      mixLabel);

    // Row 2: 3 tone/stereo controls + stereo output meter
    auto row2 = juce::Rectangle<int>(28, 254, 644, 128);
    const int colW2 = 180;
    layoutCell(row2.removeFromLeft(colW2), lowCutSlider,  lowCutLabel);
    layoutCell(row2.removeFromLeft(colW2), highCutSlider, highCutLabel);
    layoutCell(row2.removeFromLeft(colW2), widthSlider,   widthLabel);

    meter.setBounds(row2.reduced(24, 10));
}
