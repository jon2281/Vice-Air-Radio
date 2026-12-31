#pragma once
#include <windows.h>
#include <vise_game.hpp>
#include <vise_story.hpp>
#include <string>
#include <string_view>
#include <cstddef>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include "Cutscene.hpp"
#include "activity_v6.hpp"

// Game information is limited to enums. Strings are dedicated radio metadata only.
namespace fm::presence {
struct Frame {
    LONG seq; DWORD pid; uint64_t tick;
    uint32_t version, character, mode, playback, source;
    char station[96], artist[256];
    char track[512];
    uint32_t menu; // 0 regular, 1 confirmed menu, 2 timer paused without menu confirmation
};
static_assert(sizeof(Frame)==904 && offsetof(Frame,station)==36 && offsetof(Frame,artist)==132 &&
              offsetof(Frame,track)==388 && offsetof(Frame,menu)==900);
inline uint32_t menu_state(bool paused, bool settings, bool pauseHud) {
    return settings || (paused && pauseHud) ? 1u : paused ? 2u : 0u;
}
template<size_t N> inline void label(char (&out)[N],std::string_view s) {
    out[0]='\0';
    if(s.empty() || s.size()>=N || s.find_first_of("\t\r\n<>/\\|")!=s.npos ||
       !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0))return;
    for (const unsigned char c:s) if(c<32 || c==127)return;
    memcpy(out,s.data(),s.size());
    out[s.size()]='\0';
}
inline void media_fields(Frame& frame,std::string_view artist,std::string_view title) {
    label(frame.artist,artist);
    if(title!=artist) label(frame.track,title);
}
template<typename Track> inline void tagged_fields(Frame& frame,const Track& track) {
    // RadioEngine also uses title for a file stem, a stream line and player prompts.
    // Confirm its two-tag rendering before accepting either field. Never parse text.
    if(track.artist.empty() || track.title.empty() || track.artist==track.title ||
       track.text!=track.artist+" - "+track.title)return;
    media_fields(frame,track.artist,track.title);
}
// The overlay can still confirm a pause page while no script ticks are running.
// It owns only the aligned timestamp following the game-thread frame.
inline void menu_pulse(bool page) {
    static uint64_t due=0;
    const uint64_t now=GetTickCount64();
    if(now<due)return;
    due=now+800;
    wchar_t name[72]{};swprintf_s(name,L"Local\\ViceAirPresence5-%lu",GetCurrentProcessId());
    HANDLE h=OpenFileMappingW(FILE_MAP_WRITE,FALSE,name);
    if(!h)return;
    auto* bytes=static_cast<unsigned char*>(MapViewOfFile(h,FILE_MAP_WRITE,0,0,sizeof(Frame)+8));
    if(bytes){
        InterlockedExchange64(reinterpret_cast<volatile LONG64*>(bytes+sizeof(Frame)),page?LONG64(now):0);
        UnmapViewOfFile(bytes);
    }
    CloseHandle(h);
}
// A partner may be loaded elsewhere. Require both an active pair and nearby live actors.
// Only the combined character enum crosses the bridge. Position never leaves this call.
inline bool together(const vise::game::NativeInvoker& inv,vise::NativeHandle me,uint32_t lead){
    namespace N=vise::natives;
    using Story=vise::game::Protagonist;
    if((lead!=1 && lead!=2) || !inv.call<bool>(N::PLAYER::_IS_SWITCH_PARTNER_ACTIVE) ||
        inv.try_call<bool>(N::PLAYER::_GET_PLAYER_CHARACTER_SWAP_ACTIVE).value_or(true))return false;
    const Story story(inv);
    const uint32_t other=lead==1?Story::kPersCharLucia:Story::kPersCharJason;
    if(story.get_partner_character_hash()!=other)return false;
    const auto partner=story.get_partner_ped();
    if(!partner.valid() || (partner.lo==me.lo && partner.hi==me.hi) ||
       !inv.call<bool>(N::ENTITY::DOES_ENTITY_EXIST,partner))return false;
    const auto a=inv.try_call<vise::Vec3>(N::ENTITY::GET_ENTITY_COORDS,me,true);
    const auto b=inv.try_call<vise::Vec3>(N::ENTITY::GET_ENTITY_COORDS,partner,true);
    auto valid=[](const auto& pos){return pos && std::isfinite(pos->x) && std::isfinite(pos->y) &&
        std::isfinite(pos->z) && (pos->x!=0 || pos->y!=0 || pos->z!=0);};
    if(!valid(a) || !valid(b))return false;
    const double dx=a->x-b->x,dy=a->y-b->y,dz=a->z-b->z;
    return dx*dx + dy*dy + dz*dz <= 25.0*25.0;
}
template<typename Audio> inline void sample(const vise::game::NativeInvoker& inv,vise::NativeHandle ped,bool paused,Audio audio,bool sceneHeld=false) {
    static uint64_t started=GetTickCount64(),due=0;
    static unsigned frames=0;
    if (frames<300)++frames;
    const uint64_t now=GetTickCount64();
    if(now<due)return;
    due=now+1500;
    Frame f{}; f.pid=GetCurrentProcessId(); f.tick=now; f.version=0x35534156;
    wchar_t name[72]{}; swprintf_s(name,L"Local\\ViceAirPresence5-%lu",f.pid);
    const HANDLE h=OpenFileMappingW(FILE_MAP_WRITE,FALSE,name);
    if(!h)return;
    auto* p=static_cast<Frame*>(MapViewOfFile(h,FILE_MAP_WRITE,0,0,sizeof(Frame)));
    if(p){
        uint32_t lead=0;
        try {
            namespace N=vise::natives;
            using Story=vise::game::Protagonist;
            if(!paused && frames>=300 && now-started>=18000 && ped.valid() && inv.call<bool>(N::ENTITY::DOES_ENTITY_EXIST,ped)){
                const auto index=inv.try_call<int>(N::PLAYER::GET_PLAYER_INDEX);
                if(index && *index>=0 && *index<=255) {
                    const auto id=Story(inv).get_character_hash(uint8_t(*index));
                    if(id==Story::kPersCharJason)f.character=1;
                    else if(id==Story::kPersCharLucia)f.character=2;
                    if(f.character){
                        lead=f.character; // Capture the controlled actor before v5 reports the pair.
                        if(together(inv,ped,f.character))f.character=3;
                        const auto flag=vise::story::is_mission_active(inv.host());
                        if(flag.has_value()) f.mode=*flag?2:1;
                    }
                }
            }
            audio(f);
        } catch(...) {
            // Avoid exposing partial or previous metadata if a provider failed.
            f={}; f.pid=GetCurrentProcessId(); f.tick=now; f.version=0x35534156;
        }
        v6::publish(inv,ped,(!sceneHeld && !paused && !f.menu && f.character)?lead:0,f.pid,f.tick);
        if(!(InterlockedIncrement(&p->seq)&1))InterlockedIncrement(&p->seq);
        memcpy(&p->pid,&f.pid,sizeof(Frame)-sizeof(LONG));
        InterlockedIncrement(&p->seq);
        UnmapViewOfFile(p);
    }
    CloseHandle(h);
}
}
