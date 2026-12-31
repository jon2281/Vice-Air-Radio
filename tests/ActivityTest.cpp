// SPDX-License-Identifier: GPL-3.0-or-later
// Offline only. A fake host and clock drive the real producer through process-local maps.
#include <windows.h>
#include <vise_game.hpp>
#include <vise_story.hpp>
#include <cassert>
#include <chrono>
#include <limits>
static uint64_t nowMs=100000;
#define GetTickCount64() nowMs
#include "vodka_game_presence.hpp"
#undef GetTickCount64

namespace N=vise::natives;
using World=vise::game::World;
using Frame=fm::presence::Frame;
using Activity=fm::presence::v6::Activity;
using Motion=fm::presence::v6::Motion;
static int stars=4,pursuers=2,hp=24,maximum=100,hour=23;
static bool foot=true,riding=false,swapping=false,pairActive=false;
static uint32_t actor=vise::game::Protagonist::kPersCharJason;
static uint64_t modelKind=0,deny=0,empty=0;
static uint64_t modelId=555;
static float speed=25.125f;
static int speedCalls=0;
static bool vehicleExists=true;
static uint32_t before=World::kWeatherThunder,after=World::kWeatherRain;
static float blend=0.1f;
static int extra=0;
static vise_status_t VISE_CALL fake(void*,uint64_t hash,vise_native_ctx_v1* c) {
    c->return_count=1;
    if(hash==N::ENTITY::GET_ENTITY_SPEED) {
        ++speedCalls;
        assert(c->arg_count==2 && c->args[0]==3 && !c->args[1] && riding && vehicleExists);
    }
    if (hash==deny) return VISE_ERR_INVALID_ARG;
    if (hash==empty) { c->return_count=0;return VISE_OK; }
    auto ped=[&]{ assert(c->arg_count==2 && c->args[0]==1 && c->args[1]==0); };
    if(hash==N::ENTITY::DOES_ENTITY_EXIST)c->returns[0]=c->args[0]!=3 || vehicleExists;
    else if(hash==N::ENTITY::GET_ENTITY_SPEED)c->returns[0]=std::bit_cast<uint32_t>(speed);
    else if(hash==N::PLAYER::_IS_SWITCH_PARTNER_ACTIVE)c->returns[0]=pairActive;
    else if(hash==N::PLAYER::_GET_PLAYER_CHARACTER_SWAP_ACTIVE)c->returns[0]=swapping;
    else if(hash==N::PLAYER::_GET_PARTNER_PLAYER_CHARACTER_HASH)c->returns[0]=vise::game::Protagonist::kPersCharLucia;
    else if(hash==N::PLAYER::_GET_PARTNER_PED){c->return_count=2;c->returns[0]=2;}
    else if(hash==N::ENTITY::GET_ENTITY_COORDS){c->return_count=2;c->returns[0]=std::bit_cast<uint32_t>(3.f);}
    else if(hash==N::PLAYER::GET_PLAYER_INDEX)c->returns[0]=0;
    else if(hash==N::PLAYER::_GET_PLAYER_CHARACTER_HASH)c->returns[0]=actor;
    else if(hash==vise::story::mission_active_hash)c->returns[0]=0;
    else {
        ++extra;
        if(hash==N::PLAYER::GET_PLAYER_WANTED_LEVEL){ped();c->returns[0]=stars;}
        else if(hash==N::LAW::_GET_NUM_LAW_PURSUERS){ped();c->returns[0]=pursuers;}
        else if(hash==N::ENTITY::GET_ENTITY_HEALTH){ped();c->returns[0]=hp;}
        else if(hash==N::ENTITY::GET_ENTITY_MAX_HEALTH){ped();c->returns[0]=maximum;}
        else if(hash==N::PED::GET_VEHICLE_PED_IS_USING){
            assert(c->arg_count==3 && c->args[0]==1 && !c->args[1] && !c->args[2]);
            c->return_count=2;
            c->returns[0]=riding?3:0;
        }
        else if(hash==N::PED::IS_PED_ON_FOOT){ped();c->returns[0]=foot;}
        else if(hash==N::ENTITY::GET_ENTITY_MODEL){assert(c->args[0]==3);c->returns[0]=modelId;}
        else if(hash==N::VEHICLE::IS_THIS_MODEL_A_CAR || hash==N::VEHICLE::IS_THIS_MODEL_A_BIKE ||
                hash==N::VEHICLE::IS_THIS_MODEL_A_BICYCLE || hash==N::VEHICLE::IS_THIS_MODEL_A_BOAT ||
                hash==N::VEHICLE::IS_THIS_MODEL_A_HELI || hash==N::VEHICLE::IS_THIS_MODEL_A_PLANE){
            assert(c->arg_count==1 && c->args[0]==modelId);
            c->returns[0]=hash==modelKind;
        }
        else if(hash==N::CLOCK::GET_CLOCK_HOURS){assert(c->arg_count==0);c->returns[0]=hour;}
        else if(hash==N::MISC::GET_CURR_WEATHER_STATE){
            assert(c->arg_count==3);
            *reinterpret_cast<uint32_t*>(c->args[0])=before;
            *reinterpret_cast<uint32_t*>(c->args[1])=after;
            *reinterpret_cast<float*>(c->args[2])=blend;
        }
        else { assert(false && "Unexpected VISE request"); return VISE_ERR_INVALID_ARG; }
    }
    return VISE_OK;
}

