#include "../Source/Dsp.h"
#include <cstdio>
#include <functional>
static std::vector<float> run(double sr,const kb::Params&p){
  kb::Chain c; c.prepare(sr); std::vector<float> l((size_t)sr),r;
  for(size_t i=0;i<l.size();++i) l[i]=.5f*std::sin(kb::TAU*440.f*i/(float)sr);
  r=l; for(size_t i=0;i<l.size();i+=256) c.process(&l[i],&r[i],(int)std::min<size_t>(256,l.size()-i),p);
  return l; }
int main(){
  int fail=0;
  std::function<void(kb::Params&)> fx[]={[](auto&p){p.pitch=7;},[](auto&p){p.key=3;},[](auto&p){p.filter=200;},
   [](auto&p){p.reverb=1;},[](auto&p){p.delay=1;},[](auto&p){p.chorus=1;},[](auto&p){p.dist=1;},[](auto&p){p.phaser=1;}};
  const char*n[]={"pitch","key","filter","reverb","delay","chorus","distortion","phaser"};
  for(double sr:{44100.,48000.,88200.,96000.}){
    auto dry=run(sr,{});
    for(int i=0;i<8;++i){ kb::Params p; fx[i](p); auto o=run(sr,p); float diff=0; bool ok=true;
      for(size_t s=0;s<o.size();++s){ ok&=std::isfinite(o[s])&&std::abs(o[s])<=4; diff+=std::abs(o[s]-dry[s]); }
      ok&=diff/o.size()>.001f; fail+=!ok; printf("%.0f %-10s %s\n",sr,n[i],ok?"OK":"FALLO"); }
    kb::Params m; m.mix=0; m.dist=1; bool same=run(sr,m)==run(sr,{}); fail+=!same; printf("%.0f mix=0      %s\n",sr,same?"OK":"FALLO");
  }
  printf("fallos: %d\n",fail); return fail; }
