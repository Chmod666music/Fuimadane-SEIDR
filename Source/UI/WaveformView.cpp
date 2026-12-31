#include "WaveformView.h"
#include "../Common/Parameters.h"

namespace GranularLab
{
    WaveformView::WaveformView(CircularAudioBuffer& buf, juce::AudioProcessorValueTreeState& state)
        : buffer(buf), apvts(state)
    {
        startTimerHz(30);
    }

    WaveformView::~WaveformView()
    {
        stopTimer();
    }


    void WaveformView::timerCallback(){repaint();}
    void WaveformView::mouseDown(const juce::MouseEvent& e){
        drag=0;
        if(!buffer.getFrozen())return;
        auto pair=buffer.limits(); start=pair.first;stop=pair.second;
        int w=getWidth();down=e.x;
        float dl=std::abs(start*w-e.x), dr=std::abs(stop*w-e.x);
        if(e.y<26)drag=e.x<w/2?1:2;
        else if(e.mods.isShiftDown()) {drag=1;down=int(start*w);}
        else if(e.mods.isRightButtonDown()){drag=2;down=int(stop*w);}
        else if(std::min(dl,dr)<11.f)drag=dl<=dr?1:2;
        else drag=3;
        mouseDrag(e);
    }
    void WaveformView::mouseDrag(const juce::MouseEvent& e){
        if(!buffer.getFrozen()||!drag)return;
        float w=float(std::max(1,getWidth()));
        float delta=(e.x-down)/w*(e.mods.isCtrlDown()?.1f:1.f);
        float gap=std::clamp(.005f/std::max(.005f,buffer.seconds.load()),.001f,1.f);
        if(drag==1)buffer.setLimits(std::min(start+delta,stop-gap),stop);
        if(drag==2)buffer.setLimits(start,std::max(start+gap,stop+delta));
        if(drag==3)if(auto* p=apvts.getParameter(ParamIDs::position))
            p->setValueNotifyingHost(std::clamp((e.x/w-start)/std::max(.001f,stop-start),0.f,1.f));
        repaint();
    }
    void WaveformView::paint(juce::Graphics& g){
        const int w=getWidth(),h=getHeight(),top=27;
        if(w<4||h<50)return;
        const float span=float(h-top-4);
        const auto mint=juce::Colour(0xff8ce1ce),gold=juce::Colour(0xffefbf7b);
        g.fillAll(juce::Colour(0xff10211f));
        const int n=buffer.capacity.load();
        if(n<1)return;
        const int used=std::clamp(buffer.shownCount.load(),0,n);
        const int oldest=(buffer.shownIndex.load()+n-used)%n;
        const bool frozen=buffer.getFrozen();
        auto [a,b]=buffer.limits();
        if(!frozen){a=0;b=1;}
        const float x1=a*w,x2=b*w;
        g.setColour(juce::Colour(0xff334a46));
        for(float c:{.25f,.75f})g.drawHorizontalLine(int(top+span*c),0.f,float(w));
        const int frames=frozen?used:n;
        for(int x=0;x<w && frames>0;++x){
            int first=int(std::int64_t(x)*frames/w);
            if(first>=used)break;
            int last=std::min(used-1,std::max(first,int(std::int64_t(x+1)*frames/w)-1));
            const int step=std::max(1,n/CircularAudioBuffer::bins);
            float l=0,r=0;
            for(int j=first;;j=std::min(last,j+step)){
                int slot=int(std::int64_t((oldest+j)%n)*CircularAudioBuffer::bins/n);
                l=std::max(l,buffer.peaksL[slot].load());
                r=std::max(r,buffer.peaksR[slot].load());
                if(j==last)break;
            }
            g.setColour(mint.interpolatedWith(gold,float(x)/w));
            auto bar=[&](float centre,float peak){
                float half=std::min(1.f,peak)*span*.23f;
                if(half>0)g.drawVerticalLine(x,centre-half,centre+half);
            };
            bar(top+span*.25f,l);bar(top+span*.75f,r);
        }
        g.setFont(juce::FontOptions(14.f,juce::Font::bold));
        if(!frozen){
            g.setColour(mint);
            g.drawText("LIVE INPUT    /    FREEZE to select a loop",9,0,w-18,25,juce::Justification::centredLeft);
            float x=float(used)*w/n;
            g.drawLine(x-1,top,x-1,h-2,2.f);
            return;
        }
        g.setColour(juce::Colour(0xb2071010));
        g.fillRect(0.f,float(top),x1,span);g.fillRect(x2,float(top),w-x2,span);
        float px=x1+(x2-x1)*buffer.cursor.load();
        float half=.5f*(x2-x1)*buffer.spread.load();
        float left=std::max(x1,px-half);
        g.setColour(juce::Colour(0x24ffffff));
        g.fillRect(left,float(top),std::max(0.f,std::min(x2,px+half)-left),span);
        g.setColour(juce::Colours::white);g.drawLine(px,top,px,h-3,1.8f);
        g.setColour(mint);g.drawLine(x1+1,top,x1+1,h-3,2.f);
        g.fillRect(x1,float(top),8.f,16.f);
        g.drawText(juce::String("START   ")+juce::String(a*buffer.seconds.load(),3)+" s",9,0,w/2-9,25,juce::Justification::centredLeft);
        g.setColour(gold);g.drawLine(x2-1,top,x2-1,h-3,2.f);
        g.fillRect(x2-8.f,float(h-20),8.f,16.f);
        g.drawText(juce::String("END   ")+juce::String(b*buffer.seconds.load(),3)+" s",w/2,0,w/2-9,25,juce::Justification::centredRight);
    }
}
