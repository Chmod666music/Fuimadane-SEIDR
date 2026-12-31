#include <clap/clap.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <vector>
#include <filesystem>
#ifdef _WIN32
 #define NOMINMAX
 #include <windows.h>
#else
 #include <dlfcn.h>
#endif
#define CHECK(condition) do { if (!(condition)) {std::fprintf(stderr,"Failed at %d: %s\n",__LINE__,#condition); std::exit(1);} } while(0)
static const void* noext(const clap_host*, const char*) { return nullptr; }
static void noop(const clap_host*) {}
static void test(std::filesystem::path path, bool synth) {
    auto base=path.string();
#ifdef __APPLE__
    path=path/"Contents"/"MacOS"/path.stem();
#endif
#ifdef _WIN32
    auto mod=LoadLibraryW(path.c_str());
    CHECK(mod);
    auto entry=reinterpret_cast<const clap_plugin_entry*>(GetProcAddress(mod,"clap_entry"));
#else
    auto mod=dlopen(path.c_str(),RTLD_NOW|RTLD_LOCAL);
    if (!mod) std::fprintf(stderr,"%s\n",dlerror());
    CHECK(mod);
    auto entry=static_cast<const clap_plugin_entry*>(dlsym(mod,"clap_entry"));
#endif
    CHECK(entry && entry->init(base.c_str()));
    auto f=static_cast<const clap_plugin_factory*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
    CHECK(f && f->get_plugin_count(f)==1);
    auto d=f->get_plugin_descriptor(f,0);
    clap_host host{CLAP_VERSION,nullptr,"SEIDR Tests","Fuimadane","https://fuimadane.gumroad.com","1",noext,noop,noop,noop};
    auto p=f->create_plugin(f,&host,d->id);
    CHECK(p && p->init(p));
    auto ports=static_cast<const clap_plugin_audio_ports*>(p->get_extension(p,CLAP_EXT_AUDIO_PORTS));
    CHECK(ports && ports->count(p,true)==(synth?0u:1u) && ports->count(p,false)==1);
    auto params=static_cast<const clap_plugin_params*>(p->get_extension(p,CLAP_EXT_PARAMS));
    CHECK(params && params->count(p)>0);
    clap_param_info pi{};
    CHECK(params->get_info(p,0,&pi));
    clap_event_param_value change{};
    change.header={sizeof(change),0,CLAP_CORE_EVENT_SPACE_ID,CLAP_EVENT_PARAM_VALUE,0};
    change.param_id=pi.id;
    change.note_id=change.channel=change.key=change.port_index=-1;
    change.value=pi.default_value==pi.max_value?pi.min_value:pi.max_value;
    clap_input_events events{&change,[](const clap_input_events* e)->uint32_t{return e->ctx?1:0;},
        [](const clap_input_events* e,uint32_t)->const clap_event_header*{return static_cast<const clap_event_header*>(e->ctx);}};
    clap_output_events out{nullptr,[](const clap_output_events*,const clap_event_header*){return true;}};
    params->flush(p,&events,&out);
    double v=0;
    CHECK(params->get_value(p,pi.id,&v) && std::abs(v-change.value)<0.001);
    change.value=pi.default_value;
    params->flush(p,&events,&out);
    CHECK(p->activate(p,48000,64,256));
    CHECK(p->start_processing(p));
    float l[256]{},r[256]{},a[256]{},b[256]{};
    float* ip[]={l,r};float* op[]={a,b};
    clap_audio_buffer inbuf{ip,nullptr,2,0,0},outbuf{op,nullptr,2,0,0};
    clap_event_midi note{};
    note.header={sizeof(note),0,CLAP_CORE_EVENT_SPACE_ID,CLAP_EVENT_MIDI,0};
    note.data[0]=0x90;note.data[1]=60;note.data[2]=96;
    clap_process proc{0,256,nullptr,synth?nullptr:&inbuf,&outbuf,synth?0u:1u,1,&events,&out};
    double peak=0;
    for(int n=0;n<128;++n) {
        proc.steady_time=n*256;
        events.ctx=synth && (n==0||n==100)?&note:nullptr;
        if(n==100)note.data[0]=0x80;
        for(int i=0;i<256;++i){l[i]=r[i]=0.1f*std::sin((n*256+i)*0.04);a[i]=b[i]=0;}
        CHECK(p->process(p,&proc)!=CLAP_PROCESS_ERROR);
        for(float* ch:op)for(int i=0;i<256;++i){CHECK(std::isfinite(ch[i]));peak=std::max(peak,std::abs((double)ch[i]));}
    }
    std::printf("%s at 48 kHz, peak %f\n",d->name,peak);
    CHECK(peak>0.000001);
    p->stop_processing(p);
    p->deactivate(p);
    auto state=static_cast<const clap_plugin_state*>(p->get_extension(p,CLAP_EXT_STATE));
    CHECK(state);
    std::vector<char> bytes;
    clap_ostream os{&bytes,[](const clap_ostream* s,const void* ptr,uint64_t sz)->int64_t{
        auto& dst=*static_cast<std::vector<char>*>(s->ctx);
        auto n=std::min<uint64_t>(sz,1024);auto data=static_cast<const char*>(ptr);
        dst.insert(dst.end(),data,data+n);return (int64_t)n;}};
    CHECK(state->save(p,&os) && !bytes.empty());
    struct Reader{std::vector<char>& data;size_t pos;} reader{bytes,0};
    clap_istream is{&reader,[](const clap_istream* s,void* ptr,uint64_t sz)->int64_t{
        auto& src=*static_cast<Reader*>(s->ctx);
        auto n=std::min<uint64_t>(sz,src.data.size()-src.pos);
        std::memcpy(ptr,src.data.data()+src.pos,n);src.pos+=n;return (int64_t)n;}};
    CHECK(state->load(p,&is));
    p->destroy(p);
    entry->deinit();
}
int main(int argc,char** argv){
    CHECK(argc==2);
    auto dir=std::filesystem::absolute(argv[1]);
    test(dir/"Fuimadane - SEIDR.clap",true);
    test(dir/"Fuimadane - SEIDR FX.clap",false);
}
