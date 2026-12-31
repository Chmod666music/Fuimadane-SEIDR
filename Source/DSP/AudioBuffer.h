#pragma once

#include <vector>
#include <array>
#include <cstdint>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <juce_core/juce_core.h>

namespace GranularLab
{
    class CircularAudioBuffer
    {
    public:
        CircularAudioBuffer() = default;
        ~CircularAudioBuffer() = default;

        void prepare(double sampleRate, double maxSeconds = 10.0);
        void reset();

        void write(float sampleL, float sampleR, float feedbackAmount = 0.0f, float feedbackL = 0.0f, float feedbackR = 0.0f) noexcept;

        float readHermite(int channel, double position) const noexcept;
        float readLinear(int channel, double position) const noexcept;

        void setFrozen(bool frozen) noexcept {
            bool active=frozen && filled>=9;
            if(active!=getFrozen())generation++;
            isFrozen.store(active);
            if(active){
                auto [a,b]=limits();
                int minimum=std::min(filled,std::max(9,int(currentSampleRate*.005)));
                lo=std::clamp(int(a*filled),0,filled-minimum);
                hi=std::clamp(int(b*filled),lo+minimum,filled);
                origin=wrapIndex(writeIndex-filled+lo);
            }
        }
        unsigned generation=0;
        int filled=0,lo=0,hi=0,origin=0;
        int loopSize() const noexcept {return hi-lo;}
        std::atomic<float> seconds{0}, cursor{0}, spread{0};
        std::atomic<int> shownIndex{0},shownCount{0},capacity{0};
        static constexpr int bins=4096;
        std::array<std::atomic<float>,bins> peaksL{},peaksR{};
        std::atomic<std::uint64_t> window{1000000};
        void setLimits(float a,float b) noexcept {
            a=std::clamp(a,0.f,.999f);b=std::clamp(b,a+.001f,1.f);
            window.store((std::uint64_t(std::lround(a*1000000))<<32) | std::uint64_t(std::lround(b*1000000)));
        }
        std::pair<float,float> limits() const noexcept {
            auto pair=window.load();return {float(pair>>32)/1000000.f,float(pair&0xffffffffu)/1000000.f};
        }
        void publish() noexcept {
            shownIndex.store(writeIndex);shownCount.store(filled);
            seconds.store(float(filled/currentSampleRate));
        }
        void clearDisplay(){
            filled=0;lo=hi=origin=0;++generation;isFrozen.store(false);capacity.store(bufferSize);
            for(auto& x:peaksL)x.store(0);
            for(auto& x:peaksR)x.store(0);
            publish();
        }
        bool getFrozen() const noexcept { return isFrozen.load(std::memory_order_relaxed); }

        int getBufferSize() const noexcept { return bufferSize; }
        int getWriteIndex() const noexcept { return writeIndex; }
        double getSampleRate() const noexcept { return currentSampleRate; }

        float getNormalizedWritePos() const noexcept
        {
            if (bufferSize > 0)
                return static_cast<float>(writeIndex) / static_cast<float>(bufferSize);
            return 0.0f;
        }

        // GUI Waveform visualization interface
        static constexpr int WAVEFORM_POINTS = 512;
        void getWaveformSnapshot(std::vector<float>& outMinL, std::vector<float>& outMaxL,
                                std::vector<float>& outMinR, std::vector<float>& outMaxR) const;

    private:
        std::vector<float> bufferL;
        std::vector<float> bufferR;
        int bufferSize { 0 };
        int writeIndex { 0 };
        double currentSampleRate { 44100.0 };
        std::atomic<bool> isFrozen { false };

        // Waveform downsampling
        mutable std::vector<float> waveMinL;
        mutable std::vector<float> waveMaxL;
        mutable std::vector<float> waveMinR;
        mutable std::vector<float> waveMaxR;
        int downsampleCounter { 0 };
        int downsampleFactor { 256 };
        float currentBlockMinL { 0.0f };
        float currentBlockMaxL { 0.0f };
        float currentBlockMinR { 0.0f };
        float currentBlockMaxR { 0.0f };

        inline int wrapIndex(int idx) const noexcept
        {
            while (idx < 0) idx += bufferSize;
            while (idx >= bufferSize) idx -= bufferSize;
            return idx;
        }
    };
}

