#include "SynthWaveformView.h"
#include "../SynthProcessor.h"
#include <juce_graphics/juce_graphics.h>

namespace GranularSynthLab
{
    SynthWaveformView::SynthWaveformView(SynthProcessor& p)
        : processor(p)
    {
        minPeaksL.assign(512, 0.0f);
        maxPeaksL.assign(512, 0.0f);
        minPeaksR.assign(512, 0.0f);
        maxPeaksR.assign(512, 0.0f);
    }

    void SynthWaveformView::resized()
    {
    }

    void SynthWaveformView::refresh()
    {
        processor.getSynthEngine().getSampleBuffer().getWaveformSnapshot(minPeaksL, maxPeaksL, minPeaksR, maxPeaksR);
        repaint();
    }

    void SynthWaveformView::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds().toFloat();

        // 1. Dark container background
        g.setColour(juce::Colour(0xff132321));
        g.fillRoundedRectangle(bounds, 6.0f);

        // Border
        if (isDragOver)
        {
            g.setColour(juce::Colour(0xff8ce1ce));
            const float dashes[] = { 6.0f, 4.0f };
            g.drawDashedLine(juce::Line<float>(bounds.getX(), bounds.getY(), bounds.getRight(), bounds.getY()), dashes, 2, 2.0f);
            g.drawDashedLine(juce::Line<float>(bounds.getRight(), bounds.getY(), bounds.getRight(), bounds.getBottom()), dashes, 2, 2.0f);
            g.drawDashedLine(juce::Line<float>(bounds.getRight(), bounds.getBottom(), bounds.getX(), bounds.getBottom()), dashes, 2, 2.0f);
            g.drawDashedLine(juce::Line<float>(bounds.getX(), bounds.getBottom(), bounds.getX(), bounds.getY()), dashes, 2, 2.0f);
        }
        else
        {
            g.setColour(juce::Colour(0xff2d4743));
            g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
        }

        // Reserve space for the loop controls and file information.
        const bool hasLoop=processor.getSynthEngine().getSampleBuffer().isSampleLoaded() && processor.getSynthEngine().getSampleBuffer().getLengthSamples()>=9;
        bounds.removeFromTop(hasLoop?26.f:2.f);
        bounds.removeFromBottom(23.f);
        const float midY = bounds.getCentreY();
        const float height = bounds.getHeight();
        const float width = bounds.getWidth();

        // Subtle center line
        g.setColour(juce::Colour(0x18ffffff));
        g.drawHorizontalLine(static_cast<int>(midY), bounds.getX(), bounds.getRight());

        // 2. Draw Waveform
        const size_t numPoints = minPeaksL.size();
        if (numPoints > 0 && width > 10.0f)
        {
            juce::Path wavePathL, wavePathR;

            float xStep = width / static_cast<float>(numPoints);
            float halfH = (height * 0.45f);

            // Channel L (top half)
            float chMidYL = midY - halfH * 0.5f;
            for (size_t i = 0; i < numPoints; ++i)
            {
                float x = bounds.getX() + static_cast<float>(i) * xStep;
                float topY = chMidYL - maxPeaksL[i] * halfH * 0.45f;
                float botY = chMidYL - minPeaksL[i] * halfH * 0.45f;

                if (i == 0)
                    wavePathL.startNewSubPath(x, topY);
                else
                    wavePathL.lineTo(x, topY);

                wavePathL.lineTo(x, botY);
            }

            // Channel R (bottom half)
            float chMidYR = midY + halfH * 0.5f;
            for (size_t i = 0; i < numPoints; ++i)
            {
                float x = bounds.getX() + static_cast<float>(i) * xStep;
                float topY = chMidYR - maxPeaksR[i] * halfH * 0.45f;
                float botY = chMidYR - minPeaksR[i] * halfH * 0.45f;

                if (i == 0)
                    wavePathR.startNewSubPath(x, topY);
                else
                    wavePathR.lineTo(x, topY);

                wavePathR.lineTo(x, botY);
            }

            // Draw with neon gradient
            juce::ColourGradient grad(juce::Colour(0xff7adbc6), bounds.getX(), midY,
                                      juce::Colour(0xffefbf7b), bounds.getRight(), midY, false);
            g.setGradientFill(grad);
            g.strokePath(wavePathL, juce::PathStrokeType(1.2f));
            g.strokePath(wavePathR, juce::PathStrokeType(1.2f));
        }

