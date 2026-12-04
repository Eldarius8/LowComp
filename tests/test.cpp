#include "../Source/DSP.h"
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <string>
using namespace lc;
struct P{float f=120,t=-24,r=4,m=0,x=100,i=0;};
void set(DSP& d,P p){d.set(p.f,p.t,p.r,p.m,p.x,p.i);}
int checks=0;
void near(std::string name,double actual,double expected,double tolerance){
 std::cout<<name<<": "<<actual<<"  (target "<<expected<<" +/- "<<tolerance<<")\n";
 if(!std::isfinite(actual)||std::abs(actual-expected)>tolerance)throw std::runtime_error(name);++checks;}
struct Result{double bass,top,gr;};
// Coherent single-bin amplitude measurement over the last second; two tones
// in the same buffer. Reuse DSP across steps to exercise knob smoothing.
Result measure(DSP& d,int sr,double hz,double amp=.5,double treble=.02){
 double re[2]{},im[2]{};float a[193],b[193];float* buf[]={a,b};
 for(int start=0;start<2*sr;){int len=std::min(193,2*sr-start);
 for(int j=0;j<len;++j){double p=2*pi*(start+j)/sr;a[j]=b[j]=float(amp*std::sin(hz*p)+treble*std::sin(3000*p));}
 d.process(buf,2,len);for(int j=0;j<len;++j){if(!std::isfinite(a[j])||a[j]!=b[j])throw std::runtime_error("finite/stereo");if(start+j<sr)continue;
 double p=2*pi*(start+j)/sr;int k=0;for(double f:{hz,3000.}){re[k]+=a[j]*std::cos(f*p);im[k]+=a[j]*std::sin(f*p);++k;}}
 start+=len;}
 auto db=[&](int k,double ref){return 20*std::log10(2*std::hypot(re[k],im[k])/(sr*ref));};return {db(0,amp),db(1,treble),d.reduction};}
int main(){try{std::cout<<std::fixed<<std::setprecision(3);
 for(int sr:{44100,48000,96000}){
 std::cout<<"Sample rate: "<<sr<<" Hz. Output values are dB changes.\n";
 P p;DSP d;set(d,p);d.prepare(sr);auto read=[&](){set(d,p);return measure(d,sr,30);};
 auto initial=read();near("1 default / 30 Hz",initial.bass,-13.5,1.2);
 p.t=-60;auto hard=read();near("1 threshold -60, 4:1",hard.bass,-40.5,4.5);
 p.r=8;auto harder=read();near("1 ratio 4 to 8, additional output attenuation",harder.bass-hard.bass,-5.,1.8);
 p.m=float(harder.gr);auto restored=read();near("1 makeup restores bass",restored.bass,0,.7);
 near("2 treble during restoration",restored.top,0,.08);
 p.m=0;auto noMU=read();p.m=12;auto mu=read();
 // At fc/4 the HP branch is not negligible after very deep compression.
 // Measure the gain staging further inside the passband at moderate GR.
 p.f=250;p.t=-24;p.m=0;noMU=read();p.m=12;mu=read();near("2 post-GR makeup bass delta",mu.bass-noMU.bass,12,.05);
 near("2 same buffer: treble delta",mu.top-noMU.top,0,.02);near("2 detector independent of makeup",mu.gr-noMU.gr,0,.01);
 p={120,0,4,0,100,0};set(d,p);d.prepare(sr);
 for(double gain:{-20.,0.,20.}){p.i=float(gain);set(d,p);auto y=measure(d,sr,30,.005);near("4 input "+std::to_string(int(gain))+" dB: bass",y.bass,gain,.35);near("4 treble",y.top,0,.01);}
 p.t=-30;p.i=0;set(d,p);auto baseline=measure(d,sr,30);p.i=12;set(d,p);auto driven=measure(d,sr,30);
 near("4 active 4:1: +12 input increases GR",driven.gr-baseline.gr,9,.05);near("4 active 4:1: output change",driven.bass-baseline.bass,3,.15);
 p.x=0;set(d,p);near("Mix 0: original magnitude",measure(d,sr,120).bass,0,.01);
 p.x=50;p.i=0;p.m=0;p.t=0;set(d,p);near("Mix 50: no crossover notch",measure(d,sr,120).bass,0,.01);
 p.f=0;p.x=100;p.i=20;p.m=60;set(d,p);near("0 Hz: bypass",measure(d,sr,30).bass,0,.01);
 // Measure the actual filters shared with the plugin, not a formula alone.
 Coeff cf;cf.tune(sr,120);double prev=0;
 for(int f:{30,60,120,240,480,960}){Split split;double l2=0,h2=0;
 for(int n=0;n<2*sr;++n){double lo,hi;split.tick(std::sin(2*pi*f*n/sr),cf,lo,hi);if(n>=sr){l2+=lo*lo;h2+=hi*hi;}}
 double u=std::tan(pi*f/sr)/std::tan(pi*120/sr),q=std::pow(u,4);double low=10*std::log10(2*l2/sr), high=10*std::log10(2*h2/sr);
 near("3 LP @"+std::to_string(f),low,-20*std::log10(1+q),.02);near("3 HP @"+std::to_string(f),high,20*std::log10(q/(1+q)),.02);
 if(f==960)near("3 LP octave 480 -> 960",low-prev,-24.08,.12);prev=low;}
 }
 std::cout<<"PASS: "<<checks<<" numeric assertions\n";
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
