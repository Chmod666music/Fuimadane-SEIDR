#include "SynthEditor.h"
#include "Presets/SynthPresetData.h"

namespace GranularSynthLab
{
    LayerView9::LayerView9(SynthProcessor& p)
        : processor(p),
          presetBar(p),
          sourcePanel(p),
          waveformView(p),
          particleView(p),
          xyPad(p.master().getAPVTS()),
          adsrPanel(p),
          effectsPanel(p.master().getAPVTS()),
          modulationPanel(p.master().getAPVTS()),
          keyboardComponent(p.master().getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel(&customLookAndFeel);

        addAndMakeVisible(presetBar);
        addAndMakeVisible(files);
        files.onTitle=[this](juce::String s){processor.setName14(s);syncTitle14();};
        for(auto* b:{&browser12,&panicBtn12,&freeze12,&dice12}){
            b->setColour(juce::TextButton::buttonColourId,juce::Colour(0xff28564b));
            addAndMakeVisible(b);
        }
        panicBtn12.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff843e39));
        panicBtn12.onClick=[this]{processor.master().panic12=true;};
        freeze12.setClickingTogglesState(true);
        freeze12.setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xffaf7530));
        freeze12.onClick=[this]{
            bool on=freeze12.getToggleState();
            if(on)processor.perf11.hold.store(processor.visiblePosition.load());
            processor.perf11.frozen.store(on);
        };
        freeze12.setToggleState(processor.perf11.frozen.load(),juce::dontSendNotification);
        dice12.onClick=[this]{variation12();};
        browser12.onClick=[this]{browse12();};
        syncTitle14();
        auto& sample=processor.sampleSource();
        trimOnLoad.setToggleState(sample.autoTrim.load(),juce::dontSendNotification);
        trimOnLoad.onClick=[this]{
            auto& src=processor.sampleSource();
            src.autoTrim.store(trimOnLoad.getToggleState());
            if(src.autoTrim.load())src.trimNow();
            waveformView.repaint();
        };
        trimAgain.onClick=[this]{processor.sampleSource().trimNow();waveformView.repaint();};
        trimAgain.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff236458));
        fadeLabel.setText("LOOP XFADE",juce::dontSendNotification);
        fadeLabel.setFont(juce::FontOptions(14.f,juce::Font::bold));
        fadeLabel.setColour(juce::Label::textColourId,juce::Colour(0xffefbf7b));
        fadeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        fadeSlider.setRange(0.,100.,.1);
        fadeSlider.setSkewFactorFromMidPoint(15.);
        fadeSlider.setTextBoxStyle(juce::Slider::TextBoxRight,false,86,22);
        fadeSlider.setTextValueSuffix(" ms");
        fadeSlider.setDoubleClickReturnValue(true,10.);
        fadeSlider.setValue(sample.fadeMs.load(),juce::dontSendNotification);
        fadeSlider.onValueChange=[this]{
            processor.sampleSource().fadeMs.store(float(fadeSlider.getValue()));
            waveformView.repaint();
        };
        addAndMakeVisible(trimOnLoad);addAndMakeVisible(trimAgain);
        addAndMakeVisible(fadeLabel);addAndMakeVisible(fadeSlider);
        sourcePanel.updateState();
        addAndMakeVisible(sourcePanel);
        scanLabel.setText("SCAN",juce::dontSendNotification);
        timeLabel.setText("Time",juce::dontSendNotification);
        for(auto* label : {&scanLabel,&timeLabel,&pitchLabel}){
            label->setFont(juce::FontOptions(15.f,juce::Font::bold));
            label->setColour(juce::Label::textColourId,juce::Colour(0xffefbf7b));
            addAndMakeVisible(*label);
        }
        scanChoice.addItemList(juce::StringArray{"Hold","Forward","Backward","Ping Pong","Random","Drift"},1);
        scanChoice.setSelectedId(processor.scanMode.load()+1,juce::dontSendNotification);
        scanChoice.onChange=[this]{processor.scanMode.store(scanChoice.getSelectedId()-1);};
        addAndMakeVisible(scanChoice);
        clock11.addItemList(juce::StringArray{"Free","1/16","1/8","1/4","1/2","4 beats","8 beats","16 beats"},1);
        clock11.setSelectedId(processor.perf11.sync.load()+1,juce::dontSendNotification);
        clock11.onChange=[this]{processor.perf11.sync=std::max(0,clock11.getSelectedId()-1);};
        addAndMakeVisible(clock11);
        duration11.setColour(juce::Label::textColourId,juce::Colour(0xff9bebcf));
        duration11.setJustificationType(juce::Justification::centredLeft);
        addChildComponent(duration11);
        scanPeriod.setSliderStyle(juce::Slider::LinearHorizontal);
        scanPeriod.setRange(0.1,30.0,0.1);
        scanPeriod.setSkewFactorFromMidPoint(4.0);
        scanPeriod.setTextBoxStyle(juce::Slider::TextBoxRight,false,72,22);
        scanPeriod.setTextValueSuffix(" s");
        scanPeriod.setValue(processor.scanSeconds.load(),juce::dontSendNotification);
        scanPeriod.onValueChange=[this]{processor.scanSeconds.store(float(scanPeriod.getValue()));};
        addAndMakeVisible(scanPeriod);
        autoPitch.setToggleState(processor.autoRoot.load(),juce::dontSendNotification);
        autoPitch.onClick=[this]{
            processor.autoRoot.store(autoPitch.getToggleState());
            if(autoPitch.getToggleState()) processor.applyDetectedRoot();
        };
        addAndMakeVisible(autoPitch);
        addAndMakeVisible(waveformView);
        addAndMakeVisible(particleView);
        addAndMakeVisible(xyPad);
        addAndMakeVisible(adsrPanel);

        // Granular Knobs
        setupKnob(sizeSlider,      sizeLabel,      " ms");
        setupKnob(densitySlider,   densityLabel,   " Hz");
        setupKnob(spraySlider,     sprayLabel,     "");
        setupKnob(pitchRandSlider, pitchRandLabel, " st");
        setupKnob(panRandSlider,   panRandLabel,   "");
        setupKnob(reverseSlider,   reverseLabel,   " %");

        // Window Shape
        windowShapeCombo.addItem("Hann", 1);
        windowShapeCombo.addItem("Gaussian", 2);
        windowShapeCombo.addItem("Tukey", 3);
        windowShapeCombo.addItem("Triangle", 4);
        windowShapeCombo.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff192f2c));
        windowShapeCombo.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff49635d));
        addAndMakeVisible(windowShapeCombo);

        windowLabel.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        windowLabel.setJustificationType(juce::Justification::centred);
        windowLabel.setColour(juce::Label::textColourId, juce::Colour(0xfff6f3e7));
        addAndMakeVisible(windowLabel);

        // Attachments
        auto& apvts = processor.getAPVTS();
        sizeAttach      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, ParamIDs::grainSize, sizeSlider);
        densityAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, ParamIDs::density, densitySlider);
        sprayAttach     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, ParamIDs::spray, spraySlider);
        pitchRandAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, ParamIDs::pitchRand, pitchRandSlider);
        panRandAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, ParamIDs::panRand, panRandSlider);
        reverseAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, ParamIDs::reverseProb, reverseSlider);
        windowShapeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, ParamIDs::envelopeShape, windowShapeCombo);

        // Tab buttons
        btnTabFX.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff233b37));
        btnTabFX.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff795126));
        btnTabFX.setClickingTogglesState(true);
        btnTabFX.setRadioGroupId(2001);
        btnTabFX.setToggleState(true, juce::dontSendNotification);
        btnTabFX.onClick = [this]() { switchTab(true); };
        addAndMakeVisible(btnTabFX);

        btnTabMod.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff233b37));
        btnTabMod.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff236458));
        btnTabMod.setClickingTogglesState(true);
        btnTabMod.setRadioGroupId(2001);
        btnTabMod.onClick = [this]() { switchTab(false); };
        addAndMakeVisible(btnTabMod);

        addAndMakeVisible(effectsPanel);
        addChildComponent(modulationPanel);

        // Virtual Keyboard
        keyboardComponent.setColour(juce::MidiKeyboardComponent::textLabelColourId, juce::Colour(0xfffaf5e8));
        keyboardComponent.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour(0xff546661));
        keyboardComponent.setColour(juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour(0xff081210));
        keyboardComponent.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour(0xaa8ce1ce));
        keyboardComponent.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour(0x338ce1ce));
        addAndMakeVisible(keyboardComponent);

        seen9=processor.loaded9.load();
        switchTab(processor.showFx.load());
        
        

        displayedRevision = processor.getSynthEngine().getSampleBuffer().getWaveformRevision();
        waveformView.refresh();

        startTimerHz(30);
    }

    LayerView9::~LayerView9()
    {
        stopTimer();
        // JUCE saves a single combined session.
        setLookAndFeel(nullptr);
    }

    void LayerView9::setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& suffix)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 88, 20);
        slider.setTextValueSuffix(suffix);
        addAndMakeVisible(slider);

        label.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(0xfff6f3e7));
        addAndMakeVisible(label);
    }

    void LayerView9::switchTab(bool showFX)
    {
        processor.showFx.store(showFX);
        effectsPanel.setVisible(showFX);
        modulationPanel.setVisible(!showFX);
        btnTabFX.setToggleState(showFX, juce::dontSendNotification);
        btnTabMod.setToggleState(!showFX, juce::dontSendNotification);
    }


    void LayerView9::variation12(){
        juce::PopupMenu menu;
        const juce::StringArray labels{"Size","Density","Spray","Pitch random","Pan spread","Reverse","Window"};
        int mask=processor.perf11.locks.load();
        menu.addItem(1,"Randomize unlocked",mask!=127);
        menu.addItem(2,"Undo last variation",canUndo12&&undoLoad12==processor.loaded9.load()&&undoRev12==processor.sampleSource().getWaveformRevision());
        menu.addSectionHeader("Locked parameters");
        for(int i=0;i<7;++i)menu.addItem(10+i,labels[i],true,(mask&(1<<i))!=0);
        menu.addSeparator();menu.addItem(3,"Unlock all");
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&dice12),
            [self=juce::Component::SafePointer<LayerView9>(this)](int id){
                if(!self||id==0)return;
                auto& p=self->processor;
                if(id>=10){p.perf11.locks.fetch_xor(1<<(id-10));return;}
                if(id==3){p.perf11.locks=0;return;}
                if(id==2&&(!self->canUndo12||self->undoRev12!=p.sampleSource().getWaveformRevision()||self->undoLoad12!=p.loaded9.load()))return;
                const juce::String keys[]={ParamIDs::grainSize,ParamIDs::density,ParamIDs::spray,ParamIDs::pitchRand,ParamIDs::panRand,ParamIDs::reverseProb,ParamIDs::envelopeShape};
                auto& rng=juce::Random::getSystemRandom();
                float values[]={35+225*rng.nextFloat(),6+42*rng.nextFloat(),.6f*rng.nextFloat(),
                    1.5f*rng.nextFloat(),rng.nextFloat(),.45f*rng.nextFloat(),float(rng.nextInt(4))};
                if(id==1){
                    self->undoMask12=p.perf11.locks.load();
                    self->undoRev12=p.sampleSource().getWaveformRevision();self->undoLoad12=p.loaded9.load();
                }
                for(int i=0;i<7;i++){
                    if(self->undoMask12&(1<<i))continue;
                    if(auto* param=p.getAPVTS().getParameter(keys[i])){
                        if(id==1)self->before12[i]=param->getValue();
                        auto v=id==1?param->convertTo0to1(values[i]):self->before12[i];
                        param->beginChangeGesture();param->setValueNotifyingHost(v);param->endChangeGesture();
                    }
                }
                self->canUndo12=id==1;
            });
    }

    void LayerView9::browse12(){
        using File=juce::File;
        auto settings=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Fuimadane").getChildFile("Granular Synth");
        auto favFile=settings.getChildFile("favourites.txt");
        auto favourites=juce::StringArray::fromLines(favFile.loadFileAsString());
        auto user=File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("Fuimadane").getChildFile("Granular Synth");
        juce::PopupMenu menu,favs,library;
        struct Entry { juce::String key; int factory; File file; };
        std::vector<Entry> list;
        auto add=[&](juce::PopupMenu& group,const juce::String& name,const juce::String& key,int index,File file){
            list.push_back({key,index,file});
            const int id=int(list.size())*2;
            const bool starred=favourites.contains(key);
            juce::PopupMenu actions;
            actions.addItem(id,index>=0?"Load into layer":"Open preset");
            actions.addItem(id+1,starred?"Remove from favourites":"Add to favourites");
            group.addSubMenu((starred?juce::String("* "):juce::String())+name,actions);
            if(starred)favs.addSubMenu(name,actions);
        };
        const auto& presets=getFactorySynthPresets();
        juce::StringArray categories;
        for(const auto& item:presets)categories.addIfNotAlreadyThere(juce::String(item.category));
        for(auto category:categories){
            juce::PopupMenu group;
            for(int i=0;i<int(presets.size());++i){
                auto& item=presets[size_t(i)];
                if(category!=juce::String(item.category))continue;
                juce::String name(item.name);
                add(group,name,"Factory/"+category+"/"+name,i,File());
            }
            library.addSubMenu(category,group);
        }
        auto folder=files.currentFolder12();
        auto addFiles=[&](const File& dir,juce::PopupMenu& group){
            juce::Array<File> found;
            dir.findChildFiles(found,File::findFiles,false,"*.fui13;*.fui10;*.fui9;*.fuisynth");
            juce::StringArray names;
            for(auto& f:found)names.add(f.getFullPathName());
            names.sort(true);
            for(auto& path:names)add(group,File(path).getFileName(),path,-1,File(path));
        };
        juce::PopupMenu users,other;
        addFiles(user,users);
        if(folder!=user)addFiles(folder,other);
        for(auto& path:favourites){
            if(!File::isAbsolutePath(path))continue;
            File f(path);
            if(f.getParentDirectory()!=user&&f.getParentDirectory()!=folder&&f.existsAsFile())
                add(other,f.getFileName(),path,-1,f);
        }
        menu.addSectionHeader(juce::String::fromUTF8("FUIMADANE – SEIÐR"));
        menu.addSubMenu("Favourites",favs,favs.getNumItems()>0);
        menu.addSubMenu("Factory by category",library);
        menu.addSubMenu("My presets",users,users.getNumItems()>0);
        if(other.getNumItems()>0)menu.addSubMenu("Other files",other);
        menu.addSeparator();menu.addItem(1,"Open file...");
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&browser12),
            [self=juce::Component::SafePointer<LayerView9>(this),list=std::move(list),favFile](int id){
                if(!self||id<=0)return;
                if(id==1){self->files.choose12();return;}
                auto index=size_t(id/2-1);
                if(index>=list.size())return;
                const auto& e=list[index];
                if(id%2){
                    auto saved=juce::StringArray::fromLines(favFile.loadFileAsString());
                    saved.removeEmptyStrings();
                    if(saved.contains(e.key))saved.removeString(e.key);else saved.add(e.key);
                    favFile.getParentDirectory().createDirectory();
                    if(!favFile.replaceWithText(saved.joinIntoString("\n")))
                        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Fuimadane","Could not save favourites.");
                }else if(e.factory<0)self->files.open12(e.file);
                else {self->canUndo12=false;self->presetBar.select12(e.factory);}
            });
    }

    void LayerView9::paint(juce::Graphics& g)
    {
        g.fillAll(juce::Colour(0xff0e1918));
    }

    void LayerView9::resized()
    {
        auto bounds = getLocalBounds();

        // 1. Header (Preset bar)
        auto header=bounds.removeFromTop(46);
        panicBtn12.setBounds(header.removeFromRight(70).reduced(3,6));
        files.setBounds(header.removeFromRight(171));
        browser12.setBounds(header.removeFromRight(87).reduced(2,6));
        presetBar.setBounds(header);

        // 2. Virtual Keyboard at bottom
        keyboardComponent.setBounds(bounds.removeFromBottom(68));

        // 3. Effects / Modulation section at bottom
        auto bottomArea = bounds.removeFromBottom(184);
        auto tabBtnArea = bottomArea.removeFromTop(24).reduced(8, 0);
        btnTabFX.setBounds(tabBtnArea.removeFromLeft(110));
        tabBtnArea.removeFromLeft(6);
        btnTabMod.setBounds(tabBtnArea.removeFromLeft(120));
        tabBtnArea.removeFromLeft(14);
        trimOnLoad.setBounds(tabBtnArea.removeFromLeft(148));
        trimAgain.setBounds(tabBtnArea.removeFromLeft(104));
        tabBtnArea.removeFromLeft(10);
        fadeLabel.setBounds(tabBtnArea.removeFromLeft(110));
        fadeSlider.setBounds(tabBtnArea);

        effectsPanel.setBounds(bottomArea.reduced(8, 2));
        modulationPanel.setBounds(bottomArea.reduced(8, 2));

        // 4. Source selection bar
        sourcePanel.setBounds(bounds.removeFromTop(60).reduced(8, 2));
        auto row=bounds.removeFromTop(34).reduced(12,3);
        scanLabel.setBounds(row.removeFromLeft(47));
        freeze12.setBounds(row.removeFromLeft(76).reduced(2,0));
        dice12.setBounds(row.removeFromLeft(61).reduced(2,0));
        scanChoice.setBounds(row.removeFromLeft(127));
        row.removeFromLeft(12);
        clock11.setBounds(row.removeFromLeft(108).reduced(2,0));
        timeLabel.setBounds(row.removeFromLeft(44));
        pitchLabel.setBounds(row.removeFromRight(148));
        autoPitch.setBounds(row.removeFromRight(128));
        scanPeriod.setBounds(row.reduced(8,0));duration11.setBounds(row.reduced(3,0));

        // 5. Granular Knobs Row
        auto knobsArea = bounds.removeFromBottom(84).reduced(8, 4);

        int totalItems = 7;
        int itemW = knobsArea.getWidth() / totalItems;

        auto placeKnob = [&](juce::Slider& s, juce::Label& l, juce::Rectangle<int> col)
        {
            l.setBounds(col.removeFromTop(18));
            s.setBounds(col);
        };

        placeKnob(sizeSlider, sizeLabel, knobsArea.removeFromLeft(itemW));
        placeKnob(densitySlider, densityLabel, knobsArea.removeFromLeft(itemW));
        placeKnob(spraySlider, sprayLabel, knobsArea.removeFromLeft(itemW));
        placeKnob(pitchRandSlider, pitchRandLabel, knobsArea.removeFromLeft(itemW));
        placeKnob(panRandSlider, panRandLabel, knobsArea.removeFromLeft(itemW));
        placeKnob(reverseSlider, reverseLabel, knobsArea.removeFromLeft(itemW));

        // Window shape combo in last column
        auto windowCol = knobsArea;
        windowLabel.setBounds(windowCol.removeFromTop(18));
        windowCol.removeFromTop(12);
        windowShapeCombo.setBounds(windowCol.removeFromTop(24).reduced(6, 0));

        // 6. Middle Section: XY Pad (Left) | Waveform & Particles (Center) | ADSR (Right)
        auto midArea = bounds.reduced(8, 4);
        xyPad.setBounds(midArea.removeFromLeft(220));
        midArea.removeFromLeft(8);

        adsrPanel.setBounds(midArea.removeFromRight(316));
        midArea.removeFromRight(8);

        // Center split: Waveform (top) + Particles (bottom)
        int centerH = midArea.getHeight() * 61 / 100;
        waveformView.setBounds(midArea.removeFromTop(centerH - 3));
        midArea.removeFromTop(6);
        particleView.setBounds(midArea);
    }

    void LayerView9::timerCallback()
    {
        if(!isShowing())return;
        syncTitle14();if(seen9!=processor.loaded9.load()){
            seen9=processor.loaded9.load();
            syncTitle14();
        }
        auto& apvts = processor.master().getAPVTS();
        scanChoice.setSelectedId(processor.scanMode.load()+1,juce::dontSendNotification);
        freeze12.setToggleState(processor.perf11.frozen.load(),juce::dontSendNotification);
        const int rateMode=processor.perf11.sync.load();
        clock11.setSelectedId(rateMode+1,juce::dontSendNotification);
        const float tempo=processor.master().perf11.host.load();
        bool synced=rateMode>0&&tempo>0;
        scanPeriod.setVisible(!synced);duration11.setVisible(synced);
        timeLabel.setText(synced?"Sync":"Time",juce::dontSendNotification);
        if(synced){
            duration11.setText(juce::String(Fui::Performance11::period(rateMode,tempo,4.),3)+" s  /  "+juce::String(tempo,1)+" BPM",juce::dontSendNotification);
        }else if(!scanPeriod.isMouseButtonDown() && !scanPeriod.hasKeyboardFocus(true))
            scanPeriod.setValue(processor.scanSeconds.load(),juce::dontSendNotification);
        autoPitch.setToggleState(processor.autoRoot.load(),juce::dontSendNotification);
        auto& source8=processor.sampleSource();
        trimAgain.setEnabled(source8.isSampleLoaded());
        trimOnLoad.setToggleState(source8.autoTrim.load(),juce::dontSendNotification);
        if(!fadeSlider.isMouseButtonDown()&&!fadeSlider.hasKeyboardFocus(true))
            fadeSlider.setValue(source8.fadeMs.load(),juce::dontSendNotification);
        const auto revision = processor.getSynthEngine().getSampleBuffer().getWaveformRevision();
        const float positionNow = processor.visiblePosition.load();
        const int detected = processor.getSynthEngine().getSampleBuffer().isSampleLoaded() ? processor.foundNote.load() : -2;
        if(detected!=shownNote){
            shownNote=detected;
            juce::String info="Load a sample";
            if(detected==-1) info="Pitch unclear";
            if(detected>=0) info=juce::String("Pitch: ")+juce::MidiMessage::getMidiNoteName(detected,true,true,3)
                +"  ("+juce::String(detected)+")";
            pitchLabel.setText(info,juce::dontSendNotification);
        }
        const float sprayNow = processor.visibleSpray.load();
        if (revision != displayedRevision)
        {
            displayedRevision = revision;
            waveformView.refresh();
            sourcePanel.updateState();
        }
        else if (positionNow != displayedPosition || sprayNow != displayedSpray)
            waveformView.repaint();
        displayedPosition = positionNow;
        displayedSpray = sprayNow;

        const auto* pX = apvts.getRawParameterValue(ParamIDs::xyX);
        const auto* pY = apvts.getRawParameterValue(ParamIDs::xyY);

        float macroX = pX ? pX->load(std::memory_order_relaxed) : 0.5f;
        float macroY = pY ? pY->load(std::memory_order_relaxed) : 0.5f;

        float xyMod[static_cast<int>(GranularLab::XYTarget::NumTargets)] = { 0.0f };

        std::atomic<float>* pXTargets[4] = {
            apvts.getRawParameterValue(ParamIDs::xyXTarget1),
            apvts.getRawParameterValue(ParamIDs::xyXTarget2),
            apvts.getRawParameterValue(ParamIDs::xyXTarget3),
            apvts.getRawParameterValue(ParamIDs::xyXTarget4)
        };
        std::atomic<float>* pXDepths[4] = {
            apvts.getRawParameterValue(ParamIDs::xyXDepth1),
            apvts.getRawParameterValue(ParamIDs::xyXDepth2),
            apvts.getRawParameterValue(ParamIDs::xyXDepth3),
            apvts.getRawParameterValue(ParamIDs::xyXDepth4)
        };
        std::atomic<float>* pYTargets[4] = {
            apvts.getRawParameterValue(ParamIDs::xyYTarget1),
            apvts.getRawParameterValue(ParamIDs::xyYTarget2),
            apvts.getRawParameterValue(ParamIDs::xyYTarget3),
            apvts.getRawParameterValue(ParamIDs::xyYTarget4)
        };
        std::atomic<float>* pYDepths[4] = {
            apvts.getRawParameterValue(ParamIDs::xyYDepth1),
            apvts.getRawParameterValue(ParamIDs::xyYDepth2),
            apvts.getRawParameterValue(ParamIDs::xyYDepth3),
            apvts.getRawParameterValue(ParamIDs::xyYDepth4)
        };

        for (int s = 0; s < 4; ++s)
        {
            if (pXTargets[s] && pXDepths[s])
            {
                int t = static_cast<int>(pXTargets[s]->load(std::memory_order_relaxed));
                float d = pXDepths[s]->load(std::memory_order_relaxed);
                if (t > 0 && t < static_cast<int>(GranularLab::XYTarget::NumTargets))
                    xyMod[t] += macroX * d;
            }

            if (pYTargets[s] && pYDepths[s])
            {
                int t = static_cast<int>(pYTargets[s]->load(std::memory_order_relaxed));
                float d = pYDepths[s]->load(std::memory_order_relaxed);
                if (t > 0 && t < static_cast<int>(GranularLab::XYTarget::NumTargets))
                    xyMod[t] += macroY * d;
            }
        }

        auto updateSlider = [&](juce::Slider& s, GranularLab::XYTarget target)
        {
            float mod = xyMod[static_cast<int>(target)];
            float cur = static_cast<float>(s.getProperties().getWithDefault("macroMod", 0.0f));
            if (std::abs(mod - cur) > 0.001f)
            {
                s.getProperties().set("macroMod", mod);
                s.repaint();
            }
        };

        updateSlider(densitySlider, GranularLab::XYTarget::Density);
        updateSlider(sizeSlider, GranularLab::XYTarget::GrainSize);
        updateSlider(spraySlider, GranularLab::XYTarget::Spray);
        updateSlider(pitchRandSlider, GranularLab::XYTarget::Pitch);
        updateSlider(panRandSlider, GranularLab::XYTarget::Pan);
        updateSlider(reverseSlider, GranularLab::XYTarget::ReverseProb);

        effectsPanel.updateMacroModulations(xyMod);
    }
}