        // 3. Spray Region overlay
        auto& loopSource=processor.getSynthEngine().getSampleBuffer();
        const auto region=loopSource.loopSpan();
        const bool imported=loopSource.isSampleLoaded() && region.total>=9;
        float posNorm = region.map(processor.visiblePosition.load());
        float sprayNorm = processor.visibleSpray.load()*(region.high()-region.low());

        float sprayLeft = std::clamp(posNorm - sprayNorm * 0.5f, region.low(), region.high()) * width;
        float sprayRight = std::clamp(posNorm + sprayNorm * 0.5f, region.low(), region.high()) * width;
        float sprayW = std::max(2.0f, sprayRight - sprayLeft);

        g.setColour(juce::Colour(0x1fffffff));
        g.fillRect(bounds.getX() + sprayLeft, bounds.getY() + 2.0f, sprayW, height - 4.0f);

        g.setColour(juce::Colour(0x357adbc6));
        g.drawRect(bounds.getX() + sprayLeft, bounds.getY() + 2.0f, sprayW, height - 4.0f, 1.0f);

        // 4. Position Playhead Bar
        float posX = bounds.getX() + posNorm * width;
        g.setColour(juce::Colour(0xffffe1a3));
        g.drawLine(posX, bounds.getY() + 2.0f, posX, bounds.getBottom() - 2.0f, 2.0f);

        // Playhead handle
        juce::Path handle;
        handle.addTriangle(posX - 5.0f, bounds.getY() + 2.0f, posX + 5.0f, bounds.getY() + 2.0f, posX, bounds.getY() + 10.0f);
        g.setColour(juce::Colour(0xffffe1a3));
        g.fillPath(handle);

        if(imported){
            float a=width*region.low(), b=width*region.high();
            float band=width*loopSource.overlap(region,loopSource.getBufferSampleRate())/std::max(1,region.total);
            if(band>0){
                g.setColour(juce::Colour(0x398ce1ce));g.fillRect(a,bounds.getY(),band,height);
                g.setColour(juce::Colour(0x39efbf7b));g.fillRect(b-band,bounds.getY(),band,height);
            }
            g.setColour(juce::Colour(0xb0081210));
            g.fillRect(0.f,bounds.getY(),a,height);
            g.fillRect(b,bounds.getY(),width-b,height);
            const auto mint=juce::Colour(0xff8ce1ce), amber=juce::Colour(0xffefbf7b);
            g.setColour(mint);
            g.drawLine(a+1,bounds.getY(),a+1,bounds.getBottom(),2.f);
            g.fillRect(a,26.f,7.f,15.f);
            g.setColour(amber);
            g.drawLine(b-1,bounds.getY(),b-1,bounds.getBottom(),2.f);
            g.fillRect(b-7.f,bounds.getBottom()-15.f,7.f,15.f);
            const int w=getWidth(), box=(w-68)/2;
            const double rate=std::max(1.0,loopSource.getBufferSampleRate());
            g.setColour(juce::Colour(0xf2091715));
            g.fillRect(0,0,w,25);
            g.setFont(juce::FontOptions(14.f,juce::Font::bold));
            g.setColour(mint);
            g.drawText(juce::String("START  ")+juce::String(region.first/rate,3)+" s",0,0,box,25,juce::Justification::centred);
            g.setColour(juce::Colour(0xfff6f3e7));
            g.drawText("RESET",box,0,68,25,juce::Justification::centred);
            g.setColour(amber);
            g.drawText(juce::String("END  ")+juce::String(region.last/rate,3)+" s",box+68,0,w-box-68,25,juce::Justification::centred);
        }
        // 5. Title & Info text
        g.setColour(juce::Colour(0xfff6f3e7));
        g.setFont(juce::FontOptions(14.0f));

        std::string sourceTitle = processor.getSynthEngine().getSampleBuffer().getSourceTitle();
        double sampleRate = processor.getSynthEngine().getSampleBuffer().getBufferSampleRate();
        double durationSec = static_cast<double>(processor.getSynthEngine().getSampleBuffer().getLengthSamples()) / sampleRate;

        juce::String infoText = juce::String(sourceTitle) + " | " + juce::String(durationSec, 2) + "s @ " + juce::String(sampleRate * 0.001, 1) + "kHz";
        g.drawText(infoText, 7,getHeight()-22,getWidth()-14,21,juce::Justification::centredLeft,true);

