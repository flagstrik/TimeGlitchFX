#include "PluginProcessor.h"
#include "PluginEditor.h"

TimeGlitchFXAudioProcessor::TimeGlitchFXAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout TimeGlitchFXAudioProcessor::createParameterLayout()
{
    using Choice = juce::AudioParameterChoice;
    using Float = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<Choice>("TIME_MODE", "Time Pattern",
        juce::StringArray { "Clean", "Half-time", "Tape Dip", "Beat Repeat",
                            "1/8 Stutter", "1/16 Stutter", "Scratch", "Glitch" }, 0));
    layout.add(std::make_unique<Choice>("GATE_MODE", "Volume Gate",
        juce::StringArray { "Off", "Quarter Pump", "1/16 Gate", "Triplet Chop", "Glitch Mute" }, 0));
    layout.add(std::make_unique<Float>("FILTER_FREQ", "Filter", juce::NormalisableRange<float>(80.0f, 20000.0f, 1.0f, 0.28f), 20000.0f));
    layout.add(std::make_unique<Float>("FILTER_RES", "Resonance", juce::NormalisableRange<float>(0.1f, 1.0f), 0.25f));
    layout.add(std::make_unique<Float>("CRUSH", "Crush", 0.0f, 1.0f, 0.0f));
    layout.add(std::make_unique<Float>("MIX", "Mix", 0.0f, 1.0f, 1.0f));
    return layout;
}

void TimeGlitchFXAudioProcessor::prepareToPlay(double sr, int samplesPerBlock)
{
    sampleRateHz = sr;
    bufferLength = juce::jmax(1, (int) std::ceil(sr * 4.0));
    delayBuffer.setSize(juce::jmax(1, getTotalNumInputChannels()), bufferLength);
    delayBuffer.clear();
    writePosition = 0;
    freePhase = 0.0;
    heldSamples = { 0.0f, 0.0f };
    crushCounter = 0;

    gateSmooth.reset(sr, 0.004);
    gateSmooth.setCurrentAndTargetValue(1.0f);
    cutoffSmooth.reset(sr, 0.015);
    cutoffSmooth.setCurrentAndTargetValue(20000.0f);

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) samplesPerBlock,
                                  (juce::uint32) juce::jmax(1, getTotalNumOutputChannels()) };
    for (auto& f : filters)
    {
        f.prepare(spec);
        f.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        f.reset();
    }
}

void TimeGlitchFXAudioProcessor::releaseResources()
{
    delayBuffer.setSize(0, 0);
}

double TimeGlitchFXAudioProcessor::delayValue(int mode, double p)
{
    const double beat = std::fmod(p * 4.0, 1.0);
    const double sixteenth = std::fmod(p * 16.0, 1.0);
    switch (mode)
    {
        case 1: return 0.25 * p;
        case 2: return p > 0.72 ? 0.18 * std::pow((p - 0.72) / 0.28, 2.0) : 0.0;
        case 3: return std::floor(p * 4.0) * 0.055;
        case 4: return std::floor(p * 8.0) * 0.028;
        case 5: return std::floor(p * 16.0) * 0.014;
        case 6: return (1.0 - std::cos(beat * juce::MathConstants<double>::twoPi)) * 0.035;
        case 7: return (0.012 + 0.045 * sixteenth) * (0.5 + 0.5 * std::sin(p * 8.0 * juce::MathConstants<double>::twoPi));
        default: return 0.0;
    }
}

float TimeGlitchFXAudioProcessor::gateValue(int mode, double p)
{
    switch (mode)
    {
        case 1: return (float) (0.25 + 0.75 * std::pow(std::fmod(p * 4.0, 1.0), 0.45));
        case 2: return std::fmod(p * 16.0, 1.0) < 0.53 ? 1.0f : 0.0f;
        case 3: return std::fmod(p * 12.0, 1.0) < 0.62 ? 1.0f : 0.0f;
        case 4: return ((int) std::floor(p * 32.0) * 7 + 3) % 5 == 0 ? 0.0f : 1.0f;
        default: return 1.0f;
    }
}

