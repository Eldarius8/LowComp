#include "../Source/DSP.h"
#include <vector>
#include <iostream>
#include <stdexcept>
void check(bool v,const char* msg) {if(!v) throw std::runtime_error(msg); std::cout<<"PASS: "<<msg<<'\n';}
double run(float freq,float threshold,float ratio,float makeup,float mix,double tone,float inputDb=0,double amplitude=0.5) {
 lc::DSP dsp; dsp.set(freq,threshold,ratio,makeup,mix,inputDb); dsp.prepare(48000);
 double in=0,out=0;
 for(int block=0;block<1500;++block) {
  float l[128],r[128],ref[128]; float* data[]={l,r};
  for(int i=0;i<128;++i) ref[i]=l[i]=r[i]=float(amplitude*std::sin(2*lc::pi*tone*(block*128+i)/48000));
  dsp.process(data,2,128);
  for(int i=0;i<128;++i) {
   if(!std::isfinite(l[i])||l[i]!=r[i]) throw std::runtime_error("stereo/finite");
   if(block>750) {in+=double(ref[i])*ref[i];out+=double(l[i])*l[i];}
  }
 }
 return 10*std::log10(out/in);
}
int main() {
 try {
  check(std::abs(run(120,0,4,0,100,80))<0.001,"unity without compression");
  check(std::abs(run(120,-30,8,0,0,50))<0.001,"Mix 0 is dry");
  check(std::abs(run(0,-30,8,0,100,50))<0.001,"0 Hz disables compression");
  check(std::abs(run(120,0,4,12,100,5000)-12)<0.01,"MakeUp +12 dB");
  double r2=run(250,-30,2,0,100,30),r4=run(250,-30,4,0,100,30),r8=run(250,-30,8,0,100,30);
  std::cout<<"30 Hz output change: "<<r2<<", "<<r4<<", "<<r8<<" dB\n";
  check(r2<-3&&r4<r2&&r8<r4,"2/4/8 ratios increase compression");
  check(std::abs(run(120,-30,8,0,100,5000))<0.1,"5 kHz substantially unaffected");
  check(std::isfinite(run(0.1f,-60,8,24,50,10)),"sub-Hz stability");
  check(std::abs(run(250,0,4,0,100,1,20,0.005)-20)<0.1,"Input +20 dB on low band");
  check(std::abs(run(250,0,4,0,100,1,-20,0.005)+20)<0.1,"Input -20 dB on low band");
  check(std::abs(run(120,0,4,0,100,5000,20,0.005))<0.01,"Input gain leaves high band unchanged");
  check(std::abs(run(120,-30,4,0,0,30,20))<0.001,"Input gain does not affect dry");
  check(std::abs(run(0,0,4,0,100,30,20))<0.001,"Input gain inactive at 0 Hz");
 } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
