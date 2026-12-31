#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "SynthParameters.h"
#include "../FuiBank9.h"
#include "../Master10.h"
#include "../Orbit13.h"
#include "../Performance11.h"
#include "DSP/SynthEngine.h"
#include "DSP/ModulationEngine.h"
#include "DSP/EffectsEngine.h"
#include "Common/LockFreeQueue.h"

namespace GranularSynthLab
{
    class SynthProcessor : public juce::AudioProcessor
    {
    public:
        explicit SynthProcessor(SynthProcessor* owner9=nullptr);
        SynthProcessor* master9=nullptr;
        std::array<std::unique_ptr<SynthProcessor>,3> others9;
        SynthProcessor& master(){return *master9;}
        SynthProcessor& layer(int index){return index==0?master():*master().others9[size_t(index-1)];}
        Fui::Channel9 channel9;
        std::atomic<bool> panic12{false}; Fui::Performance11 perf11;Fui::Master10 output10;
        Fui::Orbit13 orbit;
        juce::CriticalSection nameLock14;
        juce::String bankName14;
        std::atomic<unsigned> nameRev14{1};
        void setName14(const juce::String& text){
            auto& m=master();const juce::ScopedLock lock(m.nameLock14);
            m.bankName14=text.substring(0,512);++m.nameRev14;
        }
        juce::String name14(){
            auto& m=master();const juce::ScopedLock lock(m.nameLock14);return m.bankName14;
        }
        GranularLab::EffectsEngine layerFX;
        std::atomic<float> echo13{0},space13{0},drive13{0},dark13{0};
        bool wet13=false;
        void axes13(bool start){
            for(auto id:{"seidrMx","seidrMy"})if(auto* p=apvts.getParameter(id)){
                if(start)p->beginChangeGesture();else p->endChangeGesture();
            }
        }
        void point13(float x,float y){
            apvts.getParameter("seidrMx")->setValueNotifyingHost(x);
            apvts.getParameter("seidrMy")->setValueNotifyingHost(y);
            output10.x=x;output10.y=y;output10.morph=true;
        }std::atomic<bool> editorVisible{false};
        void paste10(Fui::Sound s){
            const juce::String ids[]={ParamIDs::sourceMode,ParamIDs::oscShape,ParamIDs::rootNote,ParamIDs::octave,ParamIDs::fineTune,ParamIDs::pitchBendRange,ParamIDs::grainSize,ParamIDs::density,ParamIDs::position,ParamIDs::spray,ParamIDs::pitchRand,ParamIDs::panRand,ParamIDs::reverseProb,ParamIDs::envelopeShape,ParamIDs::attack,ParamIDs::decay,ParamIDs::sustain,ParamIDs::release};
            for(auto it=s.params.begin();it!=s.params.end();){
                bool keep=it->first.front()=='@';
                for(const auto& id:ids)keep=keep||juce::String(it->first)==id;
                if(!keep)it=s.params.erase(it);else ++it;
            }
            const bool paused=master().isSuspended();
            master().suspendProcessing(true);
            restore9(s,false);
            channel9.enabled=true;channel9.solo=false;channel9.mute=false;
            master().suspendProcessing(paused);
        }
        std::atomic<int> selected9{0};
        std::atomic<unsigned> loaded9{0};
        bool running9=false;
        juce::AudioBuffer<float> scratch9;
        Fui::Sound capture9(bool session);
        bool valid9(const Fui::Sound& s);
        void restore9(Fui::Sound& s,bool session);
        Fui::Bytes saveBank9(bool session);
        bool openBank9(const Fui::Bytes& data,bool session);
        ~SynthProcessor() override;

        void prepareToPlay(double sampleRate, int samplesPerBlock) override;
        void releaseResources() override;
        bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
        void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override { return true; }

        const juce::String getName() const override { return "Fuimadane - Granular Synth Lab"; }
        bool acceptsMidi() const override { return true; }
        bool producesMidi() const override { return false; }
        bool isMidiEffect() const override { return false; }
        double getTailLengthSeconds() const override { return 3.0; }

        int getNumPrograms() override { return 1; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram(int) override {}
        const juce::String getProgramName(int) override { return {}; }
        void changeProgramName(int, const juce::String&) override {}

        void getStateInformation(juce::MemoryBlock& destData) override;
        void setStateInformation(const void* data, int sizeInBytes) override;

        juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
        SynthEngine& getSynthEngine() noexcept { return synthEngine; }
        juce::MidiKeyboardState& getKeyboardState() noexcept { return keyboardState; }
        juce::AudioFormatManager& getFormatManager() noexcept { return formatManager; }
        GranularLab::SPSCQueue<GranularLab::VisualSnapshot, 8>& getVisualQueue() noexcept { return visualQueue; }

        SampleBuffer& sampleSource(){return synthEngine.getSampleBuffer();}
        bool usingFile(){return sampleSource().isSampleLoaded();}
        void finishRecall(bool){motion=GrainMotion{};synthEngine.reset();}
        
        
        std::atomic<int> viewW{1060},viewH{780};
        std::atomic<bool> showFx{true},recalled{false};
        GrainMotion motion;
        std::atomic<int> scanMode {3}, foundNote {-1};
        std::atomic<float> scanSeconds {4.0f}, visiblePosition {0.25f}, visibleSpray {0.15f};
        std::atomic<bool> autoRoot {true};
        void applyDetectedRoot() {
            int note=foundNote.load();
            if(note>=36 && note<=84 && synthEngine.getSampleBuffer().isSampleLoaded())
                if(auto* root=apvts.getParameter(ParamIDs::rootNote)){
                    root->beginChangeGesture();
                    root->setValueNotifyingHost(root->convertTo0to1(static_cast<float>(note)));
                    root->endChangeGesture();
                }
        }
        bool loadSampleFile(const juce::File& file);
        void setOscillatorShape(OscShape shape);
        void loadPreset(int presetIndex);

    private:
        juce::AudioProcessorValueTreeState apvts;
        SynthEngine synthEngine;
        GranularLab::ModulationEngine modEngine;
        GranularLab::EffectsEngine fxEngine;

        juce::MidiKeyboardState keyboardState;
        juce::AudioFormatManager formatManager;
        GranularLab::SPSCQueue<GranularLab::VisualSnapshot, 8> visualQueue;

        int visualFrameCounter { 0 };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SynthProcessor)
    };
}
