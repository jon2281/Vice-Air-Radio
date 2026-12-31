#pragma once
#include "vice_home_keys.hpp"
#include <vise/game_ui.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace vicehome {
// VISE 1.1 appends picture_key() to the older v1 table. Read only that
// versioned prefix, and verify both the context and the returned length.
// See qa/live_key_abi.cpp, compiled against the actual 1.1 header.
using KeyFor = uint64_t(VISE_CALL*)(void*,const char*);
using GetPrefix = int(VISE_CALL*)(void*,uint32_t);
inline constexpr size_t keyOffset=offsetof(vise_gameui_api_v1,phone_overlay_set)+8*sizeof(void*);
static_assert(sizeof(void*)==8 && keyOffset==704);
inline KeyFor gameKey(GetPrefix read,void* owner){
    if(!read || !owner)return nullptr;
    constexpr uint32_t want=uint32_t(keyOffset+sizeof(KeyFor));
    alignas(void*) unsigned char buf[want]{};
    if(!read(buf,want))return nullptr;
    uint32_t size=0,version=0;
    void* ctx=nullptr;
    std::memcpy(&size,buf+offsetof(vise_gameui_api_v1,size),sizeof size);
    std::memcpy(&version,buf+offsetof(vise_gameui_api_v1,version),sizeof version);
    std::memcpy(&ctx,buf+offsetof(vise_gameui_api_v1,ctx),sizeof ctx);
    if(size<want || version!=VISE_GAMEUI_API_VERSION || ctx!=owner)return nullptr;
    KeyFor fn=nullptr;
    std::memcpy(&fn,buf+keyOffset,sizeof fn);
    return fn;
}

// The layout refers to one private asset name. In VISE, a loaded picture
// takes precedence over an alias of the same name. Never register pixels
// directly under that name while using aliases. Publish a complete frame
// to a DIFFERENT resource first, then repoint the private asset in one call.
struct LiveFrames {
    static constexpr auto& names=frameNames;
    struct Page {
        uint64_t expected=0,owned=0,retired=0;
        uint64_t recheck=0,previousSerial=0;
        unsigned refused=0;
        bool pending=false;
    };
    std::array<Page,3> pages{};
    uint64_t alias=0;
    int active=-1;
    uint64_t serial=0;
    unsigned errors=0;
    int lastStatus=0;
    bool bound=false, fallback=false, attempted=false;
    static constexpr uint64_t coolMs=550;
    enum class Result { ok, busy, error, direct };
    bool configure(const vise_gameui_api_v1& ui,KeyFor key,const char* asset){
        if(attempted)return alias!=0;
        attempted=true;
        if(!key || !ui.ctx || !ui.picture_bind || !ui.picture_rgba || !ui.picture_release)return false;
        const auto a=key(ui.ctx,asset);
        if(!a)return false;
        for(size_t i=0;i<pages.size();i++){
            const auto id=key(ui.ctx,names[i]);
            if(!id || id==a)return false;
            for(size_t j=0;j<i;j++)if(id==pages[j].expected)return false;
            pages[i].expected=id;
        }
        alias=a;
        return true;
    }
    // A bind is only a routing receipt. After a grace period, ask the
    // supported VISE release API about *our previous* picture, never an
    // active alias or a game asset. Keep a busy picture out of circulation.
    // One check per tick at most, then back off to one every five seconds.
    enum class State { none,free,busy,held,lateFree,unsupported };
    struct Receipt { State state; uint64_t serial; uint64_t age; unsigned slot; };
    Receipt probe(const vise_gameui_api_v1& ui,uint64_t now){
        if(!bound || !alias || fallback || !ui.ctx || !ui.picture_release)return {};
        for(size_t i=0;i<pages.size();++i){
            auto& page=pages[i];
            if(int(i)==active || !page.owned || !page.pending || now<page.recheck ||
               now<page.retired || now-page.retired<coolMs)continue;
            const auto status=ui.picture_release(ui.ctx,page.owned);
            auto age=now-page.retired;
            State note=State::none;
            if(status==VISE_OK || status==VISE_ERR_NOT_FOUND){
                note=page.refused>1?State::lateFree:State::free;
                page.owned=0;page.pending=false;page.refused=0;
            }else if(status==VISE_ERR_UNAVAILABLE){
                if(page.refused==0)note=State::busy;
                else if(page.refused==1)note=State::held;
                if(page.refused<3)++page.refused;
                page.recheck=now+(page.refused==1?600u:page.refused==2?1500u:5000u);
            }else{
                // An older host may report a capability error. Fall back to
                // the original time-based reuse policy on that host only.
                note=State::unsupported;page.pending=false;page.refused=0;
            }
            return {note,page.previousSerial,age,unsigned(i)+1};
        }
        return {};
    }
    int available(uint64_t now)const{
        for(int n=1;n<=3;n++){
            int i=(active+n)%3;
            const auto& page=pages[i];
            if(i!=active && !page.pending && (!page.retired || (now>=page.retired && now-page.retired>=coolMs)))return i;
        }
        return -1;
    }
    void release(const vise_gameui_api_v1& ui){
        if(bound && ui.picture_bind && ui.ctx)ui.picture_bind(ui.ctx,alias,0);
        bound=false;
        if(ui.ctx && ui.picture_release)for(auto& page:pages){
            if(page.owned)ui.picture_release(ui.ctx,page.owned);
            page={};
        }
        alias=0;
        active=-1;
    }
    Result failed(const vise_gameui_api_v1& ui,int status){
        // Do not retire the last successfully bound picture before its replacement exists.
        lastStatus=status;
        ++errors;
        // Do not disturb the currently bound frame on transient failures.
        if(status==VISE_ERR_UNAVAILABLE && errors<3)return Result::error;
        // Recover a slot if the picture table is full. The active page
        // stays bound until the direct fallback has been published.
        for(int i=0;i<3;++i){
            auto& page=pages[i];
            if(i==active || !page.owned)continue;
            if(ui.picture_release(ui.ctx,page.owned)==VISE_OK)page.owned=0;
        }
        fallback=true;
        return Result::direct;
    }
    Result show(const vise_gameui_api_v1& ui,const uint8_t* rgba,uint32_t width,uint32_t height,
                size_t len,uint64_t now,uint64_t& key,bool inspect=false){
        if(!alias || fallback)return Result::direct;
        const int next=available(now);
        if(next<0)return Result::busy;
        auto& page=pages[next];
        uint64_t uploaded=0;
        const auto st=ui.picture_rgba(ui.ctx,names[next],width,height,rgba,len,&uploaded);
        if(st!=VISE_OK)return failed(ui,int(st));
        if(!uploaded || uploaded!=page.expected)return failed(ui,VISE_ERR_INVALID_ARG);
        page.owned=uploaded;
        const auto b=ui.picture_bind(ui.ctx,alias,uploaded);
        if(b!=VISE_OK)return failed(ui,int(b));
        if(active>=0){
            auto& old=pages[active];
            old.retired=now;old.recheck=now+coolMs;old.previousSerial=serial;
            old.pending=inspect;old.refused=0;
        }
        page.pending=false;page.refused=0;page.retired=0;
        active=next;
        bound=true;
        errors=0;
        lastStatus=0;
        key=uploaded;
        ++serial;
        return Result::ok;
    }
};
} // namespace vicehome
