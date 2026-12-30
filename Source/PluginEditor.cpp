#include "PluginEditor.h"

TimeGlitchFXAudioProcessorEditor::TimeGlitchFXAudioProcessorEditor(TimeGlitchFXAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(640, 430);
    auto setupCombo = [this](juce::ComboBox& box, juce::Label& label, const juce::String& text, juce::Colour c)
    {
        label.setText(text, juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, c);
        label.setFont(juce::Font(11.0f, juce::Font::bold));
        addAndMakeVisible(label);
        box.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff202431));
        box.setColour(juce::ComboBox::textColourId, juce::Colours::white);
        box.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff394052));
        addAndMakeVisible(box);
    };
    setupCombo(timeBox, timeLabel, "TIME / GLITCH PATTERN", juce::Colour(0xff00f5a0));
    setupCombo(gateBox, gateLabel, "RHYTHM GATE", juce::Colour(0xffff9d3d));
    timeBox.addItemList({ "Clean", "Half-time", "Tape Dip", "Beat Repeat", "1/8 Stutter", "1/16 Stutter", "Scratch", "Glitch" }, 1);
    gateBox.addItemList({ "Off", "Quarter Pump", "1/16 Gate", "Triplet Chop", "Glitch Mute" }, 1);
    timeAttachment = std::make_unique<ComboAttachment>(p.parameters, "TIME_MODE", timeBox);
    gateAttachment = std::make_unique<ComboAttachment>(p.parameters, "GATE_MODE", gateBox);

    setupSlider(cutoff, cutoffLabel, "CUTOFF", juce::Colour(0xff00d9ff));
    setupSlider(resonance, resonanceLabel, "RESONANCE", juce::Colour(0xff00d9ff));
    setupSlider(crush, crushLabel, "CRUSH", juce::Colour(0xffff3d8d));
    setupSlider(mix, mixLabel, "DRY / WET", juce::Colour(0xffb58aff));
    cutoff.setRange(80.0, 20000.0); cutoff.setSkewFactorFromMidPoint(1000.0); cutoff.setTextValueSuffix(" Hz");
    resonance.setRange(0.1, 1.0); crush.setRange(0.0, 1.0); mix.setRange(0.0, 1.0);
    cutoffAttachment = std::make_unique<SliderAttachment>(p.parameters, "FILTER_FREQ", cutoff);
    resonanceAttachment = std::make_unique<SliderAttachment>(p.parameters, "FILTER_RES", resonance);
    crushAttachment = std::make_unique<SliderAttachment>(p.parameters, "CRUSH", crush);
    mixAttachment = std::make_unique<SliderAttachment>(p.parameters, "MIX", mix);
    startTimerHz(30);
}
TimeGlitchFXAudioProcessorEditor::~TimeGlitchFXAudioProcessorEditor() { stopTimer(); }

void TimeGlitchFXAudioProcessorEditor::setupSlider(juce::Slider& s, juce::Label& l, const juce::String& name, juce::Colour c)
{
    s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 19);
    s.setColour(juce::Slider::rotarySliderFillColourId, c);
    s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff303746));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffd5d9e2));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    l.setText(name, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(juce::Font(11.0f, juce::Font::bold));
    l.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(s); addAndMakeVisible(l);
}
void TimeGlitchFXAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff11141c));
    g.setColour(juce::Colour(0xff191e29)); g.fillRect(0, 0, getWidth(), 52);
    g.setColour(juce::Colour(0xff00f5a0)); g.setFont(juce::Font(20.0f, juce::Font::bold));
    g.drawText("TIMEGLITCH FX", 22, 0, 260, 50, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xff8993a6)); g.setFont(juce::Font(10.0f, juce::Font::bold));
    g.drawText("TEMPO-SYNCED RHYTHMIC EFFECT", getWidth()-270, 0, 248, 50, juce::Justification::centredRight);

    auto area = juce::Rectangle<float>(22.0f, 130.0f, (float)getWidth()-44.0f, 150.0f);
    g.setColour(juce::Colour(0xff090c12)); g.fillRoundedRectangle(area, 9.0f);
    g.setColour(juce::Colour(0xff303746)); g.drawRoundedRectangle(area, 9.0f, 1.0f);
    for (int i=1; i<16; ++i) {
        const float x=area.getX()+area.getWidth()*i/16.0f;
        g.setColour(i%4==0 ? juce::Colour(0xff343c4b) : juce::Colour(0xff1b202b));
        g.drawLine(x, area.getY()+4, x, area.getBottom()-4, 1.0f);
    }
    const int tm=(int)processor.parameters.getRawParameterValue("TIME_MODE")->load();
    const int gm=(int)processor.parameters.getRawParameterValue("GATE_MODE")->load();
    juce::Path p1, p2;
    for (int i=0;i<=200;++i) {
        const double ph=i/200.0;
        const float x=area.getX()+(float)ph*area.getWidth();
        const float gy=area.getBottom()-12.0f-TimeGlitchFXAudioProcessor::gateValue(gm,ph)*(area.getHeight()-24.0f);
        const float ty=area.getY()+12.0f+(float)juce::jlimit(0.0,1.0,TimeGlitchFXAudioProcessor::delayValue(tm,ph)*4.0)*(area.getHeight()-24.0f);
        if(i==0){p1.startNewSubPath(x,gy);p2.startNewSubPath(x,ty);} else {p1.lineTo(x,gy);p2.lineTo(x,ty);}
    }
    g.setColour(juce::Colour(0xffff9d3d)); g.strokePath(p1,juce::PathStrokeType(2.0f));
    g.setColour(juce::Colour(0xff00f5a0)); g.strokePath(p2,juce::PathStrokeType(2.2f));
    const float px=area.getX()+processor.playheadPhase.load()*area.getWidth();
    g.setColour(juce::Colours::white.withAlpha(0.8f)); g.drawLine(px,area.getY(),px,area.getBottom(),1.2f);
    g.setFont(juce::Font(10.0f,juce::Font::bold));
    g.setColour(juce::Colour(0xff00f5a0)); g.drawText("TIME OFFSET",area.getX()+10,area.getY()+5,100,14,juce::Justification::left);
    g.setColour(juce::Colour(0xffff9d3d)); g.drawText("GATE",area.getX()+115,area.getY()+5,60,14,juce::Justification::left);
}
void TimeGlitchFXAudioProcessorEditor::resized()
{
    const int half=(getWidth()-60)/2;
    timeLabel.setBounds(22,62,half,18); timeBox.setBounds(22,83,half,32);
    gateLabel.setBounds(38+half,62,half,18); gateBox.setBounds(38+half,83,half,32);
    juce::Slider* sliders[]={&cutoff,&resonance,&crush,&mix};
    juce::Label* labels[]={&cutoffLabel,&resonanceLabel,&crushLabel,&mixLabel};
    const int w=105, gap=(getWidth()-44-4*w)/3;
    for(int i=0;i<4;++i){const int x=22+i*(w+gap);labels[i]->setBounds(x,302,w,18);sliders[i]->setBounds(x,319,w,98);}
}
void TimeGlitchFXAudioProcessorEditor::timerCallback() { repaint(); }
