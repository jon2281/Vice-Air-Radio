// Offline replay of the actual mod-owned station table and VISE alias
// pipeline. No game, executable image, platform account or graphics device.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../src/wheel_inject.cpp"
#include "../src/logo_off.cpp"
#include <array>
#include <cassert>
#include <iostream>
#include <map>
namespace fm {
uint8_t* find_game_base(){assert(false);return nullptr;}
uint32_t world_genre_hash(const char*){assert(false);return 0;}
}
namespace {
using namespace fm;
void quiet(const char*,...){}
struct Wheel {
    alignas(8) std::array<uint8_t,4096> host{};
    alignas(8) std::array<uint8_t,0x4000> rows{};
    int cars[5]={};
    std::map<uint64_t,uint64_t> aliases;
    std::map<uint64_t,int> tint;
    std::vector<uint64_t> keys;
    unsigned uploads=0,refreshes=0;
    bool reject=false;
    uint64_t cached=0,held=0;
    std::array<uint8_t,0x4000> initial;
    std::array<uint8_t,4096> staticHost;
    Wheel(){
        using P=TilePlayer;
        g_built=g_custom=g_ui_ok=g_started=true;
        g_ui_off=false;g_xn=4;g_xown_labels=true;
        g_tab=rows.data();g_obj=(uintptr_t)host.data();
        g_clone=(uint8_t*)&cars[0];g_on.key=41;g_off.key=42;g_has_off=true;
        g_ui={};g_ui.ctx=this;g_ui.size=sizeof g_ui;
        g_ui.picture_rgba=[](void* c,const char* name,uint32_t w,uint32_t h,const uint8_t* data,size_t bytes,uint64_t* out){
            assert(w==2 && h==2 && bytes==16);
            auto& self=*static_cast<Wheel*>(c);
            *out=ui_texture_key(name);++self.uploads;self.tint[*out]=data[0];return VISE_OK;
        };
        g_ui.picture_bind=[](void* c,uint64_t a,uint64_t k){
            auto& self=*static_cast<Wheel*>(c);
            if(self.reject)return VISE_ERR_UNAVAILABLE;
            self.aliases[a]=k;return VISE_OK;
        };
        g_ui.picture_release=[](void*,uint64_t){return VISE_OK;};
        keys=station_keys(L"",std::vector<std::wstring>(5),{P::none,P::spotify,P::youtube,P::none,P::none});
        keys[0]=kCustomLogoAsset;keys[3]=777;keys[4]=888;
        uint16_t n=24,cap=32;uint32_t w=5;
        wr(g_obj+O_TAB,&g_tab,8);wr(g_obj+O_TAB_CNT,&n,2);wr(g_obj+O_TAB_CNT+2,&cap,2);
        wr(g_obj+O_WHEEL,&w,4);
        // Deliberately shuffled identifiers, to catch indexing by id.
        for(int slot=0;slot<5;++slot){
            const auto hash=slot==0?kCustomHash:0x770040u-7u*slot;
            g_xhash[slot]=hash;g_xst[slot]=(uint8_t*)&cars[slot];g_xbuilt[slot]=true;
            wr(g_obj+O_LIST+8u*slot,&g_xst[slot],8);
            ui_record(quiet,5,hash,keys[slot],hash,slot);
        }
        initial=rows;staticHost=host;
        logo_off_tick(.3,true);
    }
    uint64_t image(int n)const{
        uint64_t x{};std::memcpy(&x,rows.data()+(24+n)*24+8,8);return x;
    }
    uint64_t resolve(uint64_t key){return aliases.count(key)?aliases[key]:key;}
    void open(int n){cached=image(n);held=resolve(cached);}
    void frame(int n,uint64_t text,uint64_t now){
        uint64_t a=0,k=0;
        const bool found=logo_player_frame(n,a,k);
        assert(found==(n>=0 && n<3));
        wheel_refresh_player(n,a,k,text,now,quiet);
        if(host[O_CHANGE]){
            assert(n>=0 && n<3);host[O_CHANGE]=0;++refreshes;
            // Re-read a held texture only when the row key changes.
            if(image(n)!=cached)open(n);
        }
        assert(host==staticHost);
        for(size_t i=0;i<rows.size();++i){
            if(n>=0 && n<3 && i/24==size_t(24+n) && i%24>=8 && i%24<=15)continue;
            assert(rows[i]==initial[i]);
        }
    }
};
auto art(int v){auto a=std::make_shared<CoverImage>();a->w=a->h=2;a->rgba.assign(16,uint8_t(v));return a;}
}
int main(){
    using namespace fm;
    Wheel w;
    auto a=art(11),b=art(92),c=art(173);
    uint64_t now=1000;
    for(int n:{1,2,0}){
        bool web=n==2;
        logo_off_tick(.3,false,a,web,n);
        w.open(n);w.frame(n,55,now);assert(w.tint.at(w.held)==11);
        logo_off_tick(.3,false,b,web,n);
        assert(w.tint.at(w.held)==11 && w.tint.at(w.resolve(w.keys[n]))==92); // old bug
        w.frame(n,56,now+=300);assert(w.tint.at(w.held)==92);
        const auto count=w.refreshes;
        for(unsigned i=0;i<240;++i)w.frame(n,56,now+=16);
        assert(count==w.refreshes);
        w.frame(n,57,++now);w.frame(n,57,now+=127);assert(w.refreshes==count+1); // text only
        logo_off_tick(.3,false,c,web,n);w.frame(n,57,now+=300);assert(w.tint.at(w.held)==173);
        w.reject=true;logo_off_tick(.3,false,a,web,n);w.frame(n,57,now+=300);
        assert(w.tint.at(w.held)==173);w.reject=false;
        logo_off_tick(.3,false,a,web,n);w.frame(n,57,now+=300);assert(w.tint.at(w.held)==11);
        logo_off_tick(.3,false,{},web,n);w.frame(n,58,now+=300);assert(w.held==41);
        for(int i=0;i<1000;i++){
            auto v=i%2?a:b;
            logo_off_tick(.3,false,v,web,n);
            w.frame(n,i+100,now+=300);assert(w.tint.at(w.held)==v->rgba[0]);
        }
        w.frame(-1,0,now+=300);assert(w.rows==w.initial);
    }
    w.frame(3,0,now+=300);w.frame(4,0,now+=300);assert(w.rows==w.initial);
    std::cout<<"PASS retained alias reproduced, Custom, Spotify, YouTube Music, title-only changes, late + missing art, retry, 3000 cover changes and idle frames\n";
    // Coalescing preserves the latest result even at sub-frame cadence.
    w.open(1);w.frame(1,1,now+=500);
    assert(w.tint.at(w.held)==11); // last retained Spotify picture
    logo_off_tick(.3,false,c,false,1);w.frame(1,2,now+=300);
    assert(w.tint.at(w.held)==173);
    const auto bursts=w.refreshes;
    logo_off_tick(.3,false,a,false,1);w.frame(1,3,now+=10);
    logo_off_tick(.3,false,b,false,1);w.frame(1,4,now+=10);
    assert(w.refreshes==bursts);w.frame(1,4,now+=230);
    assert(w.refreshes==bursts+1 && w.tint.at(w.held)==92);
    w.frame(2,1,now+=300);assert(w.rows==w.initial);
    w.frame(-1,0,now+=300);
    auto rec=g_tile_rows[1];
    const auto bytes=w.rows.data();
    assert(!rec.matches(bytes,rec.index,32,w.keys[1],w.keys[1]));
    assert(!rec.matches(bytes,32,10,w.keys[1],w.keys[1]));
    assert(!rec.matches(bytes,29,32,w.keys[2],w.keys[1]));
    assert(!rec.matches(bytes,29,32,w.keys[1],w.keys[2]));
    assert(!update_player_row(1,w.keys[2],w.keys[1],123,true));
    assert(!update_player_row(1,w.keys[1],999,123,true));
    auto backup=g_tab;g_tab=w.initial.data();
    assert(!update_player_row(1,w.keys[1],w.keys[1],123,true));g_tab=backup;
    ++g_tile_rows[1].hash;assert(!update_player_row(1,w.keys[1],w.keys[1],123,true));g_tile_rows[1]=rec;
    ++g_tile_rows[1].label;assert(!update_player_row(1,w.keys[1],w.keys[1],123,true));g_tile_rows[1]=rec;
    assert(w.rows==w.initial && w.host==w.staticHost);
    std::cout<<"PASS skip bursts, selection, close, restore, foreign/stale row rejection, unchanged live-station logos and host state\n";
    logo_off_stop();
}
