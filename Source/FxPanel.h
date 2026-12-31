#pragma once
#include "FuiStore.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
namespace Fui {
template<class Processor,bool FX> class Panel : public juce::Component {
    Processor& proc;
    juce::TextButton save{"SAVE"},open{"OPEN"};
    std::unique_ptr<juce::FileChooser> dialog;
    juce::File folder,session;
    bool canSave=true;
    juce::String suffix()const{return FX?".fuifx":".fuisynth";}
    void alert(juce::String msg){
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Fuimadane",msg);
    }
    bool writeFile(juce::File file){
        Sound s;
        s.mode=proc.scanMode.load();s.seconds=proc.scanSeconds.load();
        s.automatic=proc.autoRoot.load();s.note=proc.foundNote.load();
        s.fileMode=proc.usingFile();
        for(auto* p:proc.getParameters())
            if(auto* r=dynamic_cast<juce::AudioProcessorParameterWithID*>(p))
                s.params[r->paramID.toStdString()]=std::clamp(p->getValue(),0.f,1.f);
        if constexpr(FX){
            auto [a,z]=proc.getGranularEngine().getAudioBuffer().limits();
            s.first=int(std::lround(a*1000000));s.last=int(std::lround(z*1000000));
            s.params["freeze"]=0.f;
        }else proc.sampleSource().exportSound(s);
        auto b=encode(s,FX);
        return file.replaceWithData(b.data(),b.size());
    }
    bool readFile(juce::File f){
        if(!f.existsAsFile()||f.getSize()<60||f.getSize()>400000000)return false;
        juce::FileInputStream in(f);
        Bytes b(size_t(f.getSize()));
        if(!in.openedOk()||in.read(b.data(),int(b.size()))!=int(b.size()))return false;
        Sound s;
        if(!decode(b,FX,s))return false;
        auto& state=proc.getAPVTS();
        for(auto& item:s.params)if(!state.getParameter(juce::String(item.first)))return false;
        proc.suspendProcessing(true);
        if constexpr(FX){
            auto& history=proc.getGranularEngine().getAudioBuffer();
            if(s.left.empty()&&s.last>s.first)history.setLimits(s.first/1000000.f,s.last/1000000.f);
            else history.setLimits(0,1);
            s.params["freeze"]=history.getFrozen()?1.f:0.f;
        }else proc.sampleSource().importSound(s);
        for(auto& item:s.params)state.getParameter(juce::String(item.first))->setValueNotifyingHost(item.second);
        proc.scanMode.store(s.mode);proc.scanSeconds.store(s.seconds);proc.autoRoot.store(s.automatic);
        proc.foundNote.store(s.note);proc.finishRecall(s.fileMode);
        proc.suspendProcessing(false);
        return true;
    }
    void choose(bool saving){
        auto start=saving?folder.getChildFile(juce::String("My preset")+suffix()):folder;
        dialog=std::make_unique<juce::FileChooser>(saving?(FX?"Save FX settings":"Save preset with audio"):"Open preset",start,juce::String("*")+suffix());
        int flags=juce::FileBrowserComponent::canSelectFiles;
        flags|=saving?(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting):juce::FileBrowserComponent::openMode;
        dialog->launchAsync(flags,[self=juce::Component::SafePointer<Panel>(this),saving](const juce::FileChooser& fc){
            if(!self)return;
            auto f=fc.getResult();if(f==juce::File())return;
            if(saving&&!f.hasFileExtension(self->suffix())){
                f=f.withFileExtension(self->suffix());
                if(f.exists()){self->alert("File exists. Select the full filename to overwrite it.");return;}
            }
            if(!(saving?self->writeFile(f):self->readFile(f))){
                self->alert(saving?"Could not save preset.":"Invalid preset or wrong instrument.");return;
            }
            self->folder=f.getParentDirectory();
            self->onTitle(f.getFileNameWithoutExtension());
        });
    }
public:
    std::function<void(juce::String)> onTitle=[](juce::String){};
    explicit Panel(Processor& p):proc(p){
        folder=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Fuimadane").getChildFile(FX?"Granular FX":"Granular Synth");
        folder.createDirectory();
        auto settings=juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Fuimadane").getChildFile("GranularLab6");
        settings.createDirectory();
        session=settings.getChildFile(FX?"LastLive7.fuifx":"Last.fuisynth");
        for(auto* btn:{&save,&open}){
            addAndMakeVisible(*btn);
            btn->setColour(juce::TextButton::buttonColourId,juce::Colour(0xff236458));
        }
        save.onClick=[this]{choose(true);};open.onClick=[this]{choose(false);};
    }
    bool restoreView(juce::Component& editor){
        if(proc.wrapperType!=juce::AudioProcessor::wrapperType_Standalone)return true;
        auto settings=session.withFileExtension("view").loadFileAsString();
        auto fields=juce::StringArray::fromLines(settings);
        if(fields.size()<3)return true;
        int w=fields[0].getIntValue(),h=fields[1].getIntValue();
        if(w>0&&h>0)editor.setSize(std::clamp(w,FX?960:940,FX?1400:1600),std::clamp(h,FX?720:680,FX?1000:1200));
        if(fields.size()>3 && juce::File::isAbsolutePath(fields[3]) && juce::File(fields[3]).isDirectory())folder=juce::File(fields[3]);
        return fields[2]!="0";
    }
    void saveView(juce::Component& editor,bool effects){
        if(proc.wrapperType==juce::AudioProcessor::wrapperType_Standalone)
            session.withFileExtension("view").replaceWithText(juce::String(editor.getWidth())+"\n"+juce::String(editor.getHeight())+"\n"+(effects?"1":"0")+"\n"+folder.getFullPathName());
    }
    void restore(){
        if(proc.wrapperType!=juce::AudioProcessor::wrapperType_Standalone||!session.existsAsFile())return;
        if(readFile(session))onTitle("Last session");
        else {canSave=false;alert("Could not read the previous session. Automatic saving is disabled for this run.");}
    }
    void remember(){
        if(canSave&&proc.wrapperType==juce::AudioProcessor::wrapperType_Standalone)
            if(!writeFile(session))juce::Logger::writeToLog("Fuimadane: last session save failed");
    }
    void resized() override{
        auto r=getLocalBounds().reduced(3,6);
        save.setBounds(r.removeFromLeft(r.getWidth()/2).reduced(2,0));open.setBounds(r.reduced(2,0));
    }
};
}
