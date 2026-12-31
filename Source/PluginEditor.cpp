#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace GranularLab
{
    GranularLabAudioProcessorEditor::GranularLabAudioProcessorEditor(GranularLabAudioProcessor& p)
        : AudioProcessorEditor(&p),
          processorRef(p),
          presetBar(p.getAPVTS()),
          xyPad(p.getAPVTS()),
          waveformView(p.getGranularEngine().getAudioBuffer(), p.getAPVTS()),
          particleView(p.getGranularEngine()),
          effectsPanel(p.getAPVTS()),
          modulationPanel(p.getAPVTS())
    {
        setLookAndFeel(&customLookAndFeel);

        addAndMakeVisible(presetBar);
        addAndMakeVisible(files);
        files.onTitle=[this](juce::String s){presetBar.showUser(s);};
        processorRef.trace71("Creating FX controls");
        scan.addItemList(juce::StringArray{"Hold","Forward","Backward","Ping Pong","Random","Drift"},1);
        scan.onChange=[this]{processorRef.scanMode.store(scan.getSelectedId()-1);};
        addAndMakeVisible(scan);
        period.setSliderStyle(juce::Slider::LinearHorizontal);
        period.setRange(.1,30.,.1);period.setSkewFactorFromMidPoint(4.);
        period.setTextBoxStyle(juce::Slider::TextBoxRight,false,72,23);
        period.setTextValueSuffix(" s");
        period.onValueChange=[this]{processorRef.scanSeconds.store(float(period.getValue()));};
        addAndMakeVisible(period);
        scanTitle.setText("SCAN",juce::dontSendNotification);
        for(auto* label:{&status,&scanTitle}){
            label->setColour(juce::Label::textColourId,juce::Colour(0xffefbf7b));
            label->setFont(juce::FontOptions(15.f,juce::Font::bold));addAndMakeVisible(*label);
        }
        resetLoop.onClick=[this]{processorRef.getGranularEngine().getAudioBuffer().setLimits(0,1);};
        resetLoop.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff236458));addAndMakeVisible(resetLoop);
        addAndMakeVisible(xyPad);
        addAndMakeVisible(waveformView);
        addAndMakeVisible(particleView);

        // Setup Main Knobs
        setupKnob(knobGrainSize, ParamIDs::grainSize, "SIZE");
        setupKnob(knobDensity, ParamIDs::density, "DENSITY");
        setupKnob(knobPosition, ParamIDs::position, "POSITION");
        setupKnob(knobSpray, ParamIDs::spray, "SPRAY");
        setupKnob(knobPitch, ParamIDs::pitch, "PITCH");
        setupKnob(knobPitchRand, ParamIDs::pitchRand, "P. RAND");
        setupKnob(knobPan, ParamIDs::pan, "PAN");
        setupKnob(knobPanRand, ParamIDs::panRand, "SPREAD");
        setupKnob(knobReverse, ParamIDs::reverseProb, "REVERSE");
        setupKnob(knobFeedback, ParamIDs::feedback, "FEEDBACK");
        setupKnob(knobMix, ParamIDs::mix, "DRY/WET");
        setupKnob(knobOutput, ParamIDs::outputGain, "OUTPUT");

        // Freeze Button
        addAndMakeVisible(btnFreeze);
        freezeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            processorRef.getAPVTS(), ParamIDs::freeze, btnFreeze);

        // Window Shape
        comboWindow.addItem("Hann", 1);
        comboWindow.addItem("Gaussian", 2);
        comboWindow.addItem("Tukey", 3);
        comboWindow.addItem("Triangle", 4);
        addAndMakeVisible(comboWindow);
        windowAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processorRef.getAPVTS(), ParamIDs::envelopeShape, comboWindow);

        // Bottom Deck
        addAndMakeVisible(tabEffectsBtn);
        addAndMakeVisible(tabModBtn);
        addAndMakeVisible(effectsPanel);
        addChildComponent(modulationPanel);

        tabEffectsBtn.onClick = [this]()
        {
            showingEffectsTab = true; processorRef.showFx.store(true);
            effectsPanel.setVisible(true);
            modulationPanel.setVisible(false);
            tabEffectsBtn.setColour(juce::TextButton::buttonColourId, CustomLookAndFeel::accentViolet().withAlpha(0.4f));
            tabModBtn.setColour(juce::TextButton::buttonColourId, CustomLookAndFeel::bgCardLight());
            repaint();
        };

        tabModBtn.onClick = [this]()
        {
            showingEffectsTab = false; processorRef.showFx.store(false);
            effectsPanel.setVisible(false);
            modulationPanel.setVisible(true);
            tabModBtn.setColour(juce::TextButton::buttonColourId, CustomLookAndFeel::accentViolet().withAlpha(0.4f));
            tabEffectsBtn.setColour(juce::TextButton::buttonColourId, CustomLookAndFeel::bgCardLight());
            repaint();
        };

        tabEffectsBtn.setColour(juce::TextButton::buttonColourId, CustomLookAndFeel::accentViolet().withAlpha(0.4f));
        tabModBtn.setColour(juce::TextButton::buttonColourId, CustomLookAndFeel::bgCardLight());

        setSize(processorRef.viewW.load(), processorRef.viewH.load());
        setResizable(true, true);
        setResizeLimits(960, 720, 1400, 1000);

        if(!processorRef.showFx.load())tabModBtn.onClick();
        if(processorRef.recalled)presetBar.showUser("Last session");
        processorRef.trace71("Editor ready");
        startTimerHz(60);
    }

    GranularLabAudioProcessorEditor::~GranularLabAudioProcessorEditor()
    {
        stopTimer();
        processorRef.trace71("Editor closing");
        setLookAndFeel(nullptr);
    }

    void GranularLabAudioProcessorEditor::setupKnob(KnobWithLabel& k, const juce::String& paramId, const juce::String& labelText)
    {
        k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 16);
        k.label.setText(labelText, juce::dontSendNotification);
        k.label.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        k.label.setJustificationType(juce::Justification::centred);
        k.label.setColour(juce::Label::textColourId, juce::Colour(0xffedf2fa));

        addAndMakeVisible(k.slider);
        addAndMakeVisible(k.label);

        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processorRef.getAPVTS(), paramId, k.slider);
    }

    void GranularLabAudioProcessorEditor::paint(juce::Graphics& g)
    {
        g.fillAll(CustomLookAndFeel::bgDark());

        // Header separator
        g.setColour(CustomLookAndFeel::border());
        g.drawHorizontalLine(44, 0.0f, static_cast<float>(getWidth()));

        // Middle deck card background
        auto bounds = getLocalBounds();
        bounds.removeFromTop(48);
        int middleY = 48 + 320 + 8;
        auto middleStrip = juce::Rectangle<float>(12.0f, static_cast<float>(middleY),
                                                  static_cast<float>(getWidth() - 24), 110.0f);
        g.setColour(CustomLookAndFeel::bgCard());
        g.fillRoundedRectangle(middleStrip, 6.0f);
        g.setColour(CustomLookAndFeel::border());
        g.drawRoundedRectangle(middleStrip, 6.0f, 1.0f);
    }

    void GranularLabAudioProcessorEditor::resized()
    {
        auto bounds = getLocalBounds();

        // 1. Header Bar
        auto head=bounds.removeFromTop(44);
        files.setBounds(head.removeFromRight(160));presetBar.setBounds(head);
        auto strip=bounds.removeFromTop(38).reduced(12,4);
        btnFreeze.setBounds(strip.removeFromLeft(134));
        status.setBounds(strip.removeFromLeft(202));
        scanTitle.setBounds(strip.removeFromLeft(60));
        scan.setBounds(strip.removeFromLeft(154));
        resetLoop.setBounds(strip.removeFromRight(132));
        period.setBounds(strip.reduced(10,0));
        bounds.removeFromTop(6);

        // 2. Main Visual Deck (Top section: Height ~320px)
        auto visualArea = bounds.removeFromTop(272).reduced(12, 0);
        int xyWidth = static_cast<int>(visualArea.getWidth() * 0.44f);
        xyPad.setBounds(visualArea.removeFromLeft(xyWidth));

        visualArea.removeFromLeft(10); // spacing
        int halfH = (visualArea.getHeight() - 8) * 61 / 100;
        waveformView.setBounds(visualArea.removeFromTop(halfH));
        visualArea.removeFromTop(8);
        particleView.setBounds(visualArea);

        bounds.removeFromTop(10);

        // 3. Middle Strip: Main Granular Knobs (Height ~110px)
        auto middleArea = bounds.removeFromTop(110).reduced(16, 4);

        // Freeze & Window shape controls on left side of strip
        auto leftSide = middleArea.removeFromLeft(90).reduced(4);
        leftSide.removeFromTop(29);
        leftSide.removeFromTop(8);
        comboWindow.setBounds(leftSide.removeFromTop(24));

        middleArea.removeFromLeft(12);

        // 12 knobs evenly distributed
        std::array<KnobWithLabel*, 12> knobs = {
            &knobGrainSize, &knobDensity, &knobPosition, &knobSpray,
            &knobPitch, &knobPitchRand, &knobPan, &knobPanRand,
            &knobReverse, &knobFeedback, &knobMix, &knobOutput
        };

        int knobW = middleArea.getWidth() / static_cast<int>(knobs.size());
        for (auto* k : knobs)
        {
            auto col = middleArea.removeFromLeft(knobW).reduced(2);
            k->label.setBounds(col.removeFromTop(18));
            k->slider.setBounds(col);
        }

        bounds.removeFromTop(10);

        // 4. Bottom Section: Tabs + Effects / Modulation (Remaining height)
        auto bottomDeck = bounds.reduced(12, 6);
        auto tabRow = bottomDeck.removeFromTop(28);
        tabEffectsBtn.setBounds(tabRow.removeFromLeft(280).reduced(2));
        tabModBtn.setBounds(tabRow.removeFromLeft(220).reduced(2));

        bottomDeck.removeFromTop(4);
        effectsPanel.setBounds(bottomDeck);
        modulationPanel.setBounds(bottomDeck);
    }

    void GranularLabAudioProcessorEditor::checkStandaloneWindow()
    {
        auto* window = findParentComponentOfClass<juce::ResizableWindow>();
        const bool active = window != nullptr && window->isOnDesktop()
                         && window->isVisible() && !window->isMinimised()
                         && !window->isFullScreen() && isVisible();
       #if FUI_X11_WINDOW_GUARD
        const auto now = juce::Time::getMillisecondCounterHiRes();
        if (window != nullptr && window->isOnDesktop() && now >= nextNativeCheck)
        {
            nextNativeCheck = now + (startupChecks < 60 ? 150.0 : 500.0);
            if (startupChecks < 60) ++startupChecks;
            if (auto* peer = window->getPeer())
            {
                if (startupChecks == 1) processorRef.trace71("FX native X11 guard started");
                const auto scale = peer->getPlatformScaleFactor() * juce::Desktop::getInstance().getGlobalScaleFactor();
                const auto w = juce::roundToInt((processorRef.viewW.load() + 8) * scale);
                const auto h = juce::roundToInt((processorRef.viewH.load() + 34 + juce::jlimit(0, 100, getY())) * scale);
                if (nativeWindow.poll(peer->getNativeHandle(), w, h))
                {
                    processorRef.trace71("FX native X11 resize requested");
                    window->repaint();
                }
            }
        }
       #endif
        const auto action = windowGuard.observe(active, getWidth(), getHeight(),
            active ? window->getWidth() : 0, active ? window->getHeight() : 0);
        if (action == FxWindowGuard::Action::remember)
        {
            processorRef.viewW.store(getWidth());
            processorRef.viewH.store(getHeight());
        }
        if (window == nullptr || action != FxWindowGuard::Action::repair) return;

        const int w = juce::jlimit(960, 1400, processorRef.viewW.load());
        const int h = juce::jlimit(720, 1000, processorRef.viewH.load());
        processorRef.trace71("Repair FX window " + juce::String(window->getWidth()) + "x"
            + juce::String(window->getHeight()) + " editor " + juce::String(getWidth())
            + "x" + juce::String(getHeight()));
        // The standalone wrapper can include JUCE's muted-input notification above the editor.
        const int banner = juce::jlimit(0, 100, getY());
        setSize(w, h);
        window->setContentComponentSize(w, h + banner);
        if (auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(window->getScreenBounds()))
        {
            const auto area = display->userArea;
            const auto x = juce::jlimit(area.getX(), juce::jmax(area.getX(), area.getRight() - window->getWidth()), window->getX());
            const auto y = juce::jlimit(area.getY(), juce::jmax(area.getY(), area.getBottom() - window->getHeight()), window->getY());
            window->setTopLeftPosition(x, y);
        }
        window->repaint();
    }

    void GranularLabAudioProcessorEditor::timerCallback()
    {
        const bool standalone = processorRef.wrapperType == juce::AudioProcessor::wrapperType_Standalone;
        if (standalone) checkStandaloneWindow();
        if(isShowing()){
            if(!loggedVisible){processorRef.trace71("Window visible");loggedVisible=true;}
            if (!standalone) { processorRef.viewW.store(getWidth());processorRef.viewH.store(getHeight()); }
        }
        auto& fx=processorRef;auto& ring=fx.getGranularEngine().getAudioBuffer();
        bool frozen=ring.getFrozen();
        status.setText(juce::String(frozen?"FROZEN   ":"LIVE   ")+juce::String(ring.seconds.load(),2)+" s",juce::dontSendNotification);
        scan.setSelectedId(fx.scanMode.load()+1,juce::dontSendNotification);
        if(!period.isMouseButtonDown()&&!period.hasKeyboardFocus(true))
            period.setValue(fx.scanSeconds.load(),juce::dontSendNotification);
        knobFeedback.slider.setEnabled(!frozen);
        period.setEnabled(fx.scanMode.load()!=0);
        auto& apvts = processorRef.getAPVTS();

        const auto* pX = apvts.getRawParameterValue(ParamIDs::xyX);
        const auto* pY = apvts.getRawParameterValue(ParamIDs::xyY);

        float macroX = pX ? pX->load(std::memory_order_relaxed) : 0.5f;
        float macroY = pY ? pY->load(std::memory_order_relaxed) : 0.5f;

        float xyMod[static_cast<int>(XYTarget::NumTargets)] = { 0.0f };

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
                if (t > 0 && t < static_cast<int>(XYTarget::NumTargets))
                    xyMod[t] += macroX * d;
            }

            if (pYTargets[s] && pYDepths[s])
            {
                int t = static_cast<int>(pYTargets[s]->load(std::memory_order_relaxed));
                float d = pYDepths[s]->load(std::memory_order_relaxed);
                if (t > 0 && t < static_cast<int>(XYTarget::NumTargets))
                    xyMod[t] += macroY * d;
            }
        }

        auto updateSlider = [&](juce::Slider& s, XYTarget target)
        {
            float mod = xyMod[static_cast<int>(target)];
            float cur = static_cast<float>(s.getProperties().getWithDefault("macroMod", 0.0f));
            if (std::abs(mod - cur) > 0.001f)
            {
                s.getProperties().set("macroMod", mod);
                s.repaint();
            }
        };

        updateSlider(knobDensity.slider, XYTarget::Density);
        updateSlider(knobGrainSize.slider, XYTarget::GrainSize);
        updateSlider(knobPosition.slider, XYTarget::Position);
        updateSlider(knobSpray.slider, XYTarget::Spray);
        updateSlider(knobPitch.slider, XYTarget::Pitch);
        updateSlider(knobPan.slider, XYTarget::Pan);
        updateSlider(knobReverse.slider, XYTarget::ReverseProb);
        updateSlider(knobMix.slider, XYTarget::Mix);

        effectsPanel.updateMacroModulations(xyMod);
    }
}

