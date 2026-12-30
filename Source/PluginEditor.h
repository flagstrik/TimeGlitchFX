#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class TimeGlitchFXAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TimeGlitchFXAudioProcessorEditor(TimeGlitchFXAudioProcessor&);
    ~TimeGlitchFXAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void setupSlider(juce::Slider&, juce::Label&, const juce::String&, juce::Colour);
    TimeGlitchFXAudioProcessor& processor;
    juce::ComboBox timeBox, gateBox;
    juce::Label timeLabel, gateLabel, titleLabel;
    juce::Slider cutoff, resonance, crush, mix;
    juce::Label cutoffLabel, resonanceLabel, crushLabel, mixLabel;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<ComboAttachment> timeAttachment, gateAttachment;
    std::unique_ptr<SliderAttachment> cutoffAttachment, resonanceAttachment, crushAttachment, mixAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TimeGlitchFXAudioProcessorEditor)
};
