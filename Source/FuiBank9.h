#pragma once
#include "FuiStore.h"
#include <array>
#include <atomic>
namespace Fui {
struct Channel9 {
    std::atomic<float> level{.65f}, pan{0.f};
    std::atomic<bool> enabled{false}, mute{false}, solo{false};
    float gainL=0,gainR=0;
    void save(Sound& s)const{
        s.params["@on9"]=enabled.load()?1.f:0.f;
        s.params["@mute9"]=mute.load()?1.f:0.f;
        s.params["@solo9"]=solo.load()?1.f:0.f;
        s.params["@pan9"]=(pan.load()+1.f)*.5f;
        s.params["@level9"]=level.load();
    }
    void restore(const Sound& s){
        auto read=[&](const char* key,float fallback){
            auto it=s.params.find(key);return it==s.params.end()?fallback:it->second;
        };
        enabled.store(read("@on9",1.f)>.5f);
        mute.store(read("@mute9",0.f)>.5f);
        solo.store(read("@solo9",0.f)>.5f);
        pan.store(2.f*read("@pan9",.5f)-1.f);
        level.store(read("@level9",1.f));
        gainL=gainR=0;
    }
    void mix(const float* l,const float* r,float* left,float* right,int n,bool anySolo,double hz,float weight=1.f) noexcept {
        float gain=enabled.load()&&!mute.load()&&(!anySolo||solo.load())?level.load():0.f;
        const float p=pan.load();
        const float a=weight*gain*std::sqrt(1.f-std::max(0.f,p));
        const float b=weight*gain*std::sqrt(1.f+std::min(0.f,p));
        const float k=float(1.-std::exp(-1./(.003*std::max(8000.,hz))));
        for(int i=0;i<n;++i){
            gainL+=k*(a-gainL);gainR+=k*(b-gainR);
            left[i]+=gainL*l[i];right[i]+=gainR*r[i];
        }
        if(a==0&&gainL<.000001f)gainL=0;
        if(b==0&&gainR<.000001f)gainR=0;
    }
};
using Bank9=std::array<Sound,4>;
inline Bytes header9(int focus){
    return {'F','U','I','9',1,(unsigned char)std::clamp(focus,0,3),0,0};
}
inline void append9(Bytes& b,const Sound& s){
    auto part=encode(s,false);
    for(int j=0;j<4;++j)b.push_back((part.size()>>(8*j))&255);
    b.insert(b.end(),part.begin(),part.end());
}
inline bool isBank9(const Bytes& b){return b.size()>=8 && std::memcmp(b.data(),"FUI9",4)==0;}
inline bool unpackBank9(const Bytes& b,Bank9& bank,int& selected){
    if(!isBank9(b)||b[4]!=1||b[5]>3||b[6]||b[7])return false;
    size_t i=8;
    for(auto& sound:bank){
        if(b.size()-i<4)return false;
        size_t length=0;
        for(int j=0;j<4;++j)length|=size_t(b[i++])<<(8*j);
        if(length<60||length>400000000||length>b.size()-i)return false;
        if(!decode(Bytes(b.begin()+i,b.begin()+i+length),false,sound))return false;
        i+=length;
    }
    selected=b[5];return i==b.size();
}
}
