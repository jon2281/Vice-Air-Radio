// Simulated VISE host and time. No running game required.
#include <windows.h>
#include <vise_game.hpp>
#include <vise_story.hpp>
#include <cassert>
static uint64_t fakeTime=100000;
static uint32_t character=0x072B3FF4u;
static int mission=0, calls=0, denied=0;
static bool pairActive=false,swapping=false,partnerExists=true,missing=false;
static uint32_t partner=0xD058819Fu;
static uint64_t partnerPed=2;
static float distance=7.f;
static vise_status_t VISE_CALL fake(void*,uint64_t hash,vise_native_ctx_v1* c) {
    namespace n=vise::natives;
    ++calls;
    c->return_count=1;
    if(hash==n::ENTITY::DOES_ENTITY_EXIST)c->returns[0]=c->args[0]==1 || partnerExists;
    else if(hash==n::PLAYER::_IS_SWITCH_PARTNER_ACTIVE)c->returns[0]=pairActive;
    else if(hash==n::PLAYER::_GET_PLAYER_CHARACTER_SWAP_ACTIVE)c->returns[0]=swapping;
    else if(hash==n::PLAYER::_GET_PARTNER_PLAYER_CHARACTER_HASH)c->returns[0]=partner;
    else if(hash==n::PLAYER::_GET_PARTNER_PED){c->return_count=2;c->returns[0]=partnerPed;c->returns[1]=0;}
    else if(hash==n::ENTITY::GET_ENTITY_COORDS){
        if(missing)return VISE_ERR_INVALID_ARG;
        c->return_count=2;
        c->returns[0]=std::bit_cast<uint32_t>(1.f+(c->args[0]==1?0.f:distance));
        c->returns[1]=std::bit_cast<uint32_t>(2.f);
    }
    else if(hash==n::PLAYER::GET_PLAYER_INDEX)c->returns[0]=0;
    else if(hash==n::PLAYER::_GET_PLAYER_CHARACTER_HASH)c->returns[0]=character;
    else if(hash==vise::story::mission_active_hash) {
        if(mission<0){c->return_count=0;return VISE_ERR_INVALID_ARG;}
        c->returns[0]=mission;
    } else {++denied;return VISE_ERR_INVALID_ARG;}
    return VISE_OK;
}
#define GetTickCount64() fakeTime
#include "vodka_game_presence.hpp"
#undef GetTickCount64
int main(){
    vise_host_api_v1 host{};host.size=sizeof(host);host.abi_major=1;host.abi_minor=1;host.invoke_native=&fake;
    host.query_capability=[](void*,vise_str_view_t,int32_t* out)->vise_status_t{*out=1;return VISE_OK;};
    vise::game::NativeInvoker player(&host);
    wchar_t key[72]{};swprintf_s(key,L"Local\\ViceAirPresence5-%lu",GetCurrentProcessId());
    using Frame=fm::presence::Frame;
    HANDLE map=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(Frame),key);
    auto p=(Frame*)MapViewOfFile(map,FILE_MAP_READ,0,0,sizeof(Frame));
    assert(p);
    bool settings=false, pauseHud=false, simulatedMusic=false, providerFailed=false;
    auto tick=[&](bool paused=false,bool valid=true){
        fm::presence::sample(player,vise::NativeHandle{valid?1ull:0ull,0},paused || settings,[&](Frame& f){
            f.menu=fm::presence::menu_state(paused,settings,pauseHud);
            if(simulatedMusic && !paused){
                f.playback=2; f.source=1;
                fm::presence::label(f.station,"Custom");
                fm::presence::media_fields(f,"Test Artist","Test Track");
                if(providerFailed)throw 1;
            }
        });
        fakeTime+=1600;
    };
    for(int i=0;i<299;i++)tick();
    assert(!p->character && !p->mode && calls==0);
    tick(); assert(p->character==1 && p->mode==1);
    character=0xD058819Fu;mission=1;tick();assert(p->character==2 && p->mode==2);
    pairActive=true;tick();assert(p->character==2); // same partner identity
    partner=0x072B3FF4u;tick();assert(p->character==3 && p->mode==2);
    distance=25.1f;tick();assert(p->character==2);
    distance=25.f;tick();assert(p->character==3);
    swapping=true;tick();assert(p->character==2);swapping=false;
    missing=true;tick();assert(p->character==2);missing=false;
    partnerExists=false;tick();assert(p->character==2);partnerExists=true;
    partnerPed=1;tick();assert(p->character==2);partnerPed=2;
    partner=0xD058819Fu;character=0x072B3FF4u;mission=0;tick();assert(p->character==3 && p->mode==1);
    pairActive=false;tick();assert(p->character==1);
    character=0xD058819Fu;
    mission=-1;tick();assert(p->character==2 && !p->mode);
    character=123;tick();assert(!p->character && !p->mode);
    character=0x072B3FF4u;tick(true);assert(!p->character && !p->mode);
    assert(p->menu==2);
    tick(false,false);assert(!p->character && !p->mode);
    assert(p->version==0x35534156 && p->pid==GetCurrentProcessId() && p->seq && !(p->seq&1));
    assert(p->menu==0);
    settings=true;tick();assert(p->menu==1 && !p->character && !p->mode);
    settings=false;pauseHud=true;tick(true);assert(p->menu==1 && !p->playback);
    tick();assert(p->menu==0); // A stale HUD flag alone is insufficient.
    pauseHud=false;simulatedMusic=true;mission=0;tick();
    assert(p->character==1 && p->mode==1 && p->playback==2 && p->source==1);
    assert(!strcmp(p->station,"Custom") && !strcmp(p->artist,"Test Artist") && !strcmp(p->track,"Test Track"));
    tick(true);assert(p->menu==2 && !p->artist[0] && !p->track[0]);
    providerFailed=true;tick();
    assert(!p->character && !p->mode && !p->playback && !p->source && !p->station[0] && !p->artist[0] && !p->track[0]);
    assert(p->version==0x35534156 && p->pid==GetCurrentProcessId());
    struct Tags { std::string artist,title,text; };
    Frame tags{};
    fm::presence::tagged_fields(tags,Tags{"","file stem","file stem"});
    fm::presence::tagged_fields(tags,Tags{"Open player","App","App"});
    fm::presence::tagged_fields(tags,Tags{"","Stream title","Stream title"});
    assert(!tags.artist[0] && !tags.track[0]);
    fm::presence::tagged_fields(tags,Tags{"Band","Track","Band - Track"});
    assert(!strcmp(tags.artist,"Band") && !strcmp(tags.track,"Track"));
    fm::presence::media_fields(tags,"Test Artist","C:\\folder\\track.mp3");
    assert(!strcmp(tags.artist,"Test Artist") && !tags.track[0]);
    fm::presence::media_fields(tags,"Test Artist","https://example.invalid/audio");
    assert(!tags.track[0]);
    fm::presence::media_fields(tags,"Test Artist",std::string(512,'A'));
    assert(!tags.track[0]);
    fm::presence::media_fields(tags,"Test Artist",std::string(511,'A'));
    assert(strlen(tags.track)==511 && !tags.track[511]);
    assert(denied==0);
    UnmapViewOfFile(p);CloseHandle(map);
    puts("PASS: duo, distance, missing partner, VISE allowlist, menu and pause, v5 title metadata, length limits, invalid fields and provider reset");
}
