#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
namespace kb {
constexpr float TAU=6.2831853f;
struct Params { float pitch=0,key=0,bpm=128,mix=1,filter=20000,reverb=0,delay=0,chorus=0,dist=0,phaser=0; };
struct Line {
  std::vector<float> b; int w=0;
  void init(int n){b.assign((size_t)n,0.f);w=0;}
  void push(float x){b[(size_t)w]=x; if(++w>=(int)b.size())w=0;}
  float read(float d) const { int n=(int)b.size(); float p=w-d; while(p<0)p+=n;
    int i=(int)p; float f=p-i; return b[(size_t)(i%n)]*(1-f)+b[(size_t)((i+1)%n)]*f; }
};
struct Channel {
  Line pit,cho,del,comb[4],ap[2]; float damp[4]{},lp1=0,lp2=0,apz[4]{},fb=0;
};
class Chain {
  float sr=44100,ph=0,lfoC=0,lfoP=0,cut=20000,dt=0; Channel ch[2];
public:
  void prepare(double s){ sr=(float)s; ph=lfoC=lfoP=0; cut=20000; dt=0;
    const float cs[4]={.0297f,.0371f,.0411f,.0437f};
    for(int c=0;c<2;++c){ auto&k=ch[c]; k=Channel();
      k.pit.init((int)(sr*.1f)); k.cho.init((int)(sr*.05f)); k.del.init((int)(sr*2.f));
      for(int i=0;i<4;++i) k.comb[i].init((int)(sr*cs[i])+c*23);
      k.ap[0].init((int)(sr*.005f)+c*7); k.ap[1].init((int)(sr*.0017f)+c*5);} }
  void process(float*L,float*R,int n,const Params&p){
    float* io[2]={L,R};
    float semi=p.pitch+p.key, ratio=std::pow(2.f,semi/12.f), win=sr*.05f;
    float target=std::min(p.filter,sr*.45f);
    float dtT=std::min(60.f/std::max(p.bpm,20.f)*.75f*sr, sr*1.99f); /* corchea con puntillo */
    if(dt==0)dt=dtT;
    for(int s=0;s<n;++s){
      cut+=.002f*(target-cut); dt+=.0005f*(dtT-dt);
      float g=1-std::exp(-TAU*cut/sr);
      ph+=(1-ratio)/win; ph-=std::floor(ph);
      lfoC+=.8f/sr; lfoC-=std::floor(lfoC); lfoP+=.35f/sr; lfoP-=std::floor(lfoP);
      for(int c=0;c<2;++c){ if(!io[c])continue; auto&k=ch[c];
        float dry=io[c][s], x=dry;
        k.pit.push(x);
        if(std::abs(semi)>.01f){ float a=ph, b=std::fmod(ph+.5f,1.f);
          x=k.pit.read(1+a*win)*std::sin(TAU*.5f*a)*std::sin(TAU*.5f*a)
           +k.pit.read(1+b*win)*std::sin(TAU*.5f*b)*std::sin(TAU*.5f*b); }
        if(p.dist>0){ float d=1+p.dist*20; x+=p.dist*(std::tanh(x*d)/std::tanh(d)-x); }
        if(p.filter<19999){ k.lp1+=g*(x-k.lp1); k.lp2+=g*(k.lp1-k.lp2); x=k.lp2; }
        k.cho.push(x);
        x+=p.chorus*.7f*(k.cho.read(sr*(.012f+.004f*std::sin(TAU*(lfoC+c*.25f))))-x*.3f);
        if(p.phaser>0){ float f=300*std::pow(8.f,.5f+.5f*std::sin(TAU*lfoP));
          float t=std::tan(3.14159265f*f/sr), a=(t-1)/(t+1), y=x+k.fb*.5f;
          for(float&z:k.apz){ float o=a*y+z; z=y-a*o; y=o; }
          k.fb=y; x+=p.phaser*(.5f*(x+y)-x); }
        float echo=k.del.read(dt); k.del.push(x+echo*.45f); x+=p.delay*echo;
        if(p.reverb>0){ float sum=0;
          for(int i=0;i<4;++i){ float o=k.comb[i].read((float)k.comb[i].b.size()-1);
            k.damp[i]+=.6f*(o-k.damp[i]); k.comb[i].push(x+k.damp[i]*.82f); sum+=o; }
          sum*=.25f;
          for(auto&a:k.ap){ float o=a.read((float)a.b.size()-1), v=sum+o*.5f; a.push(v); sum=o-v*.5f; }
          x+=p.reverb*sum; }
        float out=dry+p.mix*(x-dry);
        io[c][s]=std::isfinite(out)?std::clamp(out,-4.f,4.f):0.f;
      }
    }
  }
};
}
