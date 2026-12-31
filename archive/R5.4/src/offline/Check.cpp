// Run only inside the scratch directory prepared by Test.ps1.
#include "../radio/src/windows_dj.hpp"
#include <fstream>
#include <iostream>
#include <filesystem>
#include <stdexcept>
#include <memory>
using namespace fm::dj;
namespace fs=std::filesystem;
#define CHECK(cond) do{if (!(cond)) throw std::runtime_error("failure at line "+std::to_string(__LINE__)+" " #cond);}while(false)
static const auto fixture=fs::current_path()/"fixture";
static const auto studio=fixture/"dj-r4", old=fixture/"dj";
static const auto events=studio/"NinaEvents", favorites=studio/"NinaFavorites", guests=studio/"FennecLocal";
static const auto ticket=studio/"NinaAfterDark.once", history=studio/"vice-air-rotation-v1.bin";
static const fs::path samples[]={favorites/"general-004.pcm",guests/"general-114.pcm",
                                 events/"general-001.pcm",events/"night-027.pcm"};
static constexpr int lengths[]={321120,388800,351840,324960};
static fs::path numbered(const fs::path& dir,int n) {
    char name[50]{};
    sprintf_s(name,"general-%03d.pcm",n);
    return dir/name;
}
static void write(const fs::path& file,const std::string& data) {
    std::ofstream out(file,std::ios::binary);
    out.write(data.data(),data.size());
    out.close();
    CHECK(out.good());
}
static void start() {
    CHECK(host.start(studio.wstring(),100,90));
    CHECK(host.voice(0)==0 && host.extra_lines()==14 && host.extra_returns()==4);
    CHECK(!host.busy() && !host.error() && !host.started_clip());
    CHECK(host.finished_clip()==0);
}
static void consume(const fs::path& file,int expectedTag) {
    std::vector<short> pcm(fs::file_size(file)/2);
    CHECK(pcm.size()>=2400);
    std::ifstream input(file,std::ios::binary);
    CHECK(input.read(reinterpret_cast<char*>(pcm.data()),pcm.size()*2));
    const auto until=GetTickCount64()+4000;
    CHECK(host.busy() && !host.started_clip());
    while(!host.begin_block()) {
        CHECK(GetTickCount64()<until && !host.error() && host.busy());
        Sleep(1);
    }
    const int observed=host.started_clip();
    if(observed!=expectedTag)
        std::cerr<<file<<" expected tag "<<expectedTag<<" saw "<<observed<<"\n";
    CHECK(observed==expectedTag && !host.started_clip());
    float amount=0;
    for(size_t i=0;i<pcm.size();++i) {
        if(i%1024==0) CHECK(host.begin_block() && !host.started_clip());
        float stereo[2]{};
        const bool more=host.mix(stereo,1.f);
        const size_t left=pcm.size()-i;
        amount=std::min({1.f,amount+1.f/4320,float(left-1)/12000.f});
        const float wanted=pcm[i]*(1.f/32768)*std::min(1.f,amount*5.f);
        CHECK(std::abs(stereo[0]-wanted)<1e-6f && stereo[0]==stereo[1]);
        CHECK(more==(left>1));
    }
    CHECK(!host.busy() && !host.error() && !host.started_clip());
    CHECK(host.finished_clip()==expectedTag && host.finished_clip()==0);
}
static int reaction(int hour,Sky sky) {
    LocalDesk desk;
    Observation o;
    o.hour=hour; o.sky=sky; o.stars=0;
    desk.advance(.25);
    desk.observe(o);
    CHECK(!desk.joke());
    desk.observe(o);
    int id=desk.joke();
    CHECK(!desk.joke());
    return id;
}
static void regular(int id) {
    CHECK(id>0 && id<=114 && plausible_joke(id));
    consume(numbered(id>100 ? guests : old,id),id==114?2:0);
}
// Exercise the real plugin branch with synthetic metadata and a 4 Hz clock.
namespace fm {
#include "Prompt.inc"
static bool game_audio_custom_heard(int,int){return true;}
}
static int routine=0;
static void run_segment(const fm::NowPlaying&,const char*,bool){++routine;}
static void transitions() {
    write(ticket,"NINA4-V1");
    start();
    Schedule dj_schedule{};
    struct {bool blocked=false; int bulletins=0; void request(int,int,unsigned){++bulletins;}} vice_break;
    struct {int dj_voice=0,dj_news_minutes=1,dj_spacing_seconds=30; bool pause_unfocused=true;}g_cfg;
    struct {
        fm::NowPlaying np;
        const fm::NowPlaying& now_playing() const{return np;}
        int station_index() const{return 0;}
    } air;
    std::string identity;
    const int air_feed=0,source=0;
    unsigned seq=0;
    const bool extra_live=false,enhanced=true;
    const char* car_label="test";
    const double dt=.25;
    bool talk_free=true,focused=true,g_user_paused=false;
    auto tick=[&]{
#include "Schedule.inc"
    };
    auto change=[&](int seconds,const std::string& title,bool prompt=false) {
        for(int i=1;i<seconds*4;++i)tick();
        ++seq;
        air.np.text=air.np.title=title;
        air.np.artist=prompt?"Open "+title+" to play":"Artist";
        identity=air.np.artist+"\n"+title;
        tick();
    };
    change(0,"A");
    change(2,"B");
    CHECK(!host.busy());
    change(10,"YouTube Music",true);
    CHECK(!host.busy());
    focused=false;
    change(40,"C");
    CHECK(!host.busy());
    focused=true;
    talk_free=false;
    change(35,"D");
    CHECK(!host.busy());
    talk_free=true;
    change(35,"E");
    consume(samples[0],1);
    change(10,"F");
    CHECK(!host.busy());
    for(int i=1;i<=3;++i){
        change(90,"G"+std::to_string(i));
        consume(samples[i],i+1);
    }
    CHECK(vice_break.bulletins==0 && routine==0 && !host.preview_pending());
    change(90,"H");
    CHECK(vice_break.bulletins==1);
    change(35,"I");
    CHECK(routine==1);
    host.close();
    std::cout<<"Scheduler skipped prompt, blocked audio, dialogue, and early changes. Four reads preceded normal news and regular breaks.\n";
}
static void run() {
    CHECK(fs::is_regular_file(fixture/"scratch-only"));
    CHECK(fs::create_directory(old));
    for(int id=1;id<=100;++id)
        write(numbered(old,id),std::string(2*(2600+id),char(id)));
    for(int i=0;i<4;++i) CHECK(fs::file_size(samples[i])==2*lengths[i]);
    CHECK(!fs::exists(ticket) && !fs::exists(history));
    for(const std::string bad:{"","BAD_DATA","NINA4-V1+"}) {
        write(ticket,bad);
        start();
        CHECK(!host.preview() && fs::exists(ticket));
        host.close();
    }
    std::cout<<"Malformed tickets ignored and intact.\n";
    write(ticket,"NINA4-V1");
    fs::create_hard_link(ticket,studio/"linked");
    start();
    CHECK(!host.preview() && fs::exists(ticket));
    host.close();
    fs::rename(ticket,studio/"moved");
    write(ticket,"NINA4-V1");
    start();
    CHECK(!fs::exists(ticket));
    host.set_level(0);
    CHECK(!host.preview() && host.preview_pending());
    host.set_level(100);
    CHECK(host.preview());
    host.silence();
    const auto until=GetTickCount64()+4000;
    while(host.busy()){
        CHECK(!host.begin_block() && GetTickCount64()<until);
        Sleep(1);
    }
    CHECK(host.started_clip()==0 && host.preview_pending() && host.preview());
    while(!host.begin_block()){
        CHECK(host.busy() && GetTickCount64()<until);
        Sleep(1);
    }
    CHECK(host.started_clip()==1);
    for(int i=0;i<6000;++i) {
        float audio[2]{};
        CHECK(host.mix(audio,1.0f));
    }
    host.silence();
    int drained=0;
    do{
        float audio[2]{};
        CHECK(++drained<=1202);
        if(!host.mix(audio,1.0f))break;
    }while(true);
    CHECK(drained>=1199 && !host.busy() && host.preview_pending());
    CHECK(host.finished_clip()==-1 && host.finished_clip()==0);
    std::cout<<"Linked ticket rejected. Muted, cancelled and interrupted reads retained position. Drained "<<drained<<" frames.\n";
    for(int i=0;i<4;++i) {
        CHECK(host.preview() && !host.preview());
        consume(samples[i],i+1);
        std::cout<<"Preview "<<i+1<<" matched all "<<lengths[i]<<" frames.\n";
    }
    CHECK(!host.preview() && !fs::exists(history));
    host.close();
    transitions();
    start();
    CHECK(!host.preview());
    std::cout<<"No fifth clip, rotation write, or automatic replay at restart.\n";
    for(int n:{4,1,2,3,4}){
        CHECK(host.speak(false,0,0,true,false,true));
        consume(numbered(favorites,n),n==4?1:0);
    }
    CHECK(reaction(14,Sky::rain)==1 && reaction(14,Sky::fog)==1 && reaction(1,Sky::unknown)==27);
    CHECK(host.speak(false,0,1,true,true)==1);
    consume(samples[2],3);
    CHECK(host.speak(false,0,27,true,true)==27);
    consume(samples[3],4);
    const int suppressed=host.speak(false,0,27,true,true);
    CHECK(suppressed!=27);
    regular(suppressed);
    for(int i=1;i<18;++i) regular(host.speak(false,0));
    CHECK(host.speak(false,0,27,true,true)==27);
    consume(numbered(events,27),0);
    std::cout<<"Favorites 4/1/2/3/4, rain/fog, nighttime suppression and alternate all passed.\n";
    bool drew114=false;
    for(int n=0;n<225 && !drew114;++n) {
        const int id=host.speak(false,0);
        regular(id);
        drew114=id==114;
    }
    CHECK(drew114 && fs::exists(history));
    std::cout<<"Regular filtered Fennec rotation played 114.\n";
    host.close();
    // A fresh public install has the two included hosts and no legacy bank.
    fs::rename(old,fixture/"legacy");
    for(int v:{1,2}){
        if(fs::exists(history))fs::remove(history);
        CHECK(host.start(studio.wstring(),100,141+v) && host.studio_guest() && host.voice(0)==1);
        const int intro=host.speak(false,v);
        CHECK(intro>=301 && intro<=314);
        consume(numbered(guests,intro-200),intro==314?2:0);
        const int ret=host.speak(true,v);
        CHECK(ret<=-101 && ret>=-104);
        consume(guests/("news-0"+std::to_string(-ret-60)+".pcm"),0);
        CHECK(host.speak(false,v,0,true,false,true));
        consume(samples[0],1);
        for(int id:{45,79,80,73,27}){
            CHECK(host.speak(false,v,id,true,true)==id);
            if(id==27)consume(samples[3],4);
            else consume(numbered(events,host.studio_event(id)),id==73?3:0);
        }
        host.close();
    }
    fs::rename(old.parent_path()/"legacy",old);
    std::cout<<"Both included hosts mixed the guest, returns, saved songs and driving events without Fennec.\n";
    fs::rename(history,studio/"history.previous");
    for(int i:{0,2,3}) fs::rename(samples[i],studio/("omitted-"+std::to_string(i)));
    start();
    CHECK(host.speak(false,0,0,true,false,true));
    consume(numbered(favorites,1),0);
    CHECK(host.speak(false,0,1,true,true)==1);
    consume(numbered(old,1),0);
    CHECK(host.speak(false,0,27,true,true)==27);
    consume(numbered(events,27),0);
    host.close();
    std::cout<<"Missing new favorite, weather, and night tracks fell back cleanly.\n";
    write(ticket,"NINA4-V1");
    start();
    for(int i=0;i<4;++i){
        CHECK(host.preview());
        if(i==1){consume(samples[i],2); continue;}
        const auto deadline=GetTickCount64()+4000;
        while(host.busy()){
            CHECK(GetTickCount64()<deadline && !host.begin_block());
            Sleep(1);
        }
        CHECK(host.error()==2101+i && !host.started_clip());
    }
    CHECK(!host.preview_pending() && !host.preview());
    host.close();
    std::cout<<"Unavailable audition files skipped without blocking subsequent clips.\n";
}
int main(){
    try{run(); return 0;}
    catch(const std::exception& ex){host.close(); std::cerr<<ex.what()<<"\n";return 1;}
}