float TimeGlitchFXAudioProcessor::readSample(int ch, double pos) const noexcept
{
    if (bufferLength <= 1) return 0.0f;
    while (pos < 0.0) pos += bufferLength;
    while (pos >= bufferLength) pos -= bufferLength;
    const int i0 = (int) pos;
    const int i1 = (i0 + 1) % bufferLength;
    const float frac = (float) (pos - i0);
    const auto* d = delayBuffer.getReadPointer(juce::jmin(ch, delayBuffer.getNumChannels() - 1));
    return d[i0] + frac * (d[i1] - d[i0]);
}

void TimeGlitchFXAudioProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int inCh = juce::jmin(getTotalNumInputChannels(), audio.getNumChannels());
    const int n = audio.getNumSamples();
    for (int ch = inCh; ch < audio.getNumChannels(); ++ch)
        audio.clear(ch, 0, n);
    if (bufferLength <= 1 || inCh == 0) return;

    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (pos->getBpm().hasValue()) bpm = juce::jlimit(20.0, 300.0, *pos->getBpm());
            if (pos->getPpqPosition().hasValue()) ppq = *pos->getPpqPosition();
            playing = pos->getIsPlaying();
        }

    const double samplesPerBar = (60.0 / bpm) * sampleRateHz * 4.0;
    const double phaseInc = 1.0 / juce::jmax(1.0, samplesPerBar);
    double phase = playing ? std::fmod(ppq / 4.0, 1.0) : freePhase;
    if (phase < 0.0) phase += 1.0;

    const int timeMode = (int) parameters.getRawParameterValue("TIME_MODE")->load();
    const int gateMode = (int) parameters.getRawParameterValue("GATE_MODE")->load();
    const float mix = parameters.getRawParameterValue("MIX")->load();
    const float cutoff = parameters.getRawParameterValue("FILTER_FREQ")->load();
    const float resonance = parameters.getRawParameterValue("FILTER_RES")->load();
    const float crush = parameters.getRawParameterValue("CRUSH")->load();

    cutoffSmooth.setTargetValue(cutoff);
    for (auto& f : filters) f.setResonance(resonance);
    const int crushEvery = juce::jmax(1, 1 + (int) (crush * 47.0f));

    for (int s = 0; s < n; ++s)
    {
        for (int ch = 0; ch < inCh; ++ch)
            delayBuffer.setSample(ch, writePosition, audio.getSample(ch, s));

        const double offset = delayValue(timeMode, phase) * samplesPerBar;
        const double readPos = (double) writePosition - offset;
        gateSmooth.setTargetValue(gateValue(gateMode, phase));
        const float gate = gateSmooth.getNextValue();
        const float fc = cutoffSmooth.getNextValue();

        for (int ch = 0; ch < inCh; ++ch)
        {
            const float dry = audio.getSample(ch, s);
            float wet = readSample(ch, readPos) * gate;
            if (crushEvery > 1)
            {
                if (crushCounter == 0) heldSamples[(size_t) ch] = wet;
                wet = heldSamples[(size_t) ch];
            }
            wet = filters[juce::jmin(ch, 1)].processSample(ch, wet);
            audio.setSample(ch, s, dry * (1.0f - mix) + wet * mix);
        }
        crushCounter = (crushCounter + 1) % crushEvery;
        writePosition = (writePosition + 1) % bufferLength;
        phase += phaseInc;
        if (phase >= 1.0) phase -= 1.0;
    }
    freePhase = phase;
    playheadPhase.store((float) phase, std::memory_order_relaxed);
}

void TimeGlitchFXAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary(*xml, dest);
}
void TimeGlitchFXAudioProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* TimeGlitchFXAudioProcessor::createEditor()
{
    return new TimeGlitchFXAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TimeGlitchFXAudioProcessor();
}
