#include <juce_audio_utils/juce_audio_utils.h>
#include "Dsp.h"
using APVTS=juce::AudioProcessorValueTreeState;
static const char* IDS[]={"pitch","key","bpm","mix","filter","reverb","delay","chorus","dist","phaser"};
static const char* NAMES[]={"PITCH","KEY","BPM","MIX","FILTER","REVERB","DELAY","CHORUS","DISTORTION","PHASER"};
static APVTS::ParameterLayout layout(){
  APVTS::ParameterLayout l;
  const float mn[]={-12,0,60,0,20,0,0,0,0,0}, mx[]={12,11,200,1,20000,1,1,1,1,1}, df[]={0,0,128,1,20000,0,0,0,0,0},
              st[]={.01f,1,.01f,.001f,1,.001f,.001f,.001f,.001f,.001f};
  for(int i=0;i<10;++i){ juce::NormalisableRange<float> r(mn[i],mx[i],st[i]); if(i==4) r.setSkewForCentre(1000);
    l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{IDS[i],1},NAMES[i],r,df[i])); }
  return l; }
class Proc : public juce::AudioProcessor {
public:
  APVTS state{*this,nullptr,"KOBLACK",layout()};
  std::atomic<float> peak{0};
  kb::Chain chain;
  Proc():AudioProcessor(BusesProperties().withInput("In",juce::AudioChannelSet::stereo()).withOutput("Out",juce::AudioChannelSet::stereo())){}
  void prepareToPlay(double sr,int) override { chain.prepare(sr); }
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout&b) const override {
    return b.getMainInputChannelSet()==juce::AudioChannelSet::stereo() && b.getMainOutputChannelSet()==juce::AudioChannelSet::stereo(); }
  void processBlock(juce::AudioBuffer<float>&buf,juce::MidiBuffer&midi) override {
    juce::ScopedNoDenormals nd;
    for(const auto meta:midi){ auto m=meta.getMessage(); // CC 20-29 = las 10 perillas
      if(m.isController()){ int i=m.getControllerNumber()-20;
        if(i>=0&&i<10) state.getParameter(IDS[i])->setValueNotifyingHost(m.getControllerValue()/127.f); } }
    float v[10]; for(int i=0;i<10;++i) v[i]=state.getRawParameterValue(IDS[i])->load();
    kb::Params p{v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9]};
    if(auto*h=getPlayHead()) if(auto pos=h->getPosition()) if(auto b=pos->getBpm()) p.bpm=(float)*b;
    if(buf.getNumChannels()<2) return;
    chain.process(buf.getWritePointer(0),buf.getWritePointer(1),buf.getNumSamples(),p);
    peak=buf.getMagnitude(0,buf.getNumSamples()); }
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override {return true;}
  const juce::String getName() const override {return "KOBLACK PRODUCE";}
  bool acceptsMidi() const override {return true;}
  bool producesMidi() const override {return false;}
  double getTailLengthSeconds() const override {return 8;}
  int getNumPrograms() override {return 1;}
  int getCurrentProgram() override {return 0;}
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override {return {};}
  void changeProgramName(int,const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&d) override { if(auto x=state.copyState().createXml()) copyXmlToBinary(*x,d); }
  void setStateInformation(const void*d,int n) override {
    if(auto x=getXmlFromBinary(d,n)) if(x->hasTagName("KOBLACK")) state.replaceState(juce::ValueTree::fromXml(*x)); }
};
struct Look : juce::LookAndFeel_V4 {
  Look(){ setColour(juce::Slider::textBoxTextColourId,juce::Colours::white);
    setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
    setColour(juce::TextButton::buttonColourId,juce::Colour(0xff3a0208)); }
  void drawRotarySlider(juce::Graphics&g,int x,int y,int w,int h,float pos,float a0,float a1,juce::Slider&) override {
    auto b=juce::Rectangle<int>(x,y,w,h).toFloat(); float r=juce::jmin(b.getWidth(),b.getHeight())*.5f-5;
    auto c=b.getCentre(); float a=a0+pos*(a1-a0);
    juce::Path arc; arc.addCentredArc(c.x,c.y,r+2,r+2,0,a0,a,true);
    g.setColour(juce::Colour(0x55ff0a1e)); g.strokePath(arc,juce::PathStrokeType(7));
    g.setColour(juce::Colour(0xffff1a2b)); g.strokePath(arc,juce::PathStrokeType(2.5f));
    g.setGradientFill({juce::Colour(0xff8a8a90),c.x-r,c.y-r,juce::Colour(0xff08080a),c.x+r*.5f,c.y+r*.5f,true});
    g.fillEllipse(c.x-r*.78f,c.y-r*.78f,r*1.56f,r*1.56f);
    g.setColour(juce::Colours::white); g.drawLine({c.getPointOnCircumference(r*.3f,a),c.getPointOnCircumference(r*.72f,a)},2.5f); }
};
class Editor : public juce::AudioProcessorEditor, private juce::Timer {
  Proc&proc; Look look; juce::Slider k[10]; std::unique_ptr<APVTS::SliderAttachment> att[10];
  juce::TextButton magic{juce::String::fromUTF8("\xe2\x88\x9e  MAGIC")}; float level=0;
public:
  explicit Editor(Proc&p):AudioProcessorEditor(p),proc(p){
    setLookAndFeel(&look);
    for(int i=0;i<10;++i){ k[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
      k[i].setTextBoxStyle(juce::Slider::TextBoxBelow,false,80,18); addAndMakeVisible(k[i]);
      att[i]=std::make_unique<APVTS::SliderAttachment>(proc.state,IDS[i],k[i]); }
    addAndMakeVisible(magic);
    magic.onClick=[this]{ auto&r=juce::Random::getSystemRandom(); // variacion aleatoria de efectos
      for(int i=4;i<10;++i){ auto*q=proc.state.getParameter(IDS[i]);
        float v=i==4? .5f+.5f*r.nextFloat() : r.nextFloat()*.6f;
        q->beginChangeGesture(); q->setValueNotifyingHost(v); q->endChangeGesture(); } };
    setResizable(true,true); setResizeLimits(800,400,1600,800); setSize(1000,500); startTimerHz(30); }
  ~Editor() override { setLookAndFeel(nullptr); }
  void timerCallback() override { level=juce::jmax(proc.peak.exchange(0),level*.85f); repaint(); }
  void paint(juce::Graphics&g) override {
    auto b=getLocalBounds().toFloat(); float W=b.getWidth(),H=b.getHeight();
    g.setGradientFill({juce::Colour(0xff2a0206),W/2,0,juce::Colours::black,W/2,H*.7f,false}); g.fillAll();
    g.setColour(juce::Colour(0xffff1a2b)); g.drawRoundedRectangle(b.reduced(6),12,3);
    g.drawRoundedRectangle(b.reduced(14).withTrimmedTop(H*.25f).withHeight(H*.35f),10,1.5f);
    g.setColour(juce::Colours::white); g.setFont(juce::FontOptions(H*.11f,juce::Font::bold|juce::Font::italic));
    g.drawText("KOBLACK",0,(int)(H*.03f),(int)W,(int)(H*.11f),juce::Justification::centred);
    g.setColour(juce::Colour(0xffff1a2b)); g.setFont(juce::FontOptions(H*.07f,juce::Font::bold|juce::Font::italic));
    g.drawText("PRODUCE",0,(int)(H*.13f),(int)W,(int)(H*.08f),juce::Justification::centred);
    g.setColour(juce::Colours::white); g.setFont(juce::FontOptions(14.f));
    for(int i=0;i<10;++i) g.drawText(NAMES[i],k[i].getX(),k[i].getBottom(),k[i].getWidth(),20,juce::Justification::centred);
    for(int i=0;i<60;++i){ g.setColour(i/60.f<level?juce::Colour(i>50?0xffffb020:0xffff1a2b):juce::Colour(0xff2a080c));
      g.fillRect(W*.1f+i*W*.8f/60,H*.88f,W*.8f/60-3,H*.05f); } }
  void resized() override { int W=getWidth(),H=getHeight(),w=(W-40)/10;
    for(int i=0;i<10;++i) k[i].setBounds(20+i*w,(int)(H*.29f),w,(int)(H*.24f));
    magic.setBounds(W/2-90,(int)(H*.66f),180,(int)(H*.14f)); }
};
juce::AudioProcessorEditor* Proc::createEditor(){ return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new Proc(); }
