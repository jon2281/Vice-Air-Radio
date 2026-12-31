#include <algorithm>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "Source.inc"

#define CHECK(v) do{if(!(v)){std::cerr<<"Failed line "<<__LINE__<<" " #v "\n"; std::exit(1);}}while(0)
namespace fm { bool game_audio_custom_heard(unsigned,int){return true;} }
struct Player {
    fm::NowPlaying np;
    unsigned seq=0;
    int station_index()const{return 0;}
    unsigned now_playing_seq()const{return seq;}
    const auto& now_playing()const{return np;}
    void song(std::string title){++seq; np={title,title,"Artist"};}
    void prompt(bool second){
        ++seq; np={"YouTube Music","YouTube Music",second?"Play a song in YouTube Music":"Open YouTube Music to play"};
        CHECK(fm::is_player_prompt(np));
    }
};
template<bool Fixed> void drive(){
    Player air;
    fm::dj::Schedule dj_schedule{};
    struct {
        int n=0;
        void silence(){}
        bool busy()const{return false;}
        bool preview_pending()const{return n<4;}
        int voice(int id)const{return id;}
        void preview(){CHECK(n<4); ++n;} // Simulate each short clip finishing before the next skip.
    } host;
    struct {bool blocked=false; int news=0; void request(int,int,unsigned){++news;}} vice_break;
    struct {int dj_voice=0,dj_news_minutes=1,dj_spacing_seconds=30; bool pause_unfocused=true;} g_cfg;
    int normal=0;
    auto run_segment=[&](const auto& np,const char*,bool){CHECK(!fm::is_player_prompt(np));++normal;};
    const char* car_label="YouTube Music";
    bool talk_free=true,focused=true,g_user_paused=false,extra_live=false,enhanced=true;
    int air_feed=0;
    const double dt=0.1;
    auto tick=[&](){
#include "Dispatch.inc"
    };
    auto wait=[&](int tenths){while(tenths-->0)tick();};
    auto change=[&](const char* song,bool second,int tenths){
        const int before=host.n+vice_break.news+normal;
        air.prompt(second); wait(tenths);
        CHECK(host.n+vice_break.news+normal==before);
        if(Fixed)CHECK(dj_schedule.cooldown==0);
        else CHECK(dj_schedule.cooldown>=29.0);
        air.song(song); tick();
    };
    air.song("A"); wait(100);
    change("B",false,1);
    if(!Fixed)std::cout<<"Baseline: first skip missed, cooldown "<<dj_schedule.cooldown<<" seconds.\n";
    CHECK(host.n==int(Fixed));
    wait(350); change("C",true,10); CHECK(host.n==2*int(Fixed));
    wait(350); change("C",false,5); // A reconnect with the same song must not trigger a segment.
    CHECK(host.n==2*int(Fixed));
    CHECK(vice_break.news==0 && normal==0);
    wait(350); change("D",true,2); CHECK(host.n==3*int(Fixed));
    wait(350); change("E",false,8); CHECK(host.n==4*int(Fixed));
    CHECK(vice_break.news==0 && normal==0);
    if(!Fixed){std::cout<<"Baseline reproduced: 0/4 previews with both prompt forms.\n";return;}
    wait(350); change("F",true,3);
    CHECK(vice_break.news==1 && normal==0 && host.n==4);
    wait(350); change("G",false,4);
    CHECK(normal==1 && vice_break.news==1 && host.n==4);
    std::cout<<"Fixed: 4/4 previews. No prompt or same-song triggers. Timed news then normal segment resumed.\n";
}
int main(){drive<false>();drive<true>();}
