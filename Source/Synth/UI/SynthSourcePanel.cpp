#include "SynthSourcePanel.h"
#include "../SynthProcessor.h"

namespace GranularSynthLab
{
    SynthSourcePanel::SynthSourcePanel(SynthProcessor& p)
        : processor(p)
    {
        // Source Mode buttons
        oscModeBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2d4743));
        oscModeBtn.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff795126));
        oscModeBtn.setClickingTogglesState(true);
        oscModeBtn.setRadioGroupId(1001);
        oscModeBtn.setToggleState(true, juce::dontSendNotification);
        oscModeBtn.onClick = [this]()
        {
            if (oscModeBtn.getToggleState())
            {
                processor.setOscillatorShape(processor.sampleSource().getCurrentOscShape());
                updateState();
            }
        };
        addAndMakeVisible(oscModeBtn);

        sampleModeBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2d4743));
        sampleModeBtn.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff236458));
        sampleModeBtn.setClickingTogglesState(true);
        sampleModeBtn.setRadioGroupId(1001);
        sampleModeBtn.onClick = [this]()
        {
            if (sampleModeBtn.getToggleState())
            {
                if(!processor.usingFile())openFileBrowser();
                updateState();
            }
        };
        addAndMakeVisible(sampleModeBtn);

        // Shape buttons setup
        auto setupShapeBtn = [this](juce::TextButton& btn, OscShape shape, int id)
        {
            btn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff233b37));
            btn.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff236458));
            btn.setClickingTogglesState(true);
            btn.setRadioGroupId(1002);
            btn.onClick = [this, shape]() { setOscShape(shape); };
            addAndMakeVisible(btn);
        };

        setupShapeBtn(sawBtn,   OscShape::Supersaw,     1);
        setupShapeBtn(sineBtn,  OscShape::Sine,         2);
        setupShapeBtn(triBtn,   OscShape::Triangle,     3);
        setupShapeBtn(sqrBtn,   OscShape::Square,       4);
        setupShapeBtn(noiseBtn, OscShape::Noise,        5);
        setupShapeBtn(fmBtn,    OscShape::FMBell,       6);
        setupShapeBtn(vocalBtn, OscShape::VocalFormant, 7);
        sawBtn.setToggleState(true, juce::dontSendNotification);

        // Load File button
        loadFileBtn.setButtonText("LOAD SAMPLE...");
        loadFileBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff226758));
        loadFileBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        loadFileBtn.onClick = [this]() { openFileBrowser(); };
        addAndMakeVisible(loadFileBtn);

        // Root Note combo
        for (int n = 36; n <= 84; ++n)
        {
            juce::String noteName = juce::MidiMessage::getMidiNoteName(n, true, true, 3);
            rootNoteBox.addItem(noteName, n - 35);
        }
        rootNoteBox.setSelectedId(60 - 35, juce::dontSendNotification);
        addAndMakeVisible(rootNoteBox);

        // Octave combo
        octaveBox.addItem("-2 Oct", 1);
        octaveBox.addItem("-1 Oct", 2);
        octaveBox.addItem(" 0 Oct", 3);
        octaveBox.addItem("+1 Oct", 4);
        octaveBox.addItem("+2 Oct", 5);
        octaveBox.setSelectedId(3, juce::dontSendNotification);
        addAndMakeVisible(octaveBox);

        // Attachments
        rootNoteAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.getAPVTS(), ParamIDs::rootNote, rootNoteBox);
        octaveAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.getAPVTS(), ParamIDs::octave, octaveBox);

        updateState();
    }

    void SynthSourcePanel::setOscShape(OscShape shape)
    {
        processor.setOscillatorShape(shape);
        updateState();
    }

    void SynthSourcePanel::openFileBrowser()
    {
        static juce::File lastFolder = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
        fileChooser = std::make_unique<juce::FileChooser>(
            "Load audio sample",
            lastFolder,
            "*.wav;*.aiff;*.aif;*.flac;*.ogg;*.mp3");

        auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        fileChooser->launchAsync(flags, [panel = juce::Component::SafePointer<SynthSourcePanel>(this)](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (panel == nullptr || !file.existsAsFile()) return;
            if (panel->processor.loadSampleFile(file))
            {
                lastFolder = file.getParentDirectory();
                panel->updateState();
            }
            else
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                    "Unable to load sample", file.getFileName());
        });
    }

    void SynthSourcePanel::updateState()
    {
        bool isOsc = (processor.getSynthEngine().getSampleBuffer().getSourceMode() == SoundSourceMode::Oscillator);
        oscModeBtn.setToggleState(isOsc, juce::dontSendNotification);
        sampleModeBtn.setToggleState(!isOsc, juce::dontSendNotification);

        sawBtn.setVisible(isOsc);
        sineBtn.setVisible(isOsc);
        triBtn.setVisible(isOsc);
        sqrBtn.setVisible(isOsc);
        noiseBtn.setVisible(isOsc);
        fmBtn.setVisible(isOsc);
        vocalBtn.setVisible(isOsc);

        loadFileBtn.setVisible(true);
        resized();

        if (isOsc)
        {
            auto currentShape = processor.getSynthEngine().getSampleBuffer().getCurrentOscShape();
            sawBtn.setToggleState(currentShape == OscShape::Supersaw, juce::dontSendNotification);
            sineBtn.setToggleState(currentShape == OscShape::Sine, juce::dontSendNotification);
            triBtn.setToggleState(currentShape == OscShape::Triangle, juce::dontSendNotification);
            sqrBtn.setToggleState(currentShape == OscShape::Square, juce::dontSendNotification);
            noiseBtn.setToggleState(currentShape == OscShape::Noise, juce::dontSendNotification);
            fmBtn.setToggleState(currentShape == OscShape::FMBell, juce::dontSendNotification);
            vocalBtn.setToggleState(currentShape == OscShape::VocalFormant, juce::dontSendNotification);
        }

        repaint();
    }

    void SynthSourcePanel::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff132321));
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(juce::Colour(0xff2d4743));
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

        g.setColour(juce::Colour(0xfff6f3e7));
        g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        g.drawText("SOURCE", 10, 6, 80, 14, juce::Justification::left);
        g.drawText("ROOT / OCT", bounds.getRight() - 170, 6, 160, 14, juce::Justification::right);
    }

    void SynthSourcePanel::resized()
    {
        auto area = getLocalBounds().reduced(8, 6);
        area.removeFromTop(17); // Header label space

        auto leftArea = area.removeFromLeft(190);
        oscModeBtn.setBounds(leftArea.removeFromLeft(92));
        leftArea.removeFromLeft(6);
        sampleModeBtn.setBounds(leftArea);

        area.removeFromLeft(12);

        // Right side: Root note and Octave
        auto rightArea = area.removeFromRight(168);
        octaveBox.setBounds(rightArea.removeFromRight(86));
        rightArea.removeFromRight(6);
        rootNoteBox.setBounds(rightArea);

        area.removeFromRight(12);

        // Center: Shape buttons or Load File button
        if (sawBtn.isVisible())
        {
            loadFileBtn.setBounds(area.removeFromLeft(136));
            area.removeFromLeft(8);
            int btnWidth = (area.getWidth() - 6 * 4) / 7;
            sawBtn.setBounds(area.removeFromLeft(btnWidth)); area.removeFromLeft(4);
            sineBtn.setBounds(area.removeFromLeft(btnWidth)); area.removeFromLeft(4);
            triBtn.setBounds(area.removeFromLeft(btnWidth)); area.removeFromLeft(4);
            sqrBtn.setBounds(area.removeFromLeft(btnWidth)); area.removeFromLeft(4);
            noiseBtn.setBounds(area.removeFromLeft(btnWidth)); area.removeFromLeft(4);
            fmBtn.setBounds(area.removeFromLeft(btnWidth)); area.removeFromLeft(4);
            vocalBtn.setBounds(area);
        }
        else
        {
            loadFileBtn.setBounds(area.reduced(10, 0));
        }
    }
}
