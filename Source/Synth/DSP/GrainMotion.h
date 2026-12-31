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
        phase+=seconds/std::max(0.0001,period);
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
struct AudioEdges {int first,last;};
inline AudioEdges audibleEdges(const std::vector<float>& l,const std::vector<float>& r,double sr){
    int n=int(std::min(l.size(),r.size()));
    if(n<9||!(sr>=4000 && sr<=768000))return {0,n};
    auto level=[&](int i){return std::max(std::abs(l[i]),std::abs(r[i]));};
    float peak=0.f;
    for(int i=0;i<n;++i)peak=std::max(peak,level(i));
    if(peak<1.e-6f)return {0,n};
    const float gate=peak*.001f; // -60 dB from peak
    int a=0,z=n;
    while(a<n && level(a)<gate)++a;
    while(z>a && level(z-1)<gate)--z;
    if(z<=a)return {0,n};
    return {std::max(0,a-int(sr*.012)),std::min(n,z+int(sr*.025))};
}
// Bounded, multi-window YIN analysis on the file loading thread only.
inline int estimateRoot(const std::vector<float>& left,const std::vector<float>& right,double sr) {
    if(sr<4000 || sr>768000 || !std::isfinite(sr)) return -1;
    int step=std::max(1,int(sr/12000.0));
    double hz=sr/step;
    auto zone=audibleEdges(left,right,sr);
    int offset=zone.first;
    int limit=int(hz/60.0)+2;
    int available=(zone.last-offset)/step;
    int win=std::min(int(hz*.050),available-limit-2);
    if(win<hz*.019)return -1;
    int size=win+limit+1;
    int frames=available;
    if(frames<size) return -1;
    std::array<int,128> votes{};
    std::vector<double> x(size), d(limit+1);
    int valid=0, best=0;
    // Focus on the sounding part of a decaying note, ignoring long quiet tails.
    double loud=0;
    for(int i=zone.first;i<zone.last;i+=step)
        loud=std::max(loud,double(std::max(std::abs(left[i]),std::abs(right[i]))));
    int tail=zone.last;
    while(tail>offset+size*step && std::max(std::abs(left[tail-1]),std::abs(right[tail-1]))<loud*.025)--tail;
    frames=std::max(size,(tail-offset)/step);
    for(int k=0;k<7;++k) {
        double u=(k+.55)/7.5; int begin=int((frames-size)*u*(.5+.5*u));
        double eL=0,eR=0;
        for(int i=0;i<size;++i){
            int n=offset+(begin+i)*step;
            eL+=left[n]*left[n]; eR+=right[n]*right[n];
        }
        const auto& channel=eL>=eR?left:right;
        double mean=0, energy=0;
        for(int i=0;i<size;++i){
            double v=0;
            for(int j=0;j<step;++j) v+=channel[offset+(begin+i)*step+j];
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
            if(!(d[lag]<0.18 && d[lag]<=d[lag-1] && d[lag]<d[lag+1])) continue;
            double den=d[lag-1]+d[lag+1]-2*d[lag];
            double t=lag+0.5*(d[lag-1]-d[lag+1])/den;
            // A strong second harmonic can make the half-period look convincing.
            if(lag>22 && lag*2+1<limit && d[lag]>.035){
                int j=lag*2;
                for(int q=j-1;q<=2*lag+1;++q)if(d[q]<d[j])j=q;
                if(d[j]<.2*d[lag])t=j;
            }
            int note=int(std::lround(69+12*std::log2(hz/(440*t))));
            if(note>=36 && note<=84 && ++votes[note]>votes[best]) best=note;
            break;
        }
    }
    return votes[best]>=3 && votes[best]*3>=valid*2 ? best : -1;
}
}
