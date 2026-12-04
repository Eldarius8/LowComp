#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "DSP.h"
class Processor;
class Editor : public juce::AudioProcessorEditor, private juce::Timer {
 Processor& p;
 juce::Slider knobs[6]; juce::Label labels[6], meter;
 using Attach=juce::AudioProcessorValueTreeState::SliderAttachment;
 std::unique_ptr<Attach> attachments[6];
 void timerCallback() override;
public:
 explicit Editor(Processor&);
 void paint(juce::Graphics& g) override {
  g.fillAll(juce::Colour(0xff171d25)); g.setColour(juce::Colours::white);
  g.setFont(24.0f); g.drawText("LOWCOMP",20,12,240,32,juce::Justification::left);
  g.setFont(13.0f); g.drawText("Low-band compressor | Attack 0.3 ms | Release 80 ms",20,48,540,22,juce::Justification::left);
 }
};
class Processor : public juce::AudioProcessor {
 lc::DSP dsp;
 std::atomic<float>* raw[6]{};
 static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
  using namespace juce;
  AudioProcessorValueTreeState::ParameterLayout l;
  l.add(std::make_unique<AudioParameterFloat>(ParameterID{"freq",1},"Frequency",NormalisableRange<float>(0,250,0.1f),120));
  l.add(std::make_unique<AudioParameterFloat>(ParameterID{"threshold",1},"Threshold",NormalisableRange<float>(-60,0,0.1f),-24));
  l.add(std::make_unique<AudioParameterChoice>(ParameterID{"ratio",1},"Ratio",StringArray{"2:1","4:1","8:1"},1));
  l.add(std::make_unique<AudioParameterFloat>(ParameterID{"makeup",1},"MakeUp",NormalisableRange<float>(0,24,0.1f),0));
  l.add(std::make_unique<AudioParameterFloat>(ParameterID{"mix",1},"Mix",NormalisableRange<float>(0,100,0.1f),100));
  // Append to keep existing parameter order and IDs unchanged.
  l.add(std::make_unique<AudioParameterFloat>(ParameterID{"input",1},"Input Gain",NormalisableRange<float>(-20,20,0.1f),0));
  return l;
 }
 void update() {
  const float ratios[]={2,4,8};
  dsp.set(raw[0]->load(),raw[1]->load(),ratios[juce::jlimit(0,2,int(raw[2]->load()))],raw[3]->load(),raw[4]->load(),raw[5]->load());
 }
public:
 juce::AudioProcessorValueTreeState state;
 std::atomic<float> gr{0};
 Processor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"LowCompState",layout()) {
  const char* ids[]={"freq","threshold","ratio","makeup","mix","input"};
  for(int i=0;i<6;++i) raw[i]=state.getRawParameterValue(ids[i]);
 }
 const juce::String getName() const override {return "LowComp";}
 void prepareToPlay(double rate,int) override {update(); dsp.prepare(rate);}
 void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout& l) const override {
  const auto out=l.getMainOutputChannelSet();
  return (out==juce::AudioChannelSet::mono()||out==juce::AudioChannelSet::stereo())&&out==l.getMainInputChannelSet();
 }
 void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& m) override {
  juce::ScopedNoDenormals guard; m.clear(); update();
  dsp.process(b.getArrayOfWritePointers(),b.getNumChannels(),b.getNumSamples()); gr.store(dsp.reduction);
 }
 bool acceptsMidi() const override {return false;}
 bool producesMidi() const override {return false;}
 double getTailLengthSeconds() const override {return 0;}
 bool hasEditor() const override {return true;}
 juce::AudioProcessorEditor* createEditor() override {return new Editor(*this);}
 int getNumPrograms() override {return 1;} int getCurrentProgram() override {return 0;}
 void setCurrentProgram(int) override {} const juce::String getProgramName(int) override {return {};}
 void changeProgramName(int,const juce::String&) override {}
 void getStateInformation(juce::MemoryBlock& b) override {auto xml=state.copyState().createXml(); copyXmlToBinary(*xml,b);}
 void setStateInformation(const void* d,int n) override {
  if(auto xml=getXmlFromBinary(d,n)) if(xml->hasTagName(state.state.getType())) {
   auto restored=juce::ValueTree::fromXml(*xml);
   bool hasInput=false;
   for(int i=0;i<restored.getNumChildren();++i)
    if(restored.getChild(i).getProperty("id").toString()=="input") hasInput=true;
   if(!hasInput) {
    juce::ValueTree param("PARAM"); param.setProperty("id","input",nullptr);
    param.setProperty("value",0.0f,nullptr); restored.addChild(param,-1,nullptr);
   }
   state.replaceState(restored);
  }
 }
};
Editor::Editor(Processor& proc):AudioProcessorEditor(proc),p(proc) {
 setSize(780,250);
 const char* ids[]={"input","freq","threshold","ratio","makeup","mix"};
 const char* names[]={"Input Gain (dB)","Frequency (Hz)","Threshold (dB)","Ratio","MakeUp (dB)","Mix (%)"};
 for(int i=0;i<6;++i) {
  auto& s=knobs[i]; s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,100,24);
  s.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff57c8e5));
  addAndMakeVisible(s); s.setBounds(15+i*126,108,116,130);
  labels[i].setText(names[i],juce::dontSendNotification);
  labels[i].setJustificationType(juce::Justification::centred);
  labels[i].setBounds(15+i*126,83,116,22); addAndMakeVisible(labels[i]);
  attachments[i]=std::make_unique<Attach>(p.state,ids[i],s);
  if(i==0) { s.setDoubleClickReturnValue(true,0.0); s.setTextValueSuffix(" dB"); }
 }
 meter.setBounds(550,15,210,28); addAndMakeVisible(meter);
 startTimerHz(30);
}
void Editor::timerCallback() {meter.setText("Gain reduction: "+juce::String(p.gr.load(),1)+" dB",juce::dontSendNotification);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {return new Processor();}
