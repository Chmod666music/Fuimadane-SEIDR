#include "SynthPresetBar.h"
#include "../../Mark11.h"
#include "../SynthProcessor.h"
#include "../Presets/SynthPresetData.h"

namespace GranularSynthLab
{
    SynthPresetBar::SynthPresetBar(SynthProcessor& p)
        : processor(p)
    {
        presetCombo.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff192f2c));
        presetCombo.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff49635d));

        const auto& presets = getFactorySynthPresets();
        for (size_t i = 0; i < presets.size(); ++i)
        {
            juce::String text = "[" + presets[i].category + "] " + presets[i].name;
            presetCombo.addItem(text, static_cast<int>(i + 1));
        }

        presetCombo.setSelectedId(1, juce::dontSendNotification);
        presetCombo.onChange = [this]() { loadSelectedPreset(); };
        addAndMakeVisible(presetCombo);

        auto setupBtn = [this](juce::TextButton& btn)
        {
            btn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff233b37));
            addAndMakeVisible(btn);
        };

        setupBtn(prevBtn);
        setupBtn(nextBtn);
        setupBtn(initBtn);

        prevBtn.onClick = [this]() { selectPrevPreset(); };
        nextBtn.onClick = [this]() { selectNextPreset(); };
        initBtn.onClick = [this]()
        {
            presetCombo.setSelectedId(1, juce::sendNotification);
        };
    }

    void SynthPresetBar::loadSelectedPreset()
    {
        int id = presetCombo.getSelectedId();
        if (id > 0)
        {
            processor.loadPreset(id - 1);
        }
    }

    void SynthPresetBar::selectPrevPreset()
    {
        int cur = presetCombo.getSelectedId();
        if (cur > 1)
            presetCombo.setSelectedId(cur - 1, juce::sendNotification);
        else
            presetCombo.setSelectedId(presetCombo.getNumItems(), juce::sendNotification);
    }

    void SynthPresetBar::selectNextPreset()
    {
        int cur = presetCombo.getSelectedId();
        if (cur < presetCombo.getNumItems())
            presetCombo.setSelectedId(cur + 1, juce::sendNotification);
        else
            presetCombo.setSelectedId(1, juce::sendNotification);
    }

    void SynthPresetBar::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0a1413));
        g.fillRect(bounds);

        // Subtle bottom border
        g.setColour(juce::Colour(0xff354d47));
        g.drawHorizontalLine(getHeight() - 1, 0, static_cast<float>(getWidth()));

        // Fuimadane mark and wordmark
        const float mid = getHeight() * 0.5f;
        g.setColour(juce::Colour(0xffefbf7b));
        Fui::mark11(g,7.f,mid-18.f,36.f,false);
        g.setFont(juce::FontOptions(18.f,juce::Font::bold));
        g.drawText("FUIMADANE",49,2,149,22,juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(14.5f,juce::Font::bold));
        g.setColour(juce::Colour(0xff97e8ce));
        g.drawText(juce::String::fromUTF8("SEIÐR   0.1.1   ALPHA"),49,22,170,20,juce::Justification::centredLeft);
    }

    void SynthPresetBar::resized()
    {
        auto area = getLocalBounds().reduced(8, 6);
        area.removeFromLeft(213); // Title space

        initBtn.setBounds(area.removeFromRight(46));
        area.removeFromRight(6);
        nextBtn.setBounds(area.removeFromRight(28));
        area.removeFromRight(4);
        prevBtn.setBounds(area.removeFromRight(28));
        area.removeFromRight(6);

        presetCombo.setBounds(area);
    }
}
