#pragma once

#include "GrainMotion.h"
#include "../../FuiStore.h"
#include <algorithm>
#include <cstdint>
#include <vector>
#include <string>
#include <atomic>
#include <memory>
#include <cmath>
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>

namespace GranularSynthLab
{
    enum class OscShape
    {
        Supersaw = 0,
        Sine,
        Triangle,
        Square,
        Noise,
        FMBell,
        VocalFormant,
        NumShapes
    };

    enum class SoundSourceMode
    {
        Oscillator = 0,
        Sample
    };

    struct LoopSpan {
        int first, last, total;
        int length() const noexcept { return last-first; }
        float low() const noexcept { return total ? float(first)/total : 0.f; }
        float high() const noexcept { return total ? float(last)/total : 1.f; }
        float map(float x) const noexcept { return low() + (high()-low())*x; }
    };

    struct SampleData
    {
        std::atomic<std::uint64_t> loopWord {0};
        LoopSpan span() const noexcept {
            const auto v=loopWord.load(std::memory_order_relaxed);
            return v ? LoopSpan{int(v>>32),int(v & 0xffffffffu),lengthSamples}
                     : LoopSpan{0,lengthSamples,lengthSamples};
        }
        std::vector<float> left;
        std::vector<float> right;
        int lengthSamples { 0 };
        double sampleRate { 44100.0 };
        std::string name { "Supersaw" };
        bool isOscillator { true };
        OscShape shape { OscShape::Supersaw };

        // 512-point min/max display peaks
        std::vector<float> minPeaksL;
        std::vector<float> maxPeaksL;
        std::vector<float> minPeaksR;
        std::vector<float> maxPeaksR;
    };

    class SampleBuffer
    {
    public:
        SampleBuffer();
        ~SampleBuffer() = default;

        void prepare(double sampleRate);

        // Load an external audio file (called from UI / background thread)
        bool loadFromFile(const juce::File& file, juce::AudioFormatManager& formatManager);

        // Generate built-in synthesis waveforms (called on init or when shape changes)
        void generateOscillator(OscShape shape);

        // Real-time audio thread Hermite interpolation read
        float readHermite(int channel, double position) const noexcept;
        // Only the audio thread uses this block view. Keep the sample alive for the entire block.
        std::shared_ptr<SampleData> blockData;
        const float* blockL=nullptr;
        const float* blockR=nullptr;
        int blockLen=0,blockFade=0;
        void beginRender() noexcept {
            blockData=activeData.load(std::memory_order_acquire);
            blockLen=0;
            if(!blockData || blockData->lengthSamples<=4)return;
            auto region=blockData->span();
            if(region.length()<4 || region.first<0 || region.last>blockData->lengthSamples)return;
            blockL=blockData->left.data()+region.first;
            blockR=blockData->right.data()+region.first;
            blockFade=blockData->isOscillator?0:overlap(region,blockData->sampleRate);
            blockLen=region.length()-blockFade;
        }
        void stereo(double position,float& l,float& r) const noexcept {
            const int len=blockLen,fade=blockFade;
            if(len<3){l=readHermite(0,position);r=readHermite(1,position);return;}
            double w=position;
            if(!(w>=0 && w<len)){
                w=std::fmod(w,double(len));
                if(w<0)w+=len;
                if(!(w<len))w=0.;
            }
            const int b=int(w),a=b?b-1:len-1,c=b+1<len?b+1:0,d=c+1<len?c+1:0;
            const float f=float(w-b);
            auto cubic=[f](float p0,float p1,float p2,float p3){
                float c1=.5f*(p2-p0);
                float c2=p0-2.5f*p1+2.f*p2-.5f*p3;
                float c3=.5f*(p3-p0)+1.5f*(p1-p2);
                return ((c3*f+c2)*f+c1)*f+p1;
            };
            if(!fade || (a>=fade && b>=fade && c>=fade && d>=fade)){
                l=cubic(blockL[a],blockL[b],blockL[c],blockL[d]);
                r=cubic(blockR[a],blockR[b],blockR[c],blockR[d]);
            }else{
                auto tap=[=](const float* buf,int i){
                    if(i>=fade)return buf[i];
                    float u=float(i)/float(fade-1),mix=u*u*(3.f-2.f*u);
                    return buf[len+i]*(1.f-mix)+buf[i]*mix;
                };
                auto calc=[&](const float* buf){return cubic(tap(buf,a),tap(buf,b),tap(buf,c),tap(buf,d));};
                l=calc(blockL);r=calc(blockR);
            }
        }

