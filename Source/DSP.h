#pragma once
#include <algorithm>
#include <cmath>
namespace lc {
constexpr double pi=3.14159265358979323846;
inline double dbGain(double x) { return std::pow(10.0,x/20.0); }
struct LP {
 double b0=0,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 void clear() { z1=z2=0; }
 void tune(double sr,double hz) {
  const double w=2*pi*hz/sr, c=std::cos(w), al=std::sin(w)/std::sqrt(2.0), a=1+al;
  b0=(1-c)*0.5/a; b1=(1-c)/a; b2=b0; a1=-2*c/a; a2=(1-al)/a;
 }
 double tick(double x) { const double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return y; }
};
class DSP {
 double sr=48000, a=0,r=0, smooth=0,env=0,fc=120,th=-24,ratio=4,mu=1,mix=1;
 double tf=120,tt=-24,tr=4,tm=1,tx=1;
 double input=1,targetInput=1;
 LP lp[2][2];
 unsigned counter=0;
public:
 float reduction=0;
 void prepare(double rate) {
  sr=rate>0?rate:48000;
  a=std::exp(-1.0/(0.0003*sr)); r=std::exp(-1.0/(0.080*sr));
  smooth=1-std::exp(-1.0/(0.020*sr));
  input=targetInput; fc=tf; th=tt; ratio=tr; mu=tm; mix=tx; env=0; reduction=0; counter=0;
  for(auto& ch:lp) for(auto& f:ch) { f.clear(); f.tune(sr,std::max(0.1,fc)); }
 }
 void set(float f,float threshold,float rat,float makeup,float percent,float inputDb=0) {
  targetInput=dbGain(std::clamp(double(inputDb),-20.0,20.0));
  tf=std::clamp(double(f),0.0,250.0); tt=std::clamp(double(threshold),-60.0,0.0);
  tr=rat==2?2:rat==8?8:4; tm=dbGain(std::clamp(double(makeup),0.0,24.0));
  tx=std::clamp(double(percent)/100.0,0.0,1.0);
 }
 void process(float*const* data,int channels,int count) {
  channels=std::clamp(channels,0,2); double peakGR=0;
  for(int i=0;i<count;++i) {
   fc+=smooth*(tf-fc); th+=smooth*(tt-th); ratio+=smooth*(tr-ratio);
   input+=smooth*(targetInput-input);
   mu+=smooth*(tm-mu); mix+=smooth*(tx-mix);
   // Control-rate coefficient update; double precision also below 20 Hz.
   if((counter++ & 15u)==0) for(auto& ch:lp) for(auto& f:ch) f.tune(sr,std::max(0.1,fc));
   double low[2]={},peak=0;
   for(int c=0;c<channels;++c) {
    low[c]=lp[c][1].tick(lp[c][0].tick(data[c][i]));
    // Fade the processed band to zero as cutoff reaches 0 Hz.
    low[c]*=std::clamp(fc,0.0,1.0);
    peak=std::max(peak,std::abs(low[c]*input));
   }
   const double k=peak>env?a:r; env=k*env+(1-k)*peak;
   const double gr=std::max(0.0,20*std::log10(std::max(env,1e-12))-th)*(1-1/ratio);
   peakGR=std::max(peakGR,gr); const double g=dbGain(-gr);
   for(int c=0;c<channels;++c) {
    const double dry=data[c][i];
    // Complementary residual: high = input - low. No phase mismatch in Mix.
    const double wet=(dry+(input*g-1)*low[c])*mu;
    data[c][i]=float(dry+mix*(wet-dry));
   }
  }
  reduction=float(peakGR);
 }
};
}
