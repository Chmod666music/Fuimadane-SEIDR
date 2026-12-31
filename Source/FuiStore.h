#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <map>
#include <algorithm>
namespace Fui {
struct Sound {
    int mode=3, note=-1, shape=0, first=0, last=0;
    bool automatic=true, fileMode=false;
    float seconds=4;
    double rate=0;
    std::string name;
    std::map<std::string,float> params;
    std::vector<float> left,right;
};
using Bytes=std::vector<unsigned char>;
inline unsigned digest(const Bytes& b,size_t n){
    unsigned v=2166136261u;
    for(size_t i=0;i<n;++i) v=(v^b[i])*16777619u;
    return v;
}
inline Bytes encode(const Sound& s,bool fx){
    Bytes b;
    auto raw=[&](const void* p,size_t n){if(n){auto a=static_cast<const unsigned char*>(p);b.insert(b.end(),a,a+n);}};
    auto put=[&](auto v){raw(&v,sizeof(v));};
    auto str=[&](const std::string& t){put(int(t.size()));raw(t.data(),t.size());};
    put(0x46554736);put(int(fx));put(s.mode);put(s.note);put(s.shape);put(s.first);put(s.last);
    put(int(s.automatic));put(int(s.fileMode));put(s.seconds);put(s.rate);str(s.name);
    put(int(s.params.size()));
    for(auto& p:s.params){str(p.first);put(p.second);}
    put(int(s.left.size()));
    for(auto* a:{&s.left,&s.right})raw(a->data(),a->size()*sizeof(float));
    put(digest(b,b.size()));
    return b;
}
inline bool decode(const Bytes& b,bool fx,Sound& result){
    if(b.size()<60 || b.size()>400000000) return false;
    size_t i=0, limit=b.size()-sizeof(unsigned);
    unsigned check=0;
    std::memcpy(&check,b.data()+limit,sizeof(check));
    if(check!=digest(b,limit))return false;
    auto take=[&](void* p,size_t n){if(n>limit-i)return false;if(n)std::memcpy(p,b.data()+i,n);i+=n;return true;};
    auto get=[&](auto& v){return take(&v,sizeof(v));};
    auto str=[&](std::string& t){int n;if(!get(n)||n<0||n>4096)return false;t.resize(n);return take(t.data(),n);};
    Sound s; int magic,type,autoFlag,file,count,n;
    if(!get(magic)||magic!=0x46554736||!get(type)||type!=int(fx)||!get(s.mode)||!get(s.note)||
       !get(s.shape)||!get(s.first)||!get(s.last)||!get(autoFlag)||!get(file)||!get(s.seconds)||
       !get(s.rate)||!str(s.name)||!get(count)||count<1||count>2048)return false;
    if(s.mode<0||s.mode>5||s.shape<0||s.shape>6||!(s.seconds>=.1f&&s.seconds<=30)||
       !(s.note==-1||(s.note>=36&&s.note<=84))||!std::isfinite(s.rate))return false;
    s.automatic=autoFlag!=0;s.fileMode=file!=0;
    for(int j=0;j<count;++j){std::string id;float v;
        if(!str(id)||!get(v)||!(v>=0&&v<=1)||!s.params.emplace(id,v).second)return false;}
    if(!get(n)||n<0||size_t(n)*2*sizeof(float)!=limit-i)return false;
    if(n){
        if(s.rate<4000||s.rate>768000||n>s.rate*60+1||s.first<0||s.last>n||s.last<=s.first)return false;
        for(auto* a:{&s.left,&s.right}){
            a->resize(n);
            if(!take(a->data(),n*sizeof(float)))return false;
            for(float v:*a)if(!(std::abs(v)<=1.01f))return false;
        }
    }else if(s.fileMode)return false;
    result=std::move(s);return true;
}
}
