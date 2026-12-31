#pragma once
#include "FuiStore.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
namespace Fui {
template<class Processor,bool FX> class Panel : public juce::Component {
    Processor& proc;
    juce::TextButton save{"SAVE ALL"},open{"OPEN"};
    std::unique_ptr<juce::FileChooser> dialog;
    juce::File folder;
    // Standalone host handles restore.
    juce::String suffix()const{return FX?".fuifx":".fui13";}
    void alert(juce::String msg){
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Fuimadane",msg);
    }
    bool writeFile(juce::File file){
        auto b=proc.saveBank9(false);
        return file.replaceWithData(b.data(),b.size());
    }
    bool readFile(juce::File f){
        if(!f.existsAsFile()||f.getSize()<60||f.getSize()>1600000000)return false;
        juce::FileInputStream in(f);
        Bytes b(size_t(f.getSize()));
        if(!in.openedOk()||in.read(b.data(),int(b.size()))!=int(b.size()))return false;
        return proc.openBank9(b,false);
    }
    void choose(bool saving){
        auto start=saving?folder.getChildFile(juce::String("My preset")+suffix()):folder;
        dialog=std::make_unique<juce::FileChooser>(saving?"Save all four layers":"Open preset",start,juce::String(saving?"*.fui13":"*.fui13;*.fui10;*.fui9;*.fuisynth"));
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
    void choose12(){choose(false);}
    juce::File currentFolder12()const{return folder;}
    void open12(juce::File f){
        if(!readFile(f)){alert("Cannot open this preset.");return;}
        folder=f.getParentDirectory();onTitle(f.getFileNameWithoutExtension());
    }
    std::function<void(juce::String)> onTitle=[](juce::String){};
    explicit Panel(Processor& p):proc(p){
        folder=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Fuimadane").getChildFile(FX?"Granular FX":"Granular Synth");
        folder.createDirectory();
        for(auto* btn:{&save,&open}){
            addAndMakeVisible(*btn);
            btn->setColour(juce::TextButton::buttonColourId,juce::Colour(0xff236458));
        }
        save.onClick=[this]{choose(true);};open.onClick=[this]{choose(false);};
    }
    void resized() override{
        auto r=getLocalBounds().reduced(3,6);
        save.setBounds(r.removeFromLeft(r.getWidth()/2).reduced(2,0));open.setBounds(r.reduced(2,0));
    }
};
}