template<class T> struct Mapping {
    HANDLE h;
    const T* row;
    explicit Mapping(int version) {
        wchar_t name[72]{};
        swprintf_s(name,L"Local\\ViceAirPresence%d-%lu",version,GetCurrentProcessId());
        h=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(T),name);
        assert(h && GetLastError()!=ERROR_ALREADY_EXISTS);
        row=static_cast<const T*>(MapViewOfFile(h,FILE_MAP_READ,0,0,sizeof(T)));
        assert(row);
    }
    ~Mapping(){UnmapViewOfFile(row);CloseHandle(h);}
};

int main(int argc, char** argv) {
    vise_host_api_v1 host{};
    host.size=sizeof(host);host.abi_major=1;host.abi_minor=1;host.invoke_native=&fake;
    host.query_capability=[](void*,vise_str_view_t,int32_t* out)->vise_status_t{*out=1;return VISE_OK;};
    vise::game::NativeInvoker inv(&host);
    if(argc==2 && (!strcmp(argv[1],"--managed-reader") || !strcmp(argv[1],"--managed-motion"))){
        // The C# smoke test creates both maps for this child PID before releasing stdin.
        // Keep synthetic values private to that test. Never use a runner's PID.
        if(getchar()!='R')return 2;
        if(!strcmp(argv[1],"--managed-motion")) {
            riding=true;foot=false;modelId=0x123456780000022BULL;
            modelKind=N::VEHICLE::IS_THIS_MODEL_A_HELI;
        }
        const uint64_t uptime=GetTickCount64();
        if(uptime<22000)return 3;
        for(int i=0;i<=300;++i) {
            nowMs=i==300?uptime:uptime-21000;
            fm::presence::sample(inv,{1,0},false,[](Frame& f){
                f.playback=2;f.source=1;
                fm::presence::media_fields(f,"Test Artist","Test Track");
            });
        }
        return extra?0:4;
    }
    Mapping<Frame> base(5);
    const auto& b=*base.row;
    auto tick=[&](bool paused=false,bool scene=false,bool fail=false,bool advance=true){
        if(advance)nowMs+=1600;
        fm::presence::sample(inv,{1,0},paused,[&](Frame& f){
            if(fail)throw 1;
            f.menu=paused?2:0;
        },scene);
    };
    for(int i=0;i<302;++i)tick();
    assert(b.character==1 && b.mode==1 && !extra);
    auto benchmark=[&](const char* name){
        using Clock=std::chrono::steady_clock;
        constexpr int count=5000;
        const auto start=Clock::now();
        for(int i=0;i<count;++i)tick();
        const auto elapsed=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        printf("%s %d simulated producer polls %.2f ms total %.2f us/poll\n",name,count,elapsed/1000.,elapsed/count);
    };
    benchmark("v5 alone");
    assert(!extra);
    Mapping<Activity> sidecar(6);
    const auto& a=*sidecar.row;
    tick();
    assert(a.seq==2 && a.pid==b.pid && a.tick==b.tick && a.tick==nowMs && a.version==0x36534156);
    assert(a.stars==4 && a.pursuit==1 && a.health==24 && a.transport==1 && a.hour==23 && a.weather==4 && a.actor==1);
    const auto count=extra;
    tick(false,false,false,false);
    assert(a.seq==2 && count==extra);
    auto blank=[&]{
        assert(a.tick==nowMs && a.tick==b.tick && !(a.seq&1));
        assert(a.stars==-1 && a.pursuit==-1 && a.health==-1 && !a.transport && a.hour==-1 && !a.weather && !a.actor);
    };
    tick(true);blank();assert(b.menu==2);
    tick(false,true);blank();assert(b.character==1);
    tick(false,false,true);blank();assert(!b.character);
    swapping=true;tick();blank();swapping=false;
    actor=123;tick();blank();
    actor=vise::game::Protagonist::kPersCharJason;pairActive=true;tick();assert(a.actor==1 && b.character==3 && a.health==24);pairActive=false;
    actor=vise::game::Protagonist::kPersCharLucia;tick();assert(a.actor==2 && b.character==2);
    stars=6;pursuers=0;tick();assert(a.stars==6 && !a.pursuit);
    stars=1;pursuers=2;tick();assert(a.stars==1 && a.pursuit==1);
    deny=N::LAW::_GET_NUM_LAW_PURSUERS;tick();assert(a.stars==1 && a.pursuit==-1);deny=0;
    for(int bad : {-1,7,99}){stars=bad;tick();assert(a.stars==-1 && a.pursuit==-1);}
    stars=0;tick();assert(!a.stars && !a.pursuit);
    hp=50;maximum=200;tick();assert(a.health==25);
    hp=49;tick();assert(a.health==24);
    hp=0;tick();assert(a.health==0);
    maximum=0;tick();assert(a.health==-1);
    maximum=100;hp=101;tick();assert(a.health==-1);
    hp=-1;tick();assert(a.health==-1);
    hp=100;tick();assert(a.health==100);
    empty=N::ENTITY::GET_ENTITY_HEALTH;tick();assert(a.health==-1);empty=0;
    hour=24;blend=.5f;tick();assert(a.hour==-1 && !a.weather);
    hour=0;blend=.9f;tick();assert(!a.hour && a.weather==3);
    after=World::kWeatherSun;tick();assert(a.weather==1);
    after=World::kWeatherFog;tick();assert(a.weather==5);
    after=World::kWeatherSnow;tick();assert(a.weather==6);
    after=999;tick();assert(!a.weather);
    deny=N::MISC::GET_CURR_WEATHER_STATE;tick();assert(!a.weather);deny=0;
    foot=false;tick();assert(!a.transport);
    riding=true;tick();assert(a.transport==2);
    for (uint64_t id : {555ULL, 0x123456780000022BULL}) {
        modelId=id;
        modelKind=N::VEHICLE::IS_THIS_MODEL_A_CAR;tick();assert(a.transport==3);
        modelKind=N::VEHICLE::IS_THIS_MODEL_A_BIKE;tick();assert(a.transport==4);
        modelKind=N::VEHICLE::IS_THIS_MODEL_A_BICYCLE;tick();assert(a.transport==4);
        modelKind=N::VEHICLE::IS_THIS_MODEL_A_BOAT;tick();assert(a.transport==5);
        modelKind=N::VEHICLE::IS_THIS_MODEL_A_HELI;tick();assert(a.transport==6);
        modelKind=N::VEHICLE::IS_THIS_MODEL_A_PLANE;tick();assert(a.transport==6);
    }
    deny=N::PED::GET_VEHICLE_PED_IS_USING;tick();assert(!a.transport);
    assert(!speedCalls);
    deny=0;riding=false;foot=true;stars=4;after=World::kWeatherThunder;hour=23;hp=24;
    actor=vise::game::Protagonist::kPersCharJason;
    benchmark("v5 + v6");
    {
        Mapping<Motion> optional(7);
        const auto& m=*optional.row;
        auto verify=[&](int kind,int cms,int controlled=1) {
            assert(m.pid==b.pid && m.pid==a.pid && m.tick==nowMs && m.tick==a.tick && m.tick==b.tick);
            assert(m.version==0x37534156 && m.seq && !(m.seq&1));
            assert(m.actor==a.actor && m.actor==controlled);
            assert(m.transport==kind && a.transport==(kind>=7?6:kind));
            assert(m.speedCms==cms);
        };
        tick();verify(1,-1);assert(!speedCalls);
        riding=true;foot=false;
        for(uint64_t id : {555ULL,0x123456780000022BULL}) {
            modelId=id;
            auto vehicleTest=[&](uint64_t native,int kind) {
                const int prior=speedCalls;
                modelKind=native;tick();verify(kind,2513);
                assert(speedCalls==prior+1);
                tick(false,false,false,false);
                assert(speedCalls==prior+1);
            };
            vehicleTest(0,2);
            vehicleTest(N::VEHICLE::IS_THIS_MODEL_A_CAR,3);
            vehicleTest(N::VEHICLE::IS_THIS_MODEL_A_BIKE,4);
            vehicleTest(N::VEHICLE::IS_THIS_MODEL_A_BICYCLE,4);
            vehicleTest(N::VEHICLE::IS_THIS_MODEL_A_BOAT,5);
            vehicleTest(N::VEHICLE::IS_THIS_MODEL_A_PLANE,7);
            vehicleTest(N::VEHICLE::IS_THIS_MODEL_A_HELI,8);
        }
        speed=0;tick();verify(8,0);
        speed=500;tick();verify(8,50000);
        for(float invalid : {-1.f,500.001f,std::numeric_limits<float>::quiet_NaN(),
                             std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity()}){
            speed=invalid;tick();verify(8,-1);
        }
        speed=80;
        deny=N::ENTITY::GET_ENTITY_SPEED;tick();verify(8,-1);deny=0;
        empty=N::ENTITY::GET_ENTITY_SPEED;tick();verify(8,-1);empty=0;
        deny=N::ENTITY::GET_ENTITY_MODEL;tick();verify(2,8000);deny=0;
        const int total=speedCalls;
        vehicleExists=false;tick();verify(0,-1);vehicleExists=true;
        deny=N::PED::GET_VEHICLE_PED_IS_USING;tick();verify(0,-1);deny=0;
        tick(true);verify(0,-1,0);assert(b.menu==2);
        tick(false,true);verify(0,-1,0);
        tick(false,false,true);verify(0,-1,0);
        swapping=true;tick();verify(0,-1,0);swapping=false;
        actor=123;tick();verify(0,-1,0);
        assert(speedCalls==total);
        actor=vise::game::Protagonist::kPersCharLucia;
        tick();verify(8,8000,2);
        riding=false;foot=true;tick();verify(1,-1,2);
    }
    const int disconnected=speedCalls;
    riding=true;foot=false;tick();
    assert(speedCalls==disconnected && a.transport==6 && b.character==2);
    puts("PASS: v7 exact 32-byte map, speed bounds, absent and invalid values, wide model IDs, aircraft, suppression and old-reader fallback");
    puts("PASS: v6 optional map, matching v5 ticks, reset, identity, wanted, pursuit, health, transport, clock, weather and missing natives");
}
