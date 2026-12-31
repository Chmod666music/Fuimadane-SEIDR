#pragma once
#include "FuiStore.h"
#include <atomic>
#include <array>
namespace Fui {
struct Master10 {
    std::atomic<float> x{.5f},y{.5f},db{-6.f},left{0},right{0},reduction{0};
    std::atomic<bool> morph{false},limiter{true},legacy{false},clip{false};
    float gain=-1, envelope=1;
    void save(Sound& s)const{
        auto& p=s.params;
        p["@mx"]=x.load();p["@my"]=y.load();p["@morph"]=morph.load();
        p["@db10"]=(db.load()+48.f)/54.f;p["@lim10"]=limiter.load();p["@v9"]=legacy.load();
    }
    void restore(const Sound& s){
        auto read=[&](const char* k,float def){auto it=s.params.find(k);return it==s.params.end()?def:it->second;};
        x=read("@mx",.5f);y=read("@my",.5f);morph=read("@morph",0)>.5f;
        db=54.f*read("@db10",42.f/54.f)-48.f;limiter=read("@lim10",1)>.5f;
        legacy=read("@v9",1)>.5f;
    }
    std::array<float,4> weights()const{
        if(!morph.load())return {1,1,1,1};
        float a=x.load(),b=y.load();
        return {std::sqrt((1-a)*(1-b)),std::sqrt(a*(1-b)),std::sqrt((1-a)*b),std::sqrt(a*b)};
    }
    static void peak(std::atomic<float>& meter,float v){
        float old=meter.load();
        while(old<v&&!meter.compare_exchange_weak(old,v)){}
    }
    static float colour(float v){return v>1.2f?1.f:v< -1.2f?-1.f:std::tanh(v);}
    void process(float* l,float* r,int n,double sr,float input){
        const float target=std::pow(10.f,db.load()*.05f);
        const float slew=float(1.-std::exp(-1./(.008*std::max(sr,8000.))));
        const float relax=float(1.-std::exp(-1./(.12*std::max(sr,8000.))));
        const bool limit=limiter.load(),v9=legacy.load();
        if(gain<0)gain=target;
        float pl=0,pr=0,gr=0;
        for(int i=0;i<n;++i){
            gain+=slew*(target-gain);
            float a=l[i]*input,b=r[i]*input;
            if(!std::isfinite(a))a=0;
            if(!std::isfinite(b))b=0;
            if(v9){a=colour(a);b=colour(b);}
            a*=gain;b*=gain;
            float m=std::max(std::abs(a),std::abs(b));
            constexpr float ceiling=.89125094f;
            float wanted=limit&&m>ceiling?ceiling/m:1.f;
            envelope=std::min(wanted,envelope+relax*(1.f-envelope));
            l[i]=a*envelope;r[i]=b*envelope;
            pl=std::max(pl,std::abs(l[i]));pr=std::max(pr,std::abs(r[i]));
            gr=std::max(gr,1.f-envelope);
        }
        peak(left,pl);peak(right,pr);peak(reduction,gr);
        if(pl>=1.f||pr>=1.f)clip=true;
    }
};
}
