#include "SynthProcessor.h"
#include "SynthEditor.h"
#include "Presets/SynthPresetData.h"

namespace GranularSynthLab
{
    SynthProcessor::SynthProcessor(SynthProcessor* owner9)
        : AudioProcessor(BusesProperties()
            .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
          apvts(*this, nullptr, "Parameters", createParameterLayout())
    {
        formatManager.registerBasicFormats();
        master9=owner9?owner9:this;
        if(!owner9){
            channel9.enabled.store(true);
            channel9.level.store(1.f);
            for(auto& child:others9)child=std::make_unique<SynthProcessor>(this);
        }
    }

    SynthProcessor::~SynthProcessor()
    {
    }

    void SynthProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
    {
        scratch9.setSize(2,std::max(1,samplesPerBlock));
        for(int i=0;i<4;++i){
            auto& current=layer(i);
            current.synthEngine.prepare(sampleRate,samplesPerBlock);
            current.layerFX.prepare(sampleRate,samplesPerBlock);current.wet13=false;
            current.running9=false;
            current.channel9.gainL=current.channel9.gainR=0;
            current.motion=GrainMotion{};
            current.motion.seed+=unsigned(i)*31337u;
        }
        output10.gain=-1; output10.envelope=1; modEngine.prepare(sampleRate);
        fxEngine.prepare(sampleRate, samplesPerBlock);
        visualFrameCounter = 0;
    }

    void SynthProcessor::releaseResources()
    {
        for(int i=0;i<4;++i)layer(i).synthEngine.reset();
        fxEngine.reset();
    }

    bool SynthProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
    {
        if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
            return false;

        return true;
    }

    void SynthProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
    {
        juce::ScopedNoDenormals noDenormals;

        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        if(numChannels<2){buffer.clear();return;}

        if(panic12.exchange(false)){
            for(int i=0;i<4;i++){
                auto& u=layer(i);
                u.synthEngine.reset();u.layerFX.reset();u.wet13=false;orbit.cmd=3;
                u.channel9.gainL=u.channel9.gainR=0;
                u.running9=false;
                u.synthEngine.pushVisualSnapshot(u.visualQueue);
            }
            fxEngine.reset();keyboardState.reset();
            output10.envelope=1.f;
            midiMessages.clear();buffer.clear();return;
        }
        // 1. Process Virtual Keyboard MIDI
        keyboardState.processNextMidiBuffer(midiMessages, 0, numSamples, true);

        // 2. Clear buffer before synthesizing
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.clear(ch, 0, numSamples);

        if (numSamples == 0)
            return;

        bool filterEnabledVal       = apvts.getRawParameterValue(ParamIDs::filterEnabled)->load() > 0.5f;
        float filterCutoffVal       = apvts.getRawParameterValue(ParamIDs::filterCutoff)->load();
        const float filterResVal    = apvts.getRawParameterValue(ParamIDs::filterResonance)->load();
        const int filterTypeVal     = static_cast<int>(apvts.getRawParameterValue(ParamIDs::filterType)->load());

        bool delayEnabledVal        = apvts.getRawParameterValue(ParamIDs::delayEnabled)->load() > 0.5f;
        const float delayTimeVal    = apvts.getRawParameterValue(ParamIDs::delayTime)->load();
        const float delayFbVal      = apvts.getRawParameterValue(ParamIDs::delayFeedback)->load();
        const float delayMixVal     = apvts.getRawParameterValue(ParamIDs::delayMix)->load();

        bool revEnabledVal          = apvts.getRawParameterValue(ParamIDs::reverbEnabled)->load() > 0.5f;
        const float revSizeVal      = apvts.getRawParameterValue(ParamIDs::reverbSize)->load();
        const float revDampVal      = apvts.getRawParameterValue(ParamIDs::reverbDamping)->load();
        const float revMixVal       = apvts.getRawParameterValue(ParamIDs::reverbMix)->load();

        bool satEnabledVal          = apvts.getRawParameterValue(ParamIDs::satEnabled)->load() > 0.5f;
        const float driveVal        = apvts.getRawParameterValue(ParamIDs::satDrive)->load();
        const float satMixVal       = apvts.getRawParameterValue(ParamIDs::satMix)->load();
        const float masterGainDb    = apvts.getRawParameterValue(ParamIDs::outputGain)->load();
        const float masterGainVal   = juce::Decibels::decibelsToGain(masterGainDb);

        const float padXVal         = apvts.getRawParameterValue(ParamIDs::xyX)->load();
        const float padYVal         = apvts.getRawParameterValue(ParamIDs::xyY)->load();
        const int padAssignXVal     = static_cast<int>(apvts.getRawParameterValue(ParamIDs::xyXTarget)->load());
        const int padAssignYVal     = static_cast<int>(apvts.getRawParameterValue(ParamIDs::xyYTarget)->load());

        // 4. Modulation LFOs
        GranularLab::ModulationEngine::LFOConfig lfo1Cfg;
        lfo1Cfg.rateHz = apvts.getRawParameterValue(ParamIDs::lfo1Rate)->load();
        lfo1Cfg.shape  = static_cast<GranularLab::LFOShape>(static_cast<int>(apvts.getRawParameterValue(ParamIDs::lfo1Shape)->load()));
        lfo1Cfg.depth  = apvts.getRawParameterValue(ParamIDs::lfo1Depth)->load();
        lfo1Cfg.target = static_cast<GranularLab::ModTarget>(static_cast<int>(apvts.getRawParameterValue(ParamIDs::lfo1Target)->load()));

        GranularLab::ModulationEngine::LFOConfig lfo2Cfg;
        lfo2Cfg.rateHz = apvts.getRawParameterValue(ParamIDs::lfo2Rate)->load();
        lfo2Cfg.shape  = static_cast<GranularLab::LFOShape>(static_cast<int>(apvts.getRawParameterValue(ParamIDs::lfo2Shape)->load()));
        lfo2Cfg.depth  = apvts.getRawParameterValue(ParamIDs::lfo2Depth)->load();
        lfo2Cfg.target = static_cast<GranularLab::ModTarget>(static_cast<int>(apvts.getRawParameterValue(ParamIDs::lfo2Target)->load()));

        auto mod = modEngine.process(lfo1Cfg, lfo2Cfg);

        // Accumulate XY Macro Multi-Target Modulations (Output Portal style)
        float xyMod[static_cast<int>(GranularLab::XYTarget::NumTargets)] = { 0.0f };

        const auto* pTargetX1 = apvts.getRawParameterValue(ParamIDs::xyXTarget1);
        const auto* pDepthX1  = apvts.getRawParameterValue(ParamIDs::xyXDepth1);
        const auto* pTargetX2 = apvts.getRawParameterValue(ParamIDs::xyXTarget2);
        const auto* pDepthX2  = apvts.getRawParameterValue(ParamIDs::xyXDepth2);
        const auto* pTargetX3 = apvts.getRawParameterValue(ParamIDs::xyXTarget3);
        const auto* pDepthX3  = apvts.getRawParameterValue(ParamIDs::xyXDepth3);
        const auto* pTargetX4 = apvts.getRawParameterValue(ParamIDs::xyXTarget4);
        const auto* pDepthX4  = apvts.getRawParameterValue(ParamIDs::xyXDepth4);

        const auto* pTargetY1 = apvts.getRawParameterValue(ParamIDs::xyYTarget1);
        const auto* pDepthY1  = apvts.getRawParameterValue(ParamIDs::xyYDepth1);
        const auto* pTargetY2 = apvts.getRawParameterValue(ParamIDs::xyYTarget2);
        const auto* pDepthY2  = apvts.getRawParameterValue(ParamIDs::xyYDepth2);
        const auto* pTargetY3 = apvts.getRawParameterValue(ParamIDs::xyYTarget3);
        const auto* pDepthY3  = apvts.getRawParameterValue(ParamIDs::xyYDepth3);
        const auto* pTargetY4 = apvts.getRawParameterValue(ParamIDs::xyYTarget4);
        const auto* pDepthY4  = apvts.getRawParameterValue(ParamIDs::xyYDepth4);

        auto addMod = [&](const std::atomic<float>* tPtr, const std::atomic<float>* dPtr, float macroVal)
        {
            if (tPtr && dPtr)
            {
                int t = static_cast<int>(tPtr->load(std::memory_order_relaxed));
                float d = dPtr->load(std::memory_order_relaxed);
                if (t > 0 && t < static_cast<int>(GranularLab::XYTarget::NumTargets))
                    xyMod[t] += macroVal * d;
            }
        };

        addMod(pTargetX1, pDepthX1, padXVal);
        addMod(pTargetX2, pDepthX2, padXVal);
        addMod(pTargetX3, pDepthX3, padXVal);
        addMod(pTargetX4, pDepthX4, padXVal);

        addMod(pTargetY1, pDepthY1, padYVal);
        addMod(pTargetY2, pDepthY2, padYVal);
        addMod(pTargetY3, pDepthY3, padYVal);
        addMod(pTargetY4, pDepthY4, padYVal);

        filterCutoffVal = std::clamp(filterCutoffVal * std::pow(2.0f, (mod.cutoffMod / 2400.0f) + xyMod[static_cast<int>(GranularLab::XYTarget::Cutoff)] * 4.0f), 20.0f, 20000.0f);

        auto* outL=buffer.getWritePointer(0);
        auto* outR=buffer.getWritePointer(1);
        double bpm11=0;
        if(auto* play=getPlayHead())if(auto pos=play->getPosition())if(auto bpm=pos->getBpm())
            if(std::isfinite(*bpm)&&*bpm>0)bpm11=*bpm;
        perf11.host.store(float(bpm11));
        float x13=output10.x.load(),y13=output10.y.load();
        float px13=apvts.getRawParameterValue("seidrMx")->load(),py13=apvts.getRawParameterValue("seidrMy")->load();
        bool fromCC=false,note14=false;
        if(px13!=orbit.lastX){if(orbit.lastX>=0){x13=px13;fromCC=true;}orbit.lastX=px13;}
        if(py13!=orbit.lastY){if(orbit.lastY>=0){y13=py13;fromCC=true;}orbit.lastY=py13;}
        for(const auto meta:midiMessages){
            auto msg=meta.getMessage();note14|=msg.isNoteOn();
            if(msg.isController())orbit.control(msg.getControllerNumber(),msg.getControllerValue()/127.f,x13,y13,fromCC);
        }
        orbit.tick(x13,y13,numSamples/std::max(1.,getSampleRate()),bpm11,note14);
        if(fromCC)output10.morph=true;
        output10.x=x13;output10.y=y13;
        auto weights10=output10.weights();bool anySolo=false;
        for(int i=0;i<4;++i){
            auto& ch=layer(i).channel9;
            anySolo |= ch.enabled.load() && ch.solo.load();
        }
        for(int index=0;index<4;++index){
            auto& unit=layer(index);
            auto& strip=unit.channel9;
            auto& engine=unit.synthEngine;
            const bool enabled=strip.enabled.load();
            if(!enabled && !unit.running9)continue;
            unit.running9=true;
            engine.limits11(perf11.voices(),perf11.limit());
        // 3. Read parameters from APVTS
        const int rootNoteVal       = static_cast<int>(unit.apvts.getRawParameterValue(ParamIDs::rootNote)->load());
        const int octaveVal         = static_cast<int>(unit.apvts.getRawParameterValue(ParamIDs::octave)->load());
        const float fineTuneVal     = unit.apvts.getRawParameterValue(ParamIDs::fineTune)->load();
        const float pitchBendRange  = unit.apvts.getRawParameterValue(ParamIDs::pitchBendRange)->load();

        float baseSize              = unit.apvts.getRawParameterValue(ParamIDs::grainSize)->load();
        float baseDensity           = unit.apvts.getRawParameterValue(ParamIDs::density)->load();
        float basePos               = unit.apvts.getRawParameterValue(ParamIDs::position)->load();
        float baseSpray             = unit.apvts.getRawParameterValue(ParamIDs::spray)->load();
        float basePitchRand         = unit.apvts.getRawParameterValue(ParamIDs::pitchRand)->load();
        float basePanRand           = unit.apvts.getRawParameterValue(ParamIDs::panRand)->load();
        float baseReverse           = unit.apvts.getRawParameterValue(ParamIDs::reverseProb)->load();
        const int windowShapeVal    = static_cast<int>(unit.apvts.getRawParameterValue(ParamIDs::envelopeShape)->load());

        const float attackVal       = unit.apvts.getRawParameterValue(ParamIDs::attack)->load();
        const float decayVal        = unit.apvts.getRawParameterValue(ParamIDs::decay)->load();
        const float sustainVal      = unit.apvts.getRawParameterValue(ParamIDs::sustain)->load();
        const float releaseVal      = unit.apvts.getRawParameterValue(ParamIDs::release)->load();

        // Scan once per audio block, shared by all voices.
        auto& sourceBuffer = engine.getSampleBuffer();
        int scan = sourceBuffer.getSourceMode()==SoundSourceMode::Sample ? unit.scanMode.load() : 0;
        double elapsed = engine.getActiveVoiceCount()>0 && getSampleRate()>0
            ? double(numSamples)/getSampleRate() : 0.0;
        const bool freeze12=unit.perf11.frozen.load();
        if(!freeze12)basePos = unit.motion.tick(scan,basePos,sourceBuffer.getWaveformRevision(),elapsed,Fui::Performance11::period(unit.perf11.sync.load(),bpm11,unit.scanSeconds.load()));
        // Apply Modulation offsets + XY Macro offsets
        basePos         = std::clamp(basePos + mod.positionMod + xyMod[static_cast<int>(GranularLab::XYTarget::Position)], 0.0f, 1.0f);
        baseSize        = std::clamp(baseSize + mod.grainSizeMod + xyMod[static_cast<int>(GranularLab::XYTarget::GrainSize)] * 490.0f, 10.0f, 500.0f);
        baseDensity     = std::clamp(baseDensity + mod.densityMod + xyMod[static_cast<int>(GranularLab::XYTarget::Density)] * 99.0f, 1.0f, 100.0f);
        basePitchRand   = std::clamp(basePitchRand + mod.pitchMod + xyMod[static_cast<int>(GranularLab::XYTarget::Pitch)] * 24.0f, 0.0f, 24.0f);
        basePanRand     = std::clamp(basePanRand + mod.panMod + xyMod[static_cast<int>(GranularLab::XYTarget::Pan)], 0.0f, 1.0f);
        baseSpray       = std::clamp(baseSpray + xyMod[static_cast<int>(GranularLab::XYTarget::Spray)], 0.0f, 1.0f);
        baseReverse     = std::clamp(baseReverse + xyMod[static_cast<int>(GranularLab::XYTarget::ReverseProb)], 0.0f, 1.0f);

        // 5. Build Voice Parameters
        VoiceParams voiceParams;
        voiceParams.sampleRate = getSampleRate();
        voiceParams.rootNote = rootNoteVal;
        voiceParams.octave = octaveVal;
        voiceParams.fineTune = fineTuneVal;
        voiceParams.pitchBendSemis = pitchBendRange;
        if(freeze12)basePos=unit.perf11.hold.load();
        const float comp12=perf11.makeup(baseDensity,baseSize);
        voiceParams.position = basePos;
        unit.visiblePosition.store(basePos,std::memory_order_relaxed);
        unit.visibleSpray.store(baseSpray,std::memory_order_relaxed);
        voiceParams.spray = baseSpray;
        voiceParams.grainSizeMs = baseSize;
        voiceParams.densityHz = baseDensity;
        voiceParams.pitchRandom = basePitchRand;
        voiceParams.panRandom = basePanRand;
        voiceParams.reverseChance = baseReverse;
        voiceParams.windowShape = static_cast<GranularLab::EnvelopeShape>(windowShapeVal);

        voiceParams.adsrParams.attack  = attackVal * 0.001f;
        voiceParams.adsrParams.decay   = decayVal * 0.001f;
        voiceParams.adsrParams.sustain = sustainVal;
        voiceParams.adsrParams.release = releaseVal * 0.001f;

        // 6. Process MIDI and Render Voices
        engine.processMidi(midiMessages, voiceParams);


            const int capacity=scratch9.getNumSamples();
            if(capacity<=0) return;
            const float echo=unit.echo13.load(),space=unit.space13.load(),drive=unit.drive13.load(),dark=unit.dark13.load();
            const bool wet=enabled&&(echo>0||space>0||drive>0||dark>0);
            if(!wet&&unit.wet13)unit.layerFX.reset();
            unit.wet13=wet;
            if(wet||!perf11.idle.load()||engine.getActiveVoiceCount()!=0||!enabled)
            for(int offset=0;offset<numSamples;offset+=capacity){
                int count=std::min(capacity,numSamples-offset);
                scratch9.clear(0,count);
                auto* l=scratch9.getWritePointer(0);
                auto* r=scratch9.getWritePointer(1);
                engine.renderVoices(l,r,count,voiceParams);
                if(wet){
                    GranularLab::EffectsEngine::Parameters f{};
                    f.filterType=static_cast<GranularLab::FilterType>(0);f.filterCutoff=19000.f*std::pow(.025f,dark);f.filterResonance=.7f;f.filterEnabled=dark>0;
                    f.delayEnabled=echo>0;f.delayTimeMs=float(std::clamp(30000./(bpm11>0?bpm11:120.),60.,900.));f.delayFeedback=.36f;f.delayMix=echo*.65f;
                    f.reverbEnabled=space>0;f.reverbSize=.82f;f.reverbDamping=.42f;f.reverbMix=space*.8f;
                    f.satEnabled=drive>0;f.satDrive=1.f+drive*3;f.satMix=drive*.6f;
                    float* channels[]={l,r};unit.layerFX.processBlock(channels,count,f);
                }
                strip.mix(l,r,outL+offset,outR+offset,count,anySolo,getSampleRate(),weights10[index]*comp12);
            }
            if(!enabled && strip.gainL==0 && strip.gainR==0){
                engine.reset();unit.running9=false;
                if(selected9.load()==index && editorVisible.load())engine.pushVisualSnapshot(unit.visualQueue);
            }
            unit.visualFrameCounter+=numSamples;
            if(unit.visualFrameCounter>=int(getSampleRate()/perf11.fps())){
                unit.visualFrameCounter=0;
                if(selected9.load()==index && editorVisible.load())engine.pushVisualSnapshot(unit.visualQueue);
            }
        }
        // 7. Process FX Engine (Filter, Delay, Reverb, Saturation)
        GranularLab::EffectsEngine::Parameters fxParams;
        fxParams.filterType = static_cast<GranularLab::FilterType>(filterTypeVal);
        fxParams.filterCutoff = filterCutoffVal;
        fxParams.filterResonance = filterResVal;
        fxParams.filterEnabled = filterEnabledVal;

        fxParams.delayTimeMs = delayTimeVal;
        fxParams.delayFeedback = delayFbVal;
        fxParams.delayMix = delayMixVal;
        fxParams.delayEnabled = delayEnabledVal;

        fxParams.reverbSize = revSizeVal;
        fxParams.reverbDamping = revDampVal;
        fxParams.reverbMix = revMixVal;
        fxParams.reverbEnabled = revEnabledVal;

        fxParams.satDrive = driveVal;
        fxParams.satMix = satMixVal;
        fxParams.satEnabled = satEnabledVal;

        float* const outPointers[2] = { outL, outR };
        fxEngine.processBlock(outPointers, numSamples, fxParams);

        output10.process(outL,outR,numSamples,getSampleRate(),masterGainVal);
    }

    bool SynthProcessor::loadSampleFile(const juce::File& file)
    {
        if (synthEngine.getSampleBuffer().loadFromFile(file, formatManager))
        {
            if (auto* param = apvts.getParameter(ParamIDs::sourceMode))
                param->setValueNotifyingHost(1.0f); // 1 = Sample
            perf11.frozen=false;foundNote.store(synthEngine.getSampleBuffer().detectedRoot());
            channel9.enabled.store(true);
            if(autoRoot.load()) applyDetectedRoot();
            return true;
        }
        return false;
    }

    void SynthProcessor::setOscillatorShape(OscShape shape)
    {
        perf11.frozen=false;
        channel9.enabled.store(true);
        synthEngine.getSampleBuffer().generateOscillator(shape);
        if (auto* param = apvts.getParameter(ParamIDs::sourceMode))
            param->setValueNotifyingHost(0.0f); // 0 = Oscillator
        if (auto* param = apvts.getParameter(ParamIDs::oscShape))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(shape)));
    }

    void SynthProcessor::loadPreset(int presetIndex)
    {
        const auto& presets = getFactorySynthPresets();
        if (presetIndex < 0 || presetIndex >= static_cast<int>(presets.size()))
            return;

        channel9.enabled.store(true);
        perf11.frozen=false;const auto& p = presets[static_cast<size_t>(presetIndex)];
        setName14(juce::String(p.name));

        auto setP = [&](const juce::String& id, float val)
        {
            if (auto* param = apvts.getParameter(id))
                param->setValueNotifyingHost(param->convertTo0to1(val));
        };

        setP(ParamIDs::sourceMode, static_cast<float>(p.sourceMode));
        setP(ParamIDs::oscShape, static_cast<float>(p.oscShape));
        setP(ParamIDs::rootNote, static_cast<float>(p.rootNote));
        setP(ParamIDs::octave, static_cast<float>(p.octave));
        setP(ParamIDs::fineTune, p.fineTune);

        setP(ParamIDs::grainSize, p.grainSize);
        setP(ParamIDs::density, p.density);
        setP(ParamIDs::position, p.position);
        setP(ParamIDs::spray, p.spray);
        setP(ParamIDs::pitchRand, p.pitchRand);
        setP(ParamIDs::panRand, p.panRand);
        setP(ParamIDs::reverseProb, p.reverse);
        setP(ParamIDs::envelopeShape, static_cast<float>(p.windowShape));

        setP(ParamIDs::attack, p.attack);
        setP(ParamIDs::decay, p.decay);
        setP(ParamIDs::sustain, p.sustain);
        setP(ParamIDs::release, p.release);

        bool single=true;
        for(int i=0;i<4;++i)if(&layer(i)!=this && layer(i).channel9.enabled.load())single=false;
        if(single && this==master9){
        setP(ParamIDs::filterType, static_cast<float>(p.filterType));
        setP(ParamIDs::filterCutoff, p.filterCutoff);
        setP(ParamIDs::filterResonance, p.filterRes);

        setP(ParamIDs::delayTime, p.delayTime);
        setP(ParamIDs::delayFeedback, p.delayFeedback);
        setP(ParamIDs::delayMix, p.delayMix);

        setP(ParamIDs::reverbSize, p.reverbSize);
        setP(ParamIDs::reverbDamping, p.reverbDamp);
        setP(ParamIDs::reverbMix, p.reverbMix);

        setP(ParamIDs::satDrive, p.drive);
        setP(ParamIDs::outputGain, 0.0f);

        setP(ParamIDs::xyX, p.padX);
        setP(ParamIDs::xyY, p.padY);
        }

        if (p.sourceMode == 0)
        {
            synthEngine.getSampleBuffer().generateOscillator(static_cast<OscShape>(p.oscShape));
        }
    }

    Fui::Sound SynthProcessor::capture9(bool session){
        Fui::Sound s;
        s.mode=scanMode.load();s.seconds=scanSeconds.load();
        s.automatic=autoRoot.load();s.note=foundNote.load();
        s.fileMode=usingFile();
        for(auto* p:getParameters())
            if(auto* r=dynamic_cast<juce::AudioProcessorParameterWithID*>(p))
                s.params[r->paramID.toStdString()]=std::clamp(p->getValue(),0.f,1.f);
        if(session){
            s.params["@width8"]=std::clamp(viewW.load(),940,1600)/1600.f;
            s.params["@height8"]=std::clamp(viewH.load(),680,1200)/1200.f;
            s.params["@tab8"]=showFx.load()?1.f:0.f;
        }
        sampleSource().exportSound(s);
        s.params["@echo13"]=echo13.load();s.params["@space13"]=space13.load();s.params["@drive13"]=drive13.load();s.params["@dark13"]=dark13.load();
        perf11.save(s);channel9.save(s);return s;
    }

    bool SynthProcessor::valid9(const Fui::Sound& s){
        for(auto& [key,v]:s.params){
            if(key.empty())return false;
            if(key.front()!='@' && !apvts.getParameter(juce::String(key)))return false;
        }
        return true;
    }
    void SynthProcessor::restore9(Fui::Sound& s,bool session){
        echo13=s.params["@echo13"];space13=s.params["@space13"];drive13=s.params["@drive13"];dark13=s.params["@dark13"];
        if(getSampleRate()>0||master().getSampleRate()>0)layerFX.reset();
        perf11.restore(s,false);channel9.restore(s);running9=false;
        sampleSource().importSound(s);
        for(auto& [key,v]:s.params)
            if(key.front()!='@')apvts.getParameter(juce::String(key))->setValueNotifyingHost(v);
        scanMode.store(s.mode);scanSeconds.store(s.seconds);autoRoot.store(s.automatic);
        foundNote.store(s.note);finishRecall(s.fileMode);
        if(session){
            if(s.params.count("@width8"))viewW.store(std::clamp(int(std::lround(s.params.at("@width8")*1600)),940,1600));
            if(s.params.count("@height8"))viewH.store(std::clamp(int(std::lround(s.params.at("@height8")*1200)),680,1200));
            if(s.params.count("@tab8"))showFx.store(s.params.at("@tab8")>.5f);
            recalled.store(true);
        }
        loaded9.fetch_add(1);
    }
    Fui::Bytes SynthProcessor::saveBank9(bool session){
        auto b=Fui::header9(selected9.load());
        for(int i=0;i<4;++i){auto s=layer(i).capture9(session);if(i==0){output10.save(s);orbit.save(s);
            auto display=name14();
            if(session&&display.isNotEmpty())s.params["@title14:"+display.toStdString()]=1.f;}Fui::append9(b,s);}
        return b;
    }
    bool SynthProcessor::openBank9(const Fui::Bytes& data,bool session){
        Fui::Bank9 sounds;
        int focus=std::clamp(selected9.load(),0,3);
        bool multi=Fui::isBank9(data);
        if(multi){
            if(!Fui::unpackBank9(data,sounds,focus))return false;
            for(int i=0;i<4;++i)if(!layer(i).valid9(sounds[i]))return false;
        }else if(!Fui::decode(data,false,sounds[focus]) || !layer(focus).valid9(sounds[focus]))return false;
        bool paused=isSuspended();suspendProcessing(true);if(multi){
            juce::String title=session?"Last session":"User sound";
            if(session)for(const auto& item:sounds[0].params){
                if(item.first.rfind("@title14:",0)==0&&item.first.size()>9){
                    auto str=item.first.substr(9);
                    if(juce::CharPointer_UTF8::isValidString(str.c_str(),int(str.size())))
                        title=juce::String::fromUTF8(str.c_str(),int(str.size()));
                    break;
                }
            }
            setName14(title);orbit.restore(sounds[0]);output10.restore(sounds[0]);perf11.restore(sounds[0],true);}
        for(int i=0;i<4;++i){
            if(!multi && i!=focus)continue;
            auto& voice=layer(i);
            voice.restore9(sounds[i],session);
            voice.motion.seed+=unsigned(i)*31337u;
        }
        if(multi){
            orbit.lastX=apvts.getRawParameterValue("seidrMx")->load();
            orbit.lastY=apvts.getRawParameterValue("seidrMy")->load();
        }
        selected9.store(focus);
        suspendProcessing(paused);
        return true;
    }

    void SynthProcessor::getStateInformation(juce::MemoryBlock& destData){
        auto bytes=saveBank9(true);
        destData.setSize(bytes.size());
        std::memcpy(destData.getData(),bytes.data(),bytes.size());
    }

    void SynthProcessor::setStateInformation(const void* data,int n){
        if(!data || n<60 || n>1600000000)return;
        if(juce::SystemStats::getEnvironmentVariable("FUI_SYNTH_SAFE","")=="1")return;
        auto p=static_cast<const unsigned char*>(data);
        openBank9(Fui::Bytes(p,p+n),true);
    }

    juce::AudioProcessorEditor* SynthProcessor::createEditor()
    {
        return new SynthEditor(*this);
    }
}

// Juce plugin entry point for GranularSynthLab
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GranularSynthLab::SynthProcessor();
}
