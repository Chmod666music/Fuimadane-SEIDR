#include "Mark11.h"
#include "PresetBar.h"

namespace GranularLab
{
    PresetBar::PresetBar(juce::AudioProcessorValueTreeState& state)
        : apvts(state)
    {
        presets = getFactoryPresets();

        int id = 1;
        for (const auto& p : presets)
        {
            presetCombo.addItem(p.name + " (" + p.category + ")", id++);
        }
        presetCombo.setSelectedId(1, juce::dontSendNotification);

        presetCombo.onChange = [this]()
        {
            int idx = presetCombo.getSelectedId() - 1;
            if (idx >= 0 && idx < static_cast<int>(presets.size()))
            {
                loadPresetInternal(presets[idx]);
            }
        };

        btnPrev.onClick = [this]()
        {
            int cur = presetCombo.getSelectedId();
            if (cur > 1) presetCombo.setSelectedId(cur - 1);
            else presetCombo.setSelectedId(static_cast<int>(presets.size()));
        };

        btnNext.onClick = [this]()
        {
            int cur = presetCombo.getSelectedId();
            if (cur < static_cast<int>(presets.size())) presetCombo.setSelectedId(cur + 1);
            else presetCombo.setSelectedId(1);
        };

        btnInit.onClick = [this]()
        {
            // Reset main parameters to default
            for (auto* param : apvts.processor.getParameters())
            {
                param->setValueNotifyingHost(param->getDefaultValue());
            }
        };

        addAndMakeVisible(presetCombo);
        addAndMakeVisible(btnPrev);
        addAndMakeVisible(btnNext);
        addAndMakeVisible(btnInit);
    }

    void PresetBar::loadPreset(int index)
    {
        if (index >= 0 && index < static_cast<int>(presets.size()))
        {
            presetCombo.setSelectedId(index + 1);
        }
    }

    void PresetBar::loadPresetInternal(const Preset& p)
    {
        for (const auto& [paramId, val] : p.paramValues)
        {
            if (auto* param = apvts.getParameter(paramId))
            {
                auto range = apvts.getParameterRange(paramId);
                float normVal = range.convertTo0to1(val);
                param->setValueNotifyingHost(normVal);
            }
        }
    }

    void PresetBar::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds().toFloat();

        // Fuimadane mark
        const float mid = getHeight() * 0.5f;
        g.setColour(juce::Colour(0xffefbf7b));
        Fui::mark11(g,7.f,mid-18.f,36.f,false);
        g.setFont(juce::FontOptions(18.f,juce::Font::bold));
        g.drawText("FUIMADANE",49,2,149,22,juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(14.5f,juce::Font::bold));
        g.setColour(juce::Colour(0xff97e8ce));
        g.drawText(juce::String::fromUTF8("SEIÐR FX   0.1.1   ALPHA"),49,22,170,20,juce::Justification::centredLeft);
    }

    void PresetBar::resized()
    {
        auto bounds = getLocalBounds().reduced(6);
        bounds.removeFromLeft(227); // Title area

        btnInit.setBounds(bounds.removeFromRight(50).reduced(2));
        bounds.removeFromRight(12);

        btnNext.setBounds(bounds.removeFromRight(28).reduced(2));
        presetCombo.setBounds(bounds.removeFromRight(bounds.getWidth()-28).reduced(2));
        btnPrev.setBounds(bounds.removeFromRight(28).reduced(2));
    }
}

