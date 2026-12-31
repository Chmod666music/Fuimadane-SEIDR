#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "SynthProcessor.h"
#include "../Mark11.h"
#include "../FuiPanel.h"
#include "UI/SynthPresetBar.h"
#include "UI/SynthSourcePanel.h"
#include "UI/SynthWaveformView.h"
#include "UI/SynthParticleView.h"
#include "UI/SynthADSRPanel.h"
#include "UI/XYPad.h"
#include "UI/EffectsPanel.h"
#include "UI/ModulationPanel.h"
#include "UI/CustomLookAndFeel.h"

namespace GranularSynthLab
{
    class LayerView9 : public juce::Component,
                        public juce::Timer
    {
    public:
        explicit LayerView9(SynthProcessor& processor);
        ~LayerView9() override;

        void paint(juce::Graphics& g) override;
        void resized() override;
        void timerCallback() override;

    private:
        SynthProcessor& processor;
        GranularLab::CustomLookAndFeel customLookAndFeel;

        // Header
        SynthPresetBar presetBar;
        juce::TextButton panicBtn12{"PANIC"},browser12{"BROWSE"},freeze12{"FREEZE"},dice12{"VARY"};
        void variation12();
        void browse12();
        std::array<float,7> before12{};
        bool canUndo12=false;
        unsigned undoRev12=0,undoLoad12=0;
        int undoMask12=0;
        Fui::Panel<SynthProcessor,false> files { processor.master() };
        unsigned seen9=0,nameSeen14=0;
        void syncTitle14(){
            auto revision=processor.master().nameRev14.load();
            if(nameSeen14==revision)return;
            nameSeen14=revision;
            auto title=processor.name14();
            if(title.isNotEmpty())presetBar.showUser(title);
        }
        void visibilityChanged() override{if(isVisible())syncTitle14();}

        // Audio Source
        SynthSourcePanel sourcePanel;
        juce::ComboBox scanChoice,clock11;juce::Label duration11;
        juce::Slider scanPeriod;
        juce::Label scanLabel, timeLabel, pitchLabel;
        juce::ToggleButton autoPitch { "AUTO ROOT" };
        int shownNote = -999;
        juce::ToggleButton trimOnLoad{"AUTO TRIM"};
        juce::TextButton trimAgain{"TRIM NOW"};
        juce::Label fadeLabel;
        juce::Slider fadeSlider;

        // Waveform & Particles
        SynthWaveformView waveformView;
        unsigned displayedRevision = 0;
        float displayedPosition = -1.0f, displayedSpray = -1.0f;
        SynthParticleView particleView;

        // XY Pad & ADSR
        GranularLab::XYPad xyPad;
        SynthADSRPanel adsrPanel;

        // Granular knobs
        juce::Slider sizeSlider;
        juce::Slider densitySlider;
        juce::Slider spraySlider;
        juce::Slider pitchRandSlider;
        juce::Slider panRandSlider;
        juce::Slider reverseSlider;
        juce::ComboBox windowShapeCombo;

        juce::Label sizeLabel      { {}, "SIZE" };
        juce::Label densityLabel   { {}, "DENSITY" };
        juce::Label sprayLabel     { {}, "SPRAY" };
        juce::Label pitchRandLabel { {}, "PITCH RND" };
        juce::Label panRandLabel   { {}, "PAN SPREAD" };
        juce::Label reverseLabel   { {}, "REVERSE" };
        juce::Label windowLabel    { {}, "WINDOW" };

        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sizeAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> densityAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sprayAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchRandAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> panRandAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverseAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> windowShapeAttach;

        // Effects & Modulation Tabs
        juce::TextButton btnTabFX { "EFFECTS" };
        juce::TextButton btnTabMod { "MODULATION" };
        GranularLab::EffectsPanel effectsPanel;
        GranularLab::ModulationPanel modulationPanel;

        // Virtual Keyboard
        juce::MidiKeyboardComponent keyboardComponent;

        void setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& suffix);
        void switchTab(bool showFX);

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LayerView9)
    };

    class Meters10 final : public juce::Component {
        Fui::Master10& o;
        float a=0,b=0,gr=0;
    public:
        explicit Meters10(Fui::Master10& m):o(m){}
        void tick(){
            a=std::max(a*.91f,o.left.exchange(0));b=std::max(b*.91f,o.right.exchange(0));
            gr=std::max(gr*.92f,o.reduction.exchange(0));repaint();
        }
        void mouseDown(const juce::MouseEvent&) override{o.clip=false;}
        void paint(juce::Graphics& g) override{
            auto area=getLocalBounds();
            auto flag=area.removeFromRight(48);
            g.setFont(13.f);
            g.setColour(juce::Colour(o.clip.load()?0xffd6453b:gr>.001f?0xff936123:0xff25473f));
            g.fillRoundedRectangle(flag.toFloat(),4.f);
            g.setColour(juce::Colours::white);
            g.drawText(o.clip.load()?"CLIP":gr>.001f?"GR":"OUT",flag,juce::Justification::centred);
            auto bar=[&](juce::Rectangle<int> r,float val,const char* text){
                g.setColour(juce::Colours::white);g.drawText(text,r.removeFromLeft(14),juce::Justification::centred);
                r.reduce(2,3);
                g.setColour(juce::Colour(0xff263c36));g.fillRect(r);
                g.setColour(juce::Colour(val>=1?0xffef665a:val>.7f?0xffefc47b:0xff83e4c7));
                g.fillRect(r.removeFromLeft(int(r.getWidth()*std::clamp(1.f+juce::Decibels::gainToDecibels(val)/48.f,0.f,1.f))));
            };
            bar(area.removeFromTop(getHeight()/2),a,"L");bar(area,b,"R");
        }
    };
    class Pad10 final : public juce::Component {
        SynthProcessor& owner13;
        Fui::Master10& o;
        juce::Rectangle<float> box()const{return getLocalBounds().toFloat().reduced(22.f);}
    public:
        explicit Pad10(SynthProcessor& p):owner13(p),o(p.output10){}
        void mouseDown(const juce::MouseEvent& e) override{
            if(owner13.orbit.state==2)owner13.orbit.cmd=3;
            owner13.axes13(true);mouseDrag(e);
        }
        void mouseUp(const juce::MouseEvent&) override{owner13.axes13(false);}
        void mouseDrag(const juce::MouseEvent& e) override{
            auto q=box();
            float ax=std::clamp((e.position.x-q.getX())/q.getWidth(),0.f,1.f);
            float ay=std::clamp((e.position.y-q.getY())/q.getHeight(),0.f,1.f);
            owner13.point13(ax,ay);repaint();
        }
        void paint(juce::Graphics& g) override{
            auto q=box();
            g.setColour(juce::Colour(0xff0a1716));g.fillRoundedRectangle(q,7.f);
            g.setColour(juce::Colour(0xff30514b));
            for(int i=1;i<8;i++){
                float xx=q.getX()+q.getWidth()*i/8,yy=q.getY()+q.getHeight()*i/8;
                g.drawLine(xx,q.getY(),xx,q.getBottom());g.drawLine(q.getX(),yy,q.getRight(),yy);
            }
            auto& trace=owner13.orbit;
            int n=trace.count14();
            if(n>1){
                juce::Path path;
                for(int i=0;i<n;++i){
                    float ax,ay;trace.position14(double(i)/(trace.shape.load()||trace.ping.load()?n-1:n),ax,ay);
                    float px=q.getX()+q.getWidth()*ax,py=q.getY()+q.getHeight()*ay;
                    if(i==0)path.startNewSubPath(px,py);else path.lineTo(px,py);
                }
                g.setColour(juce::Colour(0x99f4bb71));g.strokePath(path,juce::PathStrokeType(1.6f));
            }
            float x=q.getX()+q.getWidth()*o.x.load(),y=q.getY()+q.getHeight()*o.y.load();
            auto c=juce::Colour(o.morph.load()?0xff91e4c6:0xff778682);
            g.setColour(c.withAlpha(.2f));g.fillEllipse(x-22,y-22,44,44);
            g.setColour(c);g.fillEllipse(x-7,y-7,14,14);
            g.setFont(18.f);
            for(int i=0;i<4;i++){
                g.setColour(juce::Colour(0xffffce89));
                g.drawText(juce::String("ABCD").substring(i,i+1),i%2?getWidth()-22:0,i<2?0:getHeight()-24,22,24,juce::Justification::centred);
            }
        }
    };
    class Mixer10 final : public juce::Component {
        SynthProcessor& root;
        Pad10 pad;
        juce::TextButton motionBtn{"MOTION"};
        void menu14(){
            auto& o=root.orbit;
            juce::PopupMenu menu,speeds,sync;
            menu.addSectionHeader("XY Motion Designer");
            const juce::StringArray shapes{"My recording","Circle","Infinity","Spiral","Random Walk"};
            for(int i=0;i<5;++i)menu.addItem(i+1,shapes[i],o.state!=1&&(i!=0||o.length>1),o.shape==i);
            menu.addSeparator();
            const juce::StringArray rates{"0.25x","0.5x","1x","2x","4x"};
            for(int i=0;i<5;++i)speeds.addItem(i+10,rates[i],true,o.speed==i);
            sync.addItem(20,"Free",true,o.beats==0);
            for(int i=1;i<=5;++i)sync.addItem(i+20,juce::String(1<<i)+" beats",true,o.beats==i);
            menu.addSubMenu("Speed",speeds);
            menu.addSubMenu("Tempo sync",sync);
            menu.addItem(31,"Reverse",true,o.reverse.load());
            menu.addItem(32,"Ping Pong",true,o.ping.load());
            menu.addItem(33,"Smooth recording",o.shape==0,o.smooth.load());
            menu.addItem(34,"Restart on note",true,o.trigger.load());
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&motionBtn),
                [self=juce::Component::SafePointer<Mixer10>(this)](int id){
                    if(!self||id<=0)return;
                    auto& t=self->root.orbit;
                    if(id<=5&&t.state!=1){t.shape=id-1;self->root.output10.morph=true;t.cmd=2;}
                    else if(id>=10&&id<=14)t.speed=id-10;
                    else if(id>=20&&id<=25)t.beats=id-20;
                    else if(id==31)t.reverse=!t.reverse.load();
                    else if(id==32)t.ping=!t.ping.load();
                    else if(id==33)t.smooth=!t.smooth.load();
                    else if(id==34)t.trigger=!t.trigger.load();
                });
        }

        juce::TextButton mode13{"LAYER FX"},rec13{"REC"},play13{"LOOP"},clear13{"CLR"},midi13{"MIDI"};
        juce::ComboBox scenes13;
        void apply13(int id){
            if(id<1||id>3)return;
            for(int i=0;i<4;i++){
                auto& u=root.layer(i);
                if(!u.usingFile())continue;
                auto set=[&](juce::String key,float val){
                    if(auto* param=u.getAPVTS().getParameter(key)){
                        param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(val));param->endChangeGesture();
                    }
                };
                const int modes[]={3,5,4,2};
                u.perf11.frozen=false;u.scanMode=modes[(i+id-1)%4];
                u.perf11.sync=id==1?4+i%3:id==2?1+i:5+i%3;
                set(ParamIDs::grainSize,id==1?155.f+20*i:id==2?48.f+8*i:265.f+15*i);
                set(ParamIDs::density,id==1?18.f:id==2?32.f:13.f);
                set(ParamIDs::spray,id==1?.11f:id==2?.04f:.32f);
                set(ParamIDs::panRand,.22f+i*.12f);
                u.space13=id==1?.38f:id==2?.08f:.58f;
                u.echo13=id==2?.38f:.1f;u.dark13=id==3?.51f:.14f;u.drive13=id==3?.18f:0.f;
            }
        }
        void midiMenu13(){
            juce::PopupMenu menu;
            auto& o=root.orbit;
            auto cc=[](int n){return n<0?juce::String("unassigned"):juce::String("CC ")+juce::String(n);};
            menu.addItem(1,juce::String("Learn X  /  ")+cc(o.ccX.load()));
            menu.addItem(2,juce::String("Learn Y  /  ")+cc(o.ccY.load()));
            menu.addItem(3,"Cancel learn");menu.addItem(4,"Clear both assignments");
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&midi13),
                [self=juce::Component::SafePointer<Mixer10>(this)](int id){
                if(!self||!id)return;
                auto& orbit=self->root.orbit;
                orbit.learn=id<3?id:0;
                if(id==4){orbit.ccX=-1;orbit.ccY=-1;}
            });
        }
        juce::ComboBox voices11,grains11,gfx11;
        bool manual12=false;unsigned config12=0;juce::ComboBox profile12;juce::TextButton match12{"MATCH"},idle11{"SMART IDLE"};
        juce::Label cpu11;
        juce::Rectangle<int> work11()const{return body().withTrimmedTop(46);}
        struct Row {
            juce::TextButton on{"ON"},mute{"MUTE"},solo{"SOLO"},copy{"COPY"},paste{"PASTE"};
            juce::Slider vol,pan,tune;std::array<juce::Slider,4> fx;
        };
        std::array<Row,4> rows;
        juce::TextButton morph{"XY MORPH"},centre{"CENTRE"},tone{"V9 TONE"};
        std::unique_ptr<Fui::Sound> copied;
        int from=-1;
        void button(juce::TextButton& b,bool toggle=true,juce::uint32 colour=0xff266c5c){
            b.setClickingTogglesState(toggle);
            b.setColour(juce::TextButton::buttonOnColourId,juce::Colour(colour));
            addAndMakeVisible(b);
        }
        void slider(juce::Slider& s,int low){
            s.setSliderStyle(juce::Slider::LinearHorizontal);
            s.setRange(low,100,1);s.setDoubleClickReturnValue(true,low==0?100:0);
            s.setTextBoxStyle(juce::Slider::TextBoxRight,false,48,23);
            s.setColour(juce::Slider::thumbColourId,juce::Colour(0xff91e4c6));
            addAndMakeVisible(s);
        }
        juce::Rectangle<int> body()const{return getLocalBounds().reduced(16);}
        int side()const{return std::clamp(getWidth()/3,280,490);}
        juce::Rectangle<int> strip(int i)const{
            auto q=work11();q.removeFromRight(side()+18);q.removeFromTop(34);
            int h=q.getHeight()/4;
            return q.withY(q.getY()+h*i).withHeight(h-6);
        }
    public:
        explicit Mixer10(SynthProcessor& p):root(p),pad(p){
            button(match12);button(idle11);
            profile12.addItemList(juce::StringArray{"ECO","Balanced","Ultra","Manual"},1);
            addAndMakeVisible(profile12);
            profile12.onChange=[this]{manual12=profile12.getSelectedId()==4;root.perf11.profile(profile12.getSelectedId());tick();};
            match12.onClick=[this]{root.perf11.match=match12.getToggleState();};
            idle11.onClick=[this]{root.perf11.idle=idle11.getToggleState();};
            for(int n:{2,4,8,12,16}){
                voices11.addItem(juce::String(n)+" voices / layer",n);
                grains11.addItem(juce::String(n)+" grains / voice",n);
            }
            gfx11.addItemList(juce::StringArray{"GFX Low","GFX Normal","GFX High"},1);
            for(auto* c:{&voices11,&grains11,&gfx11})addAndMakeVisible(*c);
            voices11.onChange=[this]{root.perf11.poly=voices11.getSelectedId();};
            grains11.onChange=[this]{root.perf11.grains=grains11.getSelectedId();};
            gfx11.onChange=[this]{root.perf11.quality=gfx11.getSelectedId()-1;};
            addAndMakeVisible(cpu11);cpu11.setColour(juce::Label::textColourId,juce::Colour(0xff9bebcf));
            button(motionBtn,false);motionBtn.onClick=[this]{menu14();};button(mode13);button(rec13,false,0xff963f39);button(play13,false);button(clear13,false);button(midi13,false);
            mode13.onClick=[this]{resized();repaint();};
            midi13.onClick=[this]{midiMenu13();};
            rec13.onClick=[this]{root.output10.morph=true;root.orbit.cmd=root.orbit.state==1?2:1;};
            play13.onClick=[this]{root.output10.morph=true;root.orbit.cmd=root.orbit.state==2?3:2;};
            clear13.onClick=[this]{
                if(root.orbit.shape.load()!=0){
                    root.orbit.cmd=3;root.orbit.shape=0;
                }else root.orbit.cmd=4;
            };
            scenes13.addItemList(juce::StringArray{"Fjord Choir","Rune Pulse","Night Mist"},1);
            scenes13.setTextWhenNothingSelected("Vocal scenes");
            scenes13.onChange=[this]{apply13(scenes13.getSelectedId());scenes13.setSelectedId(0,juce::dontSendNotification);};
            addAndMakeVisible(scenes13);
            addAndMakeVisible(pad);button(morph);button(centre,false);button(tone);
            morph.onClick=[this]{root.output10.morph=morph.getToggleState();};
            centre.onClick=[this]{if(root.orbit.state==2)root.orbit.cmd=3;root.axes13(true);root.point13(.5f,.5f);root.axes13(false);};
            tone.onClick=[this]{root.output10.legacy=tone.getToggleState();};
            for(int i=0;i<4;i++){
                auto& r=rows[i];
                button(r.on);button(r.mute,true,0xff963f39);button(r.solo,true,0xff865427);
                button(r.copy,false);button(r.paste,false);
                slider(r.vol,0);slider(r.pan,-100);slider(r.tune,-100);
                for(int j=0;j<4;++j){
                    auto& s=r.fx[j];slider(s,0);s.setDoubleClickReturnValue(true,0);
                    s.setTextBoxStyle(juce::Slider::TextBoxRight,false,32,22);
                    s.onValueChange=[this,i,j]{
                        auto& u=root.layer(i);
                        std::atomic<float>* v[]={&u.dark13,&u.echo13,&u.space13,&u.drive13};
                        v[j]->store(float(rows[i].fx[j].getValue()*.01));
                    };
                }
                r.vol.setTextValueSuffix("%");
                r.on.onClick=[this,i]{auto& c=root.layer(i).channel9;c.enabled=rows[i].on.getToggleState();if(!c.enabled.load())c.solo=false;};
                r.mute.onClick=[this,i]{auto& c=root.layer(i).channel9;c.mute=rows[i].mute.getToggleState();if(c.mute.load())c.solo=false;};
                r.solo.onClick=[this,i]{auto& c=root.layer(i).channel9;c.solo=rows[i].solo.getToggleState();if(c.solo.load()){c.enabled=true;c.mute=false;}};
                r.vol.onValueChange=[this,i]{root.layer(i).channel9.level=float(rows[i].vol.getValue()*.01);};
                r.pan.onValueChange=[this,i]{root.layer(i).channel9.pan=float(rows[i].pan.getValue()*.01);};
                r.tune.onValueChange=[this,i]{auto* param=root.layer(i).getAPVTS().getParameter(ParamIDs::fineTune);
                    if(param)param->setValueNotifyingHost(param->convertTo0to1(float(rows[i].tune.getValue())));};
                r.copy.onClick=[this,i]{copied=std::make_unique<Fui::Sound>(root.layer(i).capture9(false));from=i;tick();};
                r.paste.onClick=[this,i]{if(copied&&i!=from){root.layer(i).paste10(*copied);tick();}};
            }
        }
        void tick(){
            auto state=[](juce::TextButton& b,bool t){b.setToggleState(t,juce::dontSendNotification);};
            auto& perf=root.perf11;
            if(config12!=root.loaded9.load()){config12=root.loaded9.load();manual12=false;}
            profile12.setSelectedId(manual12?4:perf.profileId(),juce::dontSendNotification);state(match12,perf.match.load());state(idle11,perf.idle.load());
            voices11.setSelectedId(perf.voices(),juce::dontSendNotification);
            grains11.setSelectedId(perf.limit(),juce::dontSendNotification);
            gfx11.setSelectedId(perf.eco.load()?1:1+perf.quality.load(),juce::dontSendNotification);
            for(auto* c:{&voices11,&grains11,&gfx11})c->setEnabled(!perf.eco.load());
            auto bpm=perf.host.load();
            cpu11.setText(bpm>0?juce::String(bpm,1)+" BPM":"Free clock",juce::dontSendNotification);
            auto& o=root.orbit;
            state(rec13,o.state==1);state(play13,o.state==2);
            rec13.setButtonText(o.state==1?"END":"REC");
            midi13.setButtonText(o.learn==1?"CC X?":o.learn==2?"CC Y?":"MIDI");
            play13.setEnabled(o.count14()>1);
            state(morph,root.output10.morph.load());state(tone,root.output10.legacy.load());
            for(int i=0;i<4;i++){
                auto& r=rows[i];auto& u=root.layer(i);auto& ch=u.channel9;
                state(r.on,ch.enabled.load());state(r.solo,ch.solo.load());state(r.mute,ch.mute.load());
                r.paste.setEnabled(copied&&from!=i);
                r.copy.setButtonText(i==from?"SOURCE":"COPY");
                auto sync=[](juce::Slider& s,double v){if(!s.isMouseButtonDown()&&!s.hasKeyboardFocus(true))s.setValue(v,juce::dontSendNotification);};
                sync(r.fx[0],100.*u.dark13.load());sync(r.fx[1],100.*u.echo13.load());
                sync(r.fx[2],100.*u.space13.load());sync(r.fx[3],100.*u.drive13.load());
                sync(r.vol,100.*ch.level.load());sync(r.pan,100.*ch.pan.load());
                sync(r.tune,u.getAPVTS().getRawParameterValue(ParamIDs::fineTune)->load());
            }
            repaint();
        }
        void resized() override{
            auto right=work11().removeFromRight(side());
            auto head=body().removeFromTop(34);
            profile12.setBounds(head.removeFromLeft(116).reduced(2,0));
            match12.setBounds(head.removeFromLeft(79).reduced(2,0));
            idle11.setBounds(head.removeFromLeft(126).reduced(2,0));
            voices11.setBounds(head.removeFromLeft(153).reduced(4,0));
            grains11.setBounds(head.removeFromLeft(158).reduced(4,0));
            gfx11.setBounds(head.removeFromLeft(131).reduced(4,0));
            cpu11.setBounds(head.reduced(6,0));
            auto buttons=right.removeFromTop(34);int w=buttons.getWidth()/3;
            for(auto* b:{&morph,&centre,&tone})b->setBounds(buttons.removeFromLeft(w).reduced(2,1));
            auto footer14=right.removeFromBottom(36);
            motionBtn.setBounds(footer14.removeFromLeft(88).reduced(1,3));
            auto transport=right.removeFromBottom(32);int tw=transport.getWidth()/4;
            for(auto* b:{&rec13,&play13,&clear13,&midi13})b->setBounds(transport.removeFromLeft(tw).reduced(1,1));
            pad.setBounds(right.reduced(2,3));
            auto tools=work11().removeFromTop(31);tools.removeFromRight(side()+18);
            scenes13.setBounds(tools.removeFromRight(157).reduced(2,1));
            mode13.setBounds(tools.removeFromRight(106).reduced(3,1));
            for(int i=0;i<4;i++){
                auto q=strip(i).reduced(10,4);auto& r=rows[i];
                auto top=q.removeFromTop(30);
                for(auto* b:{&r.paste,&r.copy,&r.solo,&r.mute,&r.on})b->setBounds(top.removeFromRight(62).reduced(2,1));
                auto line=q.withSizeKeepingCentre(q.getWidth(),32);int col=line.getWidth()/3;
                auto lineFx=line;
                for(auto* s:{&r.vol,&r.pan,&r.tune}){
                    s->setVisible(!mode13.getToggleState());s->setBounds(line.removeFromLeft(col).withTrimmedLeft(46).reduced(2,0));
                }
                int fw=lineFx.getWidth()/4;
                for(auto& s:r.fx){s.setVisible(mode13.getToggleState());s.setBounds(lineFx.removeFromLeft(fw).withTrimmedLeft(46).reduced(1,0));}
            }
        }
        void paint(juce::Graphics& g) override{
            g.fillAll(juce::Colour(0xff0d1917));
            auto gold=juce::Colour(0xffedc489),mint=juce::Colour(0xff8ce1ce);
            g.setColour(gold);g.setFont(17.f);
            Fui::mark11(g,float(work11().getX()),float(work11().getY()+2),26.f,true);g.drawText("LAYER MIXER",work11().removeFromTop(30).withTrimmedLeft(33),juce::Justification::centredLeft);
            auto right=work11().removeFromRight(side());
            g.setFont(14.f);g.setColour(mint);
            const auto& m=root.orbit;
            const char* names14[]={"Recorded","Circle","Infinity","Spiral","Random Walk"};
            const char* rate14[]={"0.25x","0.5x","1x","2x","4x"};
            juce::String summary=juce::String(names14[m.shape.load()])+"   "+rate14[m.speed.load()];
            int beats=m.beats.load();
            if(beats>0)summary+="   "+juce::String(1<<beats)+" beats";
            if(m.state==1)summary="REC  "+juce::String(m.length.load()/30.,1)+" / 20 s";
            else if(m.count14()<2)summary="Choose a path or REC";
            g.drawText(summary,right.removeFromBottom(36).withTrimmedLeft(91),juce::Justification::centred);
            for(int i=0;i<4;i++){
                auto box=strip(i);
                g.setColour(juce::Colour(i==root.selected9.load()?0xff21463f:0xff192e2a));g.fillRoundedRectangle(box.toFloat(),7.f);
                auto q=box.reduced(10,4);auto top=q.removeFromTop(30);top.removeFromRight(310);
                g.setColour(gold);g.setFont(18.f);g.drawText(juce::String("ABCD").substring(i,i+1),top.removeFromLeft(26),juce::Justification::centredLeft);
                g.setColour(mint);g.setFont(15.f);g.drawText(juce::String(root.layer(i).sampleSource().getSourceTitle()),top,juce::Justification::centredLeft);
                auto line=q.withSizeKeepingCentre(q.getWidth(),32);int col=line.getWidth()/3;
                g.setColour(juce::Colours::white);g.setFont(13.f);
                if(mode13.getToggleState()){
                    int fw=line.getWidth()/4;
                    for(auto name:{"DARK","ECHO","SPACE","DRIVE"})g.drawText(name,line.removeFromLeft(fw).removeFromLeft(46),juce::Justification::centredLeft);
                }else for(auto name:{"VOL","PAN","CENT"})g.drawText(name,line.removeFromLeft(col).removeFromLeft(46),juce::Justification::centredLeft);
            }
        }
    };

    class SynthEditor final : public juce::AudioProcessorEditor, private juce::Timer {
        SynthProcessor& root9;
        GranularLab::CustomLookAndFeel skin9;
        std::array<std::unique_ptr<LayerView9>,4> pages;
        std::array<juce::TextButton,4> tabs;
        juce::TextButton enable9{"ON"},mute9{"MUTE"},solo9{"SOLO"};
        juce::Label volText,panText,tuneText;
        juce::Slider vol9,pan9,tune9;
        Mixer10 mixer;
        Meters10 meter;
        juce::TextButton mix{"MIX"},limit{"LIMIT"};
        juce::Slider masterVol;
        juce::Label masterLabel;
        int active=-1;
        bool updating=false;
        SynthProcessor& current(){return root9.layer(std::clamp(active,0,3));}
        void configure(juce::Slider& s,juce::Label& l,const juce::String& name,double a,double b,double reset){
            l.setText(name,juce::dontSendNotification);
            l.setFont(juce::FontOptions(14.f,juce::Font::bold));
            l.setColour(juce::Label::textColourId,juce::Colour(0xffefbf7b));
            l.setJustificationType(juce::Justification::centred);
            addAndMakeVisible(l);
            s.setSliderStyle(juce::Slider::LinearHorizontal);
            s.setRange(a,b,1.);s.setDoubleClickReturnValue(true,reset);
            s.setTextBoxStyle(juce::Slider::TextBoxRight,false,51,22);
            s.setColour(juce::Slider::thumbColourId,juce::Colour(0xff8ce1ce));
            s.setColour(juce::Slider::trackColourId,juce::Colour(0xff39796e));
            addAndMakeVisible(s);
        }
        void switch9(int index){
            if(index<0||index>=4)return;
            root9.selected9.store(index);
            if(index!=active){
                active=index;
                for(int i=0;i<4;++i)pages[i]->setVisible(i==index);
            }
            refresh9(true);
        }
        void refresh9(bool force){
            updating=true;
            const char* names[]={"A","B","C","D"};
            for(int i=0;i<4;++i){
                auto& strip=root9.layer(i).channel9;
                const char* state=!strip.enabled.load()?" off":strip.mute.load()?" M":strip.solo.load()?" S":" on";
                auto label=juce::String(names[i])+state;
                if(label!=tabs[i].getButtonText())tabs[i].setButtonText(label);
                tabs[i].setToggleState(i==active,juce::dontSendNotification);
            }
            auto& ch=current().channel9;
            enable9.setToggleState(ch.enabled.load(),juce::dontSendNotification);
            mute9.setToggleState(ch.mute.load(),juce::dontSendNotification);
            solo9.setToggleState(ch.solo.load(),juce::dontSendNotification);
            auto display=[force](juce::Slider& s,double v){
                if(force||(!s.isMouseButtonDown()&&!s.hasKeyboardFocus(true)))s.setValue(v,juce::dontSendNotification);
            };
            display(vol9,100.*ch.level.load());
            display(pan9,100.*ch.pan.load());
            display(tune9,current().getAPVTS().getRawParameterValue(ParamIDs::fineTune)->load());
            display(masterVol,root9.output10.db.load());
            limit.setToggleState(root9.output10.limiter.load(),juce::dontSendNotification);
            root9.editorVisible.store(isShowing());meter.tick();if(mixer.isVisible())mixer.tick();
            updating=false;
        }
        void timerCallback() override {
            int index=root9.selected9.load();
            if(index!=active)switch9(index);else refresh9(false);
            if(isShowing()){root9.viewW.store(getWidth());root9.viewH.store(getHeight());}
        }
    public:
        explicit SynthEditor(SynthProcessor& p):juce::AudioProcessorEditor(&p),root9(p),mixer(p),meter(p.output10){
            setLookAndFeel(&skin9);
            auto setup=[this](juce::TextButton& b,juce::Colour activeColour){
                b.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff253d37));
                b.setColour(juce::TextButton::buttonOnColourId,activeColour);
                b.setColour(juce::TextButton::textColourOnId,juce::Colours::white);
                addAndMakeVisible(b);
            };
            for(int i=0;i<4;++i){
                pages[i]=std::make_unique<LayerView9>(p.layer(i));
                addChildComponent(*pages[i]);
                setup(tabs[i],juce::Colour(0xff256859));
                tabs[i].onClick=[this,i]{switch9(i);};
            }
            setup(enable9,juce::Colour(0xff236458));setup(mute9,juce::Colour(0xff933f38));setup(solo9,juce::Colour(0xff8c5c24));
            for(auto* b:{&enable9,&mute9,&solo9})b->setClickingTogglesState(true);
            enable9.onClick=[this]{auto& c=current().channel9;c.enabled.store(enable9.getToggleState());if(!c.enabled.load())c.solo.store(false);refresh9(false);};
            mute9.onClick=[this]{auto& c=current().channel9;c.mute.store(mute9.getToggleState());if(c.mute.load())c.solo.store(false);refresh9(false);};
            solo9.onClick=[this]{auto& c=current().channel9;c.solo.store(solo9.getToggleState());if(c.solo.load()){c.enabled.store(true);c.mute.store(false);}refresh9(false);};
            configure(vol9,volText,"VOL",0,100,100);
            configure(pan9,panText,"PAN",-100,100,0);
            configure(tune9,tuneText,"CENT",-100,100,0);
            vol9.setTextValueSuffix("%");
            vol9.onValueChange=[this]{if(!updating)current().channel9.level.store(float(vol9.getValue()*.01));};
            pan9.onValueChange=[this]{if(!updating)current().channel9.pan.store(float(pan9.getValue()*.01));};
            tune9.onValueChange=[this]{
                if(!updating)if(auto* param=current().getAPVTS().getParameter(ParamIDs::fineTune))
                    param->setValueNotifyingHost(param->convertTo0to1(float(tune9.getValue())));
            };
            addChildComponent(mixer);addAndMakeVisible(meter);
            setup(mix,juce::Colour(0xff825732));setup(limit,juce::Colour(0xff256859));
            mix.setClickingTogglesState(true);limit.setClickingTogglesState(true);
            mix.onClick=[this]{mixer.setVisible(mix.getToggleState());if(mixer.isVisible())mixer.tick();};
            limit.onClick=[this]{root9.output10.limiter=limit.getToggleState();};
            configure(masterVol,masterLabel,"MASTER",-48,6,-6);
            masterVol.setRange(-48,6,.1);masterVol.setTextValueSuffix(" dB");
            masterVol.setTextBoxStyle(juce::Slider::TextBoxRight,false,72,23);
            masterVol.onValueChange=[this]{if(!updating)root9.output10.db=float(masterVol.getValue());};
            for(auto* c:{&pan9,&tune9})c->setVisible(false);
            for(auto* l:{&panText,&tuneText})l->setVisible(false);
            switch9(p.selected9.load());
            setResizable(true,true);setResizeLimits(940,700,1600,1200);
            setSize(std::clamp(p.viewW.load(),940,1600),std::clamp(p.viewH.load(),700,1200));
            startTimerHz(25);
        }
        ~SynthEditor() override {root9.editorVisible=false;stopTimer();setLookAndFeel(nullptr);}
        void paint(juce::Graphics& g) override {g.fillAll(juce::Colour(0xff0e1918));}
        void resized() override {
            auto area=getLocalBounds();
            auto line=area.removeFromTop(38).reduced(8,4);
            for(auto& t:tabs)t.setBounds(line.removeFromLeft(50).reduced(1,0));
            enable9.setBounds(line.removeFromLeft(40).reduced(1,0));
            mute9.setBounds(line.removeFromLeft(52).reduced(1,0));
            solo9.setBounds(line.removeFromLeft(52).reduced(1,0));
            mix.setBounds(line.removeFromLeft(56).reduced(3,0));
            meter.setBounds(line.removeFromRight(std::clamp(getWidth()/6,146,265)));
            limit.setBounds(line.removeFromRight(59).reduced(2,0));
            volText.setBounds(line.removeFromLeft(35));
            vol9.setBounds(line.removeFromLeft(int((line.getWidth()-70)*.42)));
            masterLabel.setBounds(line.removeFromLeft(70));masterVol.setBounds(line);
            mixer.setBounds(area.withTrimmedTop(46).withTrimmedBottom(68));
            for(auto& page:pages)if(page)page->setBounds(area);
        }
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SynthEditor)
    };

}
