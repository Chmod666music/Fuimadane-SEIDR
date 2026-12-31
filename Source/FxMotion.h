#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
namespace GranularSynthLab {
struct GrainMotion {
    double phase=0, start=0, target=0;
    unsigned seed=18593, revision=0;
    int previous=-1;
    float anchor=-1;
    double nextPoint() noexcept {
        seed=1664525u*seed+1013904223u;
        return (seed>>8)/16777216.0;
    }
    float tick(int mode, float pos, unsigned rev, double seconds, double period) noexcept {
        if (previous!=mode || revision!=rev || anchor!=pos) {
            previous=mode; revision=rev; anchor=pos;
            phase=mode>=4 ? 0.0 : (mode==2 ? 1.0-pos : pos);
            start=pos; target=nextPoint();
        }
        if (!mode) return pos;
        phase+=seconds/std::max(0.1,period);
        double cycle=mode==3 ? 2.0 : 1.0;
        if (phase>=cycle) {
            phase=std::fmod(phase,cycle);
            if(mode>=4){start=target;target=nextPoint();}
        }
        double x=phase;
        if(mode==2) x=1-phase;
        if(mode==3) x=1-std::abs(phase-1);
        if(mode==4) x=start;
        if(mode==5) x=start+(target-start)*phase*phase*(3-2*phase);
        return static_cast<float>(std::clamp(x,0.0,0.999999));
    }
};
// Bounded, multi-window YIN analysis on the file loading thread only.
inline int estimateRoot(const std::vector<float>& left,const std::vector<float>& right,double sr) {
    if(sr<4000 || sr>768000 || !std::isfinite(sr)) return -1;
    int step=std::max(1,int(sr/12000.0));
    double hz=sr/step;
    int limit=int(hz/60.0)+2, win=int(hz*0.055), size=win+limit+1;
    int frames=int(std::min(left.size(),right.size()))/step;
    if(frames<size) return -1;
    std::array<int,128> votes{};
    std::vector<double> x(size), d(limit+1);
    int valid=0, best=0;
    for(int k=0;k<7;++k) {
        int begin=int((frames-size)*(k+0.35)/7.0);
        double eL=0,eR=0;
        for(int i=0;i<size;++i){
            int n=(begin+i)*step;
            eL+=left[n]*left[n]; eR+=right[n]*right[n];
        }
        const auto& channel=eL>=eR?left:right;
        double mean=0, energy=0;
        for(int i=0;i<size;++i){
            double v=0;
            for(int j=0;j<step;++j) v+=channel[(begin+i)*step+j];
            x[i]=v/step; mean+=x[i]; energy+=x[i]*x[i];
        }
        if(!(energy-mean*mean/size>size*0.00001)) continue;
        ++valid;
        double sum=0;
        d[0]=1;
        for(int lag=1;lag<=limit;++lag){
            double diff=0;
            for(int i=0;i<win;++i){double a=x[i]-x[i+lag];diff+=a*a;}
            sum+=diff; d[lag]=sum>1e-14 ? diff*lag/sum : 1;
        }
        for(int lag=2;lag<limit;++lag){
            if(!(d[lag]<0.14 && d[lag]<=d[lag-1] && d[lag]<d[lag+1])) continue;
            double den=d[lag-1]+d[lag+1]-2*d[lag];
            double t=lag+0.5*(d[lag-1]-d[lag+1])/den;
            int note=int(std::lround(69+12*std::log2(hz/(440*t))));
            if(note>=36 && note<=84 && ++votes[note]>votes[best]) best=note;
            break;
        }
    }
    return votes[best]>=3 && votes[best]*3>=valid*2 ? best : -1;
}
}
