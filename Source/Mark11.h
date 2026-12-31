#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
namespace Fui {
inline void mark11(juce::Graphics& g,float x,float y,float size,bool compact){
    juce::Graphics::ScopedSaveState saved(g);
    g.addTransform(juce::AffineTransform::scale(size/36.f).translated(x,y));
    const auto amber=juce::Colour(0xffffca80),jade=juce::Colour(0xff88e7c7);
    constexpr float heights[]={4,9,15,10,6};
    for(int i=0;i<5;++i){
        float h=heights[i];
        g.setColour(amber.interpolatedWith(jade,i*.13f));
        g.fillRoundedRectangle(1.f+4.4f*i,18.f-h,3.f,h*2,1.5f);
    }
    auto dot=[&](float a,float b,float r){g.fillEllipse(a-r,b-r,r*2,r*2);};
    g.setColour(jade);dot(24,18,1.9f);dot(24,12,1.7f);dot(24,24,1.7f);
    dot(29,15,1.6f);dot(29,21,1.6f);dot(34,18,1.35f);
    if(!compact){dot(28,7,1.2f);dot(32,10,1.f);dot(29,28,1.f);dot(34,25,.9f);}
}
}
