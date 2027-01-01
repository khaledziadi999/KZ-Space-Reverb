#pragma once

#include <memory>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class DarkReverbLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DarkReverbLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;
};

class StereoLevelMeter : public juce::Component
{
public:
    void setLevels(float leftRms, float rightRms) noexcept;
    void paint(juce::Graphics& g) override;

private:
    float levelL = 0.0f;
    float levelR = 0.0f;
};

class KZSpaceReverbAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit KZSpaceReverbAudioProcessorEditor(KZSpaceReverbAudioProcessor&);
    ~KZSpaceReverbAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& slider, juce::Label& label,
                   const juce::String& text, const juce::String& suffix,
                   bool isAccent = false);

    KZSpaceReverbAudioProcessor& audioProcessor;
    DarkReverbLookAndFeel lookAndFeel;

    juce::ComboBox presetBox;
    StereoLevelMeter meter;

    juce::Slider decaySlider, preDelaySlider, dampingSlider, mixSlider;
    juce::Slider lowCutSlider, highCutSlider, widthSlider;

    juce::Label decayLabel, preDelayLabel, dampingLabel, mixLabel;
    juce::Label lowCutLabel, highCutLabel, widthLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment;
    std::unique_ptr<SliderAttachment> preDelayAttachment;
    std::unique_ptr<SliderAttachment> dampingAttachment;
    std::unique_ptr<SliderAttachment> mixAttachment;
    std::unique_ptr<SliderAttachment> lowCutAttachment;
    std::unique_ptr<SliderAttachment> highCutAttachment;
    std::unique_ptr<SliderAttachment> widthAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KZSpaceReverbAudioProcessorEditor)
};
