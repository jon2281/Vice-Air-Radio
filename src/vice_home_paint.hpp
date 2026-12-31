#pragma once
#include "vice_home_geometry.hpp"
#include "vice_home_frames.hpp"
#include "vice_surface.hpp"
#include <cstdint>

namespace vicehome {
// Private lab only. The normal layout and transport remain fully native.
// On evidence that Home has retained an old frame, submit only the title
// area of the new one to the physical phone's existing target. Never bind
// this sprite to the default display, replace a wallpaper or move the grid.
struct NativePaint {
    enum class Result { inactive,unknownLayout,unavailable,submitted,stopped };
    struct Area {
        float x=0,y=0,w=0,h=0,u=0,v=0;
    };
    static Area crop(const Geometry& g){
        if(!g.exact())return {};
        constexpr float content=478.f;
        const float left=(float(g.w)-744.f)*.5f,cy=float(g.top())+g.heights[3]*.5f;
        // The transport begins at x=480. Reserve a two-unit separator.
        return {(left+content*.5f)/g.w,cy/g.h,content/g.w,69.f/g.h,content/744.f,1.f};
    }
    bool fault=false;
    vise::NativeHandle device{};
    int32_t target=0;
    uint64_t fill=0,clear=0;
    void clearView(){device={};target=0;fill=clear=0;}
    static bool retained(const LiveFrames& frames){
        if(!frames.bound || !frames.alias || frames.active<0 || frames.active>2 ||
           !frames.pages[frames.active].owned || frames.fallback)return false;
        for(size_t i=0;i<frames.pages.size();++i){
            const auto& old=frames.pages[i];
            if(int(i)!=frames.active && old.pending && old.owned && old.refused>=2)return true;
        }
        return false;
    }
    template<class Inv>
    Result paint(const Inv& inv,vise::NativeHandle ped,const LiveFrames& frames,
                 const Geometry& g,bool safe,uint64_t currentFill,uint64_t currentClear){
        namespace n=vise::natives;
        using Surface=vicephone::Surface;
        if(fault)return Result::stopped;
        if(!safe || !retained(frames)){clearView();return Result::inactive;}
        if(!g.exact())return Result::unknownLayout;
        if(fill!=currentFill || clear!=currentClear)clearView();
        const auto held=Surface::handset(inv,ped);
        if(!held.valid())return Result::unavailable;
        const auto phone=Surface::screen(inv,held);
        const auto normal=inv.template try_call<int32_t>(n::HUD::GET_DEFAULT_SCRIPT_RENDERTARGET_RENDER_ID);
        if(!phone || *phone<=0 || !normal || *normal<0 || *phone==*normal)return Result::unavailable;
        if(!target){
            target=*phone;device=held;fill=currentFill;clear=currentClear;
            return Result::unavailable; // verify stable ownership on the next tick
        }
        if(held!=device || target!=*phone)return Result::unavailable;
        const auto box=crop(g);
        const auto key=frames.pages[frames.active].owned;
        const auto hash=vise::game::joaat32(LiveFrames::names[frames.active]);
        if(!hash || !key)return Result::unavailable;
        // VISE's UI kit uses order 4 as the default and resets it after a
        // non-default draw. The existing target is owned by the game.
        if(!inv.invoke_void(n::HUD::SET_TEXT_RENDER_ID,target))return Result::unavailable;
        const bool high=inv.invoke_void(n::GRAPHICS::SET_SCRIPT_GFX_DRAW_ORDER,5);
        const bool drawn=high && inv.invoke_void(n::GRAPHICS::_DRAW_SCRIPT_SPRITE_WITH_UV,key,hash,
            box.x,box.y,box.w,box.h,0.f,255,255,255,255,0.f,0.f,box.u,box.v);
        bool orderOk=inv.invoke_void(n::GRAPHICS::SET_SCRIPT_GFX_DRAW_ORDER,4);
        if(!orderOk)inv.invoke_void(n::GRAPHICS::SET_SCRIPT_GFX_DRAW_ORDER,4);
        bool normalOk=inv.invoke_void(n::HUD::SET_TEXT_RENDER_ID,*normal);
        if(!normalOk)inv.invoke_void(n::HUD::SET_TEXT_RENDER_ID,*normal);
        if(!orderOk || !normalOk || !drawn){fault=true;return Result::stopped;}
        return Result::submitted;
    }
};
} // namespace vicehome