        LoopSpan loopSpan() const noexcept {
            auto ptr=activeData.load();
            return ptr ? ptr->span() : LoopSpan{0,0,0};
        }
        void setLoop(int first,int last) noexcept {
            auto ptr=activeData.load();
            if(!ptr || ptr->isOscillator || ptr->lengthSamples<9) return;
            const int n=ptr->lengthSamples;
            first=std::clamp(first,0,n-9);
            last=std::clamp(last,first+9,n);
            ptr->loopWord.store((std::uint64_t(first)<<32) | std::uint64_t(last),std::memory_order_relaxed);
        }
        std::atomic<float> fadeMs{10.f};
        std::atomic<bool> autoTrim{true};
        int overlap(const LoopSpan& region,double rate) const noexcept {
            const int count=std::min(region.length()/4,int(rate*.001*fadeMs.load(std::memory_order_relaxed)+.5));
            return count>=3 ? count : 0;
        }
        void trimNow(){
            auto d=activeData.load();
            if(!d||d->isOscillator)return;
            auto edges=audibleEdges(d->left,d->right,d->sampleRate);
            setLoop(edges.first,edges.last);
        }
        void exportSound(Fui::Sound& s) const {
            s.params["@trim8"]=autoTrim.load()?1.f:0.f;
            s.params["@fade8"]=fadeMs.load()/100.f;
            auto d=activeData.load();
            s.shape=static_cast<int>(getCurrentOscShape());
            if(!d || d->isOscillator)return;
            auto r=d->span();
            s.first=r.first; s.last=r.last; s.rate=d->sampleRate; s.name=d->name;
            s.left=d->left; s.right=d->right;
        }
        void importSound(Fui::Sound& s){
            autoTrim.store(s.params.count("@trim8")?s.params.at("@trim8")>.5f:false);
            fadeMs.store(s.params.count("@fade8")?100.f*s.params.at("@fade8"):0.f);
            if(s.left.empty()){generateOscillator(static_cast<OscShape>(s.shape));return;}
            auto d=std::make_shared<SampleData>();
            d->left=std::move(s.left);d->right=std::move(s.right);
            d->lengthSamples=int(d->left.size());d->sampleRate=s.rate;d->name=s.name;
            d->isOscillator=false;
            d->loopWord.store((std::uint64_t(s.first)<<32)|std::uint64_t(s.last));
            computePeaks(*d);
            currentOscShape.store(static_cast<OscShape>(s.shape));
            currentMode.store(SoundSourceMode::Sample);
            currentData=d; activeData.store(d);waveformRevision.fetch_add(1);
        }
        int detectedRoot() const {
            auto data = activeData.load();
            return data && !data->isOscillator ? estimateRoot(data->left,data->right,data->sampleRate) : -1;
        }
        unsigned getWaveformRevision() const noexcept
        {
            return waveformRevision.load(std::memory_order_acquire);
        }

        // Peak downsampling for Waveform UI
        void getWaveformSnapshot(std::vector<float>& outMinL, std::vector<float>& outMaxL,
                                 std::vector<float>& outMinR, std::vector<float>& outMaxR) const;

        int getLengthSamples() const noexcept;
        double getBufferSampleRate() const noexcept;
        std::string getSourceTitle() const;
        bool isSampleLoaded() const noexcept;
        SoundSourceMode getSourceMode() const noexcept { return currentMode.load(std::memory_order_relaxed); }
        void setSourceMode(SoundSourceMode mode) noexcept { currentMode.store(mode, std::memory_order_relaxed); }
        OscShape getCurrentOscShape() const noexcept { return currentOscShape.load(std::memory_order_relaxed); }

    private:
        std::atomic<unsigned> waveformRevision { 0 };
        double currentHostSampleRate { 44100.0 };
        std::atomic<SoundSourceMode> currentMode { SoundSourceMode::Oscillator };
        std::atomic<OscShape> currentOscShape { OscShape::Supersaw };

        // Double buffer for thread-safe audio swaps without blocking or allocating on audio thread
        std::shared_ptr<SampleData> currentData;
#if defined(__cpp_lib_atomic_shared_ptr) && !defined(SEIDR_TEST_LEGACY_ATOMIC)
        std::atomic<std::shared_ptr<SampleData>> activeData;
#else
        // C++20 libraries without the atomic shared_ptr specialization.
        struct SampleSlot {
            std::shared_ptr<SampleData> value;
            std::shared_ptr<SampleData> load(std::memory_order order = std::memory_order_seq_cst) const {
                return std::atomic_load_explicit(&value, order);
            }
            void store(std::shared_ptr<SampleData> data) {
                std::atomic_store(&value, std::move(data));
            }
        } activeData;
#endif

        void computePeaks(SampleData& data);
    };
}
