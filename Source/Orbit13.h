#pragma once
#include "FuiStore.h"
#include <atomic>
#include <array>
namespace Fui {
struct Orbit13 {
    static constexpr int N=600;
    std::array<std::atomic<float>,N> xs{},ys{};
    std::atomic<int> length{0},cmd{0},state{0},learn{0},ccX{-1},ccY{-1};
    std::atomic<float> progress{0};
    double elapsed=0;
    float lastX=-1,lastY=-1;
    void control(int cc,float v,float& x,float& y,bool& active){
        if(cc<0||cc>119||cc==64)return;
        int which=learn.exchange(0);
        if(which==1){ccX=cc;if(ccY==cc)ccY=-1;}
        if(which==2){ccY=cc;if(ccX==cc)ccX=-1;}
        if(cc==ccX.load()){x=v;active=true;}
        if(cc==ccY.load()){y=v;active=true;}
    }
    std::atomic<int> shape{0},speed{2},beats{0};
    std::atomic<bool> reverse{false},ping{false},smooth{false},trigger{false};
    int count14()const{return shape.load()?240:length.load();}
    static float noise14(unsigned i){
        unsigned z=(i+11u)*0x9e3779b9u;
        z=(z^(z>>16))*0x7feb352du;z=(z^(z>>15))*0x846ca68bu;
        return float((z^(z>>16))&65535u)/65535.f;
    }
    void position14(double t,float& x,float& y)const noexcept{
        t=std::clamp(t,0.,1.);
        const auto mode=shape.load();
        const double a=t*6.283185307179586;
        if(mode==1){x=float(.5+.445*std::cos(a));y=float(.5+.445*std::sin(a));return;}
        if(mode==2){x=float(.5+.45*std::sin(a));y=float(.5+.34*std::sin(2*a));return;}
        if(mode==3){
            const double r=.045+.405*(1.-std::abs(2*t-1));
            x=float(.5+r*std::cos(6*a));y=float(.5+r*std::sin(6*a));return;
        }
        if(mode==4){
            double f=t*24;int i=int(f);float u=float(f-i);u=u*u*(3-2*u);
            auto walk=[&](int off){return .045f+.91f*((1-u)*noise14(off+i%24)+u*noise14(off+(i+1)%24));};
            x=walk(0);y=walk(32);return;
        }
        auto n=length.load();if(n<2){x=y=.5f;return;}
        const bool bounce=ping.load();
        double v=t*(bounce?n-1:n);int i=int(v);float frac=float(v-i);
        auto index=[&](int k){return bounce?std::clamp(k,0,n-1):((k%n)+n)%n;};
        const bool soften=smooth.load();
        auto read=[&](const auto& data,int j){
            if(!soften)return data[index(j)].load();
            return (data[index(j-2)].load()+4*data[index(j-1)].load()+6*data[index(j)].load()
                    +4*data[index(j+1)].load()+data[index(j+2)].load())/16.f;
        };
        x=read(xs,i)*(1-frac)+read(xs,i+1)*frac;
        y=read(ys,i)*(1-frac)+read(ys,i+1)*frac;
    }
    void tick(float& x,float& y,double seconds,double bpm=0,bool note=false) noexcept {
        int action=cmd.exchange(0);
        if(action){
            elapsed=0;progress=0;
            if(action==1||action==4){length=0;shape=0;}
            state=action==1?1:(action==2&&count14()>1?2:0);
        }
        int n=count14();
        if(state==1){
            n=length.load();
            while(n<N&&double(n)<=elapsed){xs[n]=x;ys[n]=y;++n;}
            length.store(n);progress=float(n)/N;
            elapsed+=seconds*30.;
            if(n>=N){state=2;elapsed=0;}
        }else if(state==2&&n>1){
            if(note&&trigger.load())elapsed=0.;
            constexpr double rates[]={.25,.5,1,2,4};
            int sync=beats.load();
            double period=sync&&bpm>0?60.*(1<<sync)/bpm:double(n)/30.;
            const bool bounce=ping.load();
            elapsed=std::fmod(elapsed,bounce?2.:1.);
            double t=bounce?1.-std::abs(1.-elapsed):elapsed;
            if(reverse.load())t=1.-t;
            position14(t,x,y);progress=float(t);
            elapsed+=seconds*rates[speed.load()]/std::max(.001,period);
        }
    }
    void save(Sound& s)const{
        int n=length.load();auto& p=s.params;
        p["@shape14"]=shape.load()/4.f;p["@beats14"]=beats.load()/5.f;p["@rate14"]=speed.load()/4.f;
        p["@rev14"]=reverse.load();p["@ping14"]=ping.load();p["@smooth14"]=smooth.load();p["@key14"]=trigger.load();
        p["@points13"]=float(n)/N;p["@loop13"]=state.load()==2;
        p["@ccx13"]=float(ccX.load()+1)/128;p["@ccy13"]=float(ccY.load()+1)/128;
        for(int i=0;i<n;++i){p["@x13_"+std::to_string(i)]=xs[i];p["@y13_"+std::to_string(i)]=ys[i];}
    }
    void restore(const Sound& s){
        auto read=[&](const std::string& k){auto it=s.params.find(k);return it==s.params.end()?0.f:it->second;};
        int n=std::clamp(int(std::lround(read("@points13")*N)),0,N);
        state=0;length=0;cmd=0;learn=0;elapsed=0;progress=0;
        ccX=int(std::lround(read("@ccx13")*128))-1;ccY=int(std::lround(read("@ccy13")*128))-1;
        for(int i=0;i<n;++i){xs[i]=read("@x13_"+std::to_string(i));ys[i]=read("@y13_"+std::to_string(i));}
        shape=int(std::lround(4*read("@shape14")));beats=int(std::lround(5*read("@beats14")));
        speed=s.params.count("@rate14")?int(std::lround(4*read("@rate14"))):2;
        reverse=read("@rev14")>.5f;ping=read("@ping14")>.5f;smooth=read("@smooth14")>.5f;trigger=read("@key14")>.5f;
        length=n;state=count14()>1&&read("@loop13")>.5f?2:0;
    }
};
}
