#pragma once
#include <JuceHeader.h>
#include <array>

class TimeGlitchFXAudioProcessor final : public juce::AudioProcessor
{
public:
    TimeGlitchFXAudioProcessor();
    ~TimeGlitchFXAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TimeGlitch FX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> playheadPhase { 0.0f };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static float gateValue(int mode, double phase);
    static double delayValue(int mode, double phase);

private:
    float readSample(int channel, double position) const noexcept;
    juce::AudioBuffer<float> delayBuffer;
    int writePosition = 0;
    int bufferLength = 0;
    double sampleRateHz = 44100.0;
    double freePhase = 0.0;
    juce::SmoothedValue<float> gateSmooth, cutoffSmooth;
    juce::dsp::StateVariableTPTFilter<float> filters[2];
    std::array<float, 2> heldSamples { 0.0f, 0.0f };
    int crushCounter = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TimeGlitchFXAudioProcessor)
};