        if (isDragOver)
        {
            g.setColour(juce::Colour(0xdd000000));
            g.fillRect(bounds);
            g.setColour(juce::Colour(0xff8ce1ce));
            g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
            g.drawText("Soltar archivo de audio aquí (.wav, .flac, .aiff, .ogg)", bounds, juce::Justification::centred);
        }
    }

    void SynthWaveformView::updatePositionFromMouse(float mouseX)
    {
        const auto r=processor.getSynthEngine().getSampleBuffer().loopSpan();
        float norm=std::clamp((mouseX/std::max(1,getWidth())-r.low())/std::max(1.e-9f,r.high()-r.low()),0.f,1.f);
        if (auto* param = processor.getAPVTS().getParameter(ParamIDs::position))
        {
            processor.visiblePosition.store(norm);
            param->setValueNotifyingHost(norm);
            repaint();
        }
    }

    void SynthWaveformView::moveMarker(int x, bool fine)
    {
        auto& src=processor.getSynthEngine().getSampleBuffer();
        const auto r=src.loopSpan();
        if(r.total<9 || dragRevision!=src.getWaveformRevision()) return;
        const int gap=std::min(r.total,std::max(9,int(src.getBufferSampleRate()*0.005)));
        double pixels=std::max(1,getWidth());
        double start=loopDrag==1 ? downFirst : downLast;
        double f=relativeDrag || fine ? start+(x-downX)*double(r.total)/pixels*(fine?0.1:1.0)
                                     : double(x)*r.total/pixels;
        int frame=int(std::round(std::clamp(f,0.0,double(r.total))));
        if(loopDrag==1) src.setLoop(std::min(frame,downLast-gap),downLast);
        if(loopDrag==2) src.setLoop(downFirst,std::max(frame,downFirst+gap));
        repaint();
    }

    void SynthWaveformView::mouseDown(const juce::MouseEvent& e)
    {
        auto& src=processor.getSynthEngine().getSampleBuffer();
        auto r=src.loopSpan();
        loopDrag=0; downX=e.x; downFirst=r.first; downLast=r.last;
        dragRevision=src.getWaveformRevision();
        relativeDrag=false;
        if(src.isSampleLoaded() && r.total>=9){
            int w=getWidth(), box=(w-68)/2;
            if(e.y<25){
                if(e.x>=box && e.x<box+68){
                    src.setLoop(0,r.total); loopDrag=3; repaint(); return;
                }
                loopDrag=e.x<box ? 1:2;
                relativeDrag=true;
                return;
            }
            float dl=std::abs(e.x-w*r.low()), dr=std::abs(e.x-w*r.high());
            if(e.mods.isShiftDown()) loopDrag=1;
            else if(e.mods.isAltDown() || e.mods.isRightButtonDown()) loopDrag=2;
            else if(std::min(dl,dr)<=10.f){
                loopDrag=dl<=dr?1:2;
                relativeDrag=true;
                return;
            }
            if(loopDrag){ moveMarker(e.x,false); return; }
        }
        updatePositionFromMouse(static_cast<float>(e.x));
    }

    void SynthWaveformView::mouseDrag(const juce::MouseEvent& e)
    {
        if(loopDrag==3) return;
        if(loopDrag) moveMarker(e.x,relativeDrag && e.mods.isCtrlDown());
        else updatePositionFromMouse(static_cast<float>(e.x));
    }

    bool SynthWaveformView::isInterestedInFileDrag(const juce::StringArray& files)
    {
        for (const auto& file : files)
        {
            auto ext = juce::File(file).getFileExtension().toLowerCase();
            if (ext == ".wav" || ext == ".aiff" || ext == ".aif" || ext == ".flac" || ext == ".ogg" || ext == ".mp3")
                return true;
        }
        return false;
    }

    void SynthWaveformView::fileDragEnter(const juce::StringArray&, int, int)
    {
        isDragOver = true;
        repaint();
    }

    void SynthWaveformView::fileDragExit(const juce::StringArray&)
    {
        isDragOver = false;
        repaint();
    }

    void SynthWaveformView::filesDropped(const juce::StringArray& files, int, int)
    {
        isDragOver = false;
        for (const auto& f : files)
        {
            juce::File audioFile(f);
            if (audioFile.existsAsFile())
            {
                processor.loadSampleFile(audioFile);
                refresh();
                break;
            }
        }
        repaint();
    }
}
