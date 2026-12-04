#pragma once
#include <cmath>
#include <algorithm>
namespace lc {
constexpr double pi=3.14159265358979323846;
inline double dbGain(double d){return std::pow(10.,d/20.);}
// Topology-preserving-transform Butterworth sections. Both outputs use the
// same coefficient set; no near-DC subtraction of two nearly equal signals.
struct Coeff {double a=1,b=0,c=0;
 void tune(double sr,double hz){const double g=std::tan(pi*hz/sr); a=1/(1+g*(g+std::sqrt(2.)));b=g*a;c=g*b;}
};
struct Section {double s1=0,s2=0;
 void tick(double x,const Coeff& k,double& lo,double& hi){
  double v=x-s2, bp=k.a*s1+k.b*v; lo=s2+k.b*s1+k.c*v;
  s1=2*bp-s1;s2=2*lo-s2;hi=x-std::sqrt(2.)*bp-lo;
 }
};
struct Split {Section first,low,high;
 void tick(double x,const Coeff& k,double& l,double& h){double l1,h1,tmp;
 first.tick(x,k,l1,h1);low.tick(l1,k,l,tmp);high.tick(h1,k,tmp,h);}
};
class DSP {
 struct Controls {double f=120,t=-24,r=4,m=1,x=1,i=1;};
 Controls target,cur; Split split[2]; Coeff cf;
 double sr=48000,att=0,rel=0,step=0,env=0,prev=-1; unsigned index=0;
 void follow(double& v,double dest){v+=step*(dest-v); if(std::abs(dest-v)<1e-10)v=dest;}
public:
 float reduction=0;
 void set(float f,float t,float ratio,float makeup,float mix,float input=0){
 target={std::clamp(double(f),0.,250.),std::clamp(double(t),-60.,0.),ratio==2?2.:ratio==8?8.:4.,dbGain(std::clamp(double(makeup),0.,60.)),std::clamp(double(mix)/100.,0.,1.),dbGain(std::clamp(double(input),-20.,20.))};}
 void prepare(double rate){sr=rate>0?rate:48000;att=std::exp(-1/(.0003*sr));rel=std::exp(-1/(.080*sr));step=-std::expm1(-1/(.020*sr));cur=target;split[0]={};split[1]={};env=0;index=0;prev=-1;reduction=0;}
 void process(float*const* data,int channels,int count){channels=std::clamp(channels,0,2);double maxGR=0;
 for(int n=0;n<count;++n){follow(cur.f,target.f);follow(cur.i,target.i);follow(cur.r,target.r);follow(cur.t,target.t);follow(cur.m,target.m);follow(cur.x,target.x);
 if((index++&15u)==0 && cur.f!=prev){cf.tune(sr,std::min(sr*.45,std::max(.1,cur.f)));prev=cur.f;}
 double lo[2]{},hi[2]{},peak=0;
 for(int c=0;c<channels;++c){split[c].tick(data[c][n],cf,lo[c],hi[c]);peak=std::max(peak,std::abs(lo[c]*cur.i));}
 double k=peak>env?att:rel;env=k*env+(1-k)*peak;
 double over=std::max(0.,20*std::log10(std::max(env,1e-15))-cur.t);double gr=over*(1-1/cur.r);
 double gain=cur.i*dbGain(-gr)*cur.m;
 // Dry low and wet low have identical phase. The high branch is never gained.
 double lowGain=1+cur.x*(gain-1);double on=std::clamp(cur.f/.1,0.,1.);
 for(int c=0;c<channels;++c){double y=hi[c]+lo[c]*lowGain; data[c][n]=float(data[c][n]+on*(y-data[c][n]));}
 maxGR=std::max(maxGR,gr*on);
 }reduction=float(maxGR);}
};}
