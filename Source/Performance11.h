#pragma once
#include "FuiStore.h"
#include <atomic>
namespace Fui {
struct Performance11 {
    std::atomic<int> poly{16},grains{16},quality{1},sync{0};
    std::atomic<bool> eco{false},idle{true};
    std::atomic<float> host{0},hold{0};
    std::atomic<bool> frozen{false},match{true};
    std::atomic<int> locks{0};
    void profile(int id){
        if(id==1){eco=true;return;}
        if(id==2||id==3){
            poly=id==2?12:16;grains=id==2?8:16;quality=id==2?1:2;
        }
        eco=false;
    }
    int profileId()const{
        if(eco.load())return 1;
        if(poly==12&&grains==8&&quality==1)return 2;
        if(poly==16&&grains==16&&quality==2)return 3;
        return 4;
    }
    float makeup(float density,float ms)const noexcept{
        const int cap=limit();
        if(!match.load()||cap>=16)return 1.f;
        const float overlap=std::min(16.f,density*ms*.001f);
        return std::sqrt(std::clamp(overlap/float(cap),1.f,4.f));
    }
    int voices()const{return std::min(poly.load(),eco.load()?8:16);}
    int limit()const{return std::min(grains.load(),eco.load()?4:16);}
    int fps()const{return eco.load()||quality.load()==0?10:quality.load()==1?25:50;}
    static double period(int mode,double bpm,double freeTime)noexcept{
        constexpr double beats[]={0,.25,.5,1,2,4,8,16};
        if(mode<1||mode>7||!(bpm>0))return freeTime;
        return beats[mode]*60./bpm;
    }
    void save(Sound& s)const{
        auto& p=s.params;
        p["@stop12"]=frozen.load();p["@hold12"]=hold.load();p["@match12"]=match.load();p["@locks12"]=locks.load()/127.f;
        p["@sync11"]=sync.load()/7.f;p["@eco11"]=eco.load();p["@idle11"]=idle.load();
        p["@poly11"]=poly.load()/16.f;p["@grains11"]=grains.load()/16.f;p["@gfx11"]=quality.load()*.5f;
    }
    void restore(const Sound& s,bool global){
        auto value=[&](const char* k,int max,int fallback){
            auto it=s.params.find(k);return it==s.params.end()?fallback:int(std::lround(it->second*max));};
        sync=value("@sync11",7,0);
        locks=value("@locks12",127,0);
        hold=s.params.count("@hold12")?s.params.at("@hold12"):0.f;
        frozen=value("@stop12",1,0)!=0;
        if(!global)return;
        match=value("@match12",1,1)!=0;
        auto cap=[](int v){return v==2||v==4||v==8||v==12?v:16;};
        poly=cap(value("@poly11",16,16));grains=cap(value("@grains11",16,16));
        quality=value("@gfx11",2,1);idle=value("@idle11",1,1)!=0;eco=value("@eco11",1,0)!=0;
    }
};
}
