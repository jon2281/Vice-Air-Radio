#pragma once
// Handset target sequence and phone input list adapted from dazacode/phone-kit,
// mod/dazacode.phone-kit/scripts/phone_kit_runtime.luau (MIT), with thanks
// to vise-trailer and Palmshift for discovering the handset approach.
/*
MIT License

Copyright (c) 2026 dazacode

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#include <vise_game.hpp>
#include <vise_natives.hpp>
#include <cstdint>

namespace vicephone {
namespace nh=vise::natives;
using Handle=vise::NativeHandle;

// Script-thread only. Keep ownership of our target entirely separate from the
// screen the game assigned. The currently held entity can change during a call.
struct Surface {
    int32_t id=0, original=0;
    Handle device{};
    unsigned warm=0;
    bool attached=false,confirmed=false,closing=false;
    uint64_t began=0,swap_at=0,settle_until=0,restore_at=0;
    const char* reason="idle";
    bool fail(const char* what){ reason=what; return false; }

    template<class Inv> static Handle handset(const Inv& inv,Handle ped){
        if(!ped.valid())return {};
        const auto model=inv.template try_call<uint32_t>(nh::MOBILE::_GET_MOBILE_PHONE_MODEL_FOR_PED,ped);
        if(!model || !*model)return {};
        for(const auto hand:{nh::ENTITY::_GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND,
                             nh::ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND}){
            const auto h=inv.template try_call<Handle>(hand,ped);
            if(!h || !h->valid())continue;
            const auto held=inv.template try_call<uint32_t>(nh::ENTITY::GET_ENTITY_MODEL,*h);
            if(held && *held==*model)return *h;
        }
        return {};
    }
    template<class Inv> static auto screen(const Inv& inv,Handle which){
        return inv.template try_call<int32_t>(nh::HUD::_GET_ENTITY_RENDER_TARGET_ID,which,0);
    }
    template<class Inv> bool assign(const Inv& inv,int32_t target){
        return inv.template try_call<int32_t>(nh::GRAPHICS::_UPDATE_RENDER_TARGET_ON_ENTITY,
                                               device,0,target).has_value();
    }
    template<class Inv> static void shield(const Inv& inv){
        // Only while using the phone. Keep Back and transport off the underlying grid.
        static constexpr uint32_t controls[]={
            0x911CB09E,0x0DC15ADD,0x6319DB71,0x4403F97F,0xB1DA5574,0x05CA7C52,
            0xAD7FCC5B,0x1AF81D9E,0xA65EBAB4,0x65F9EC5B,0x82A9B758,0xDEB34313,
            0x43DBF61F,0x37933367,0xC7B5340A,0x308588E6,0x22A3B800,0x156F7119,
            0xD596CFB0,0x771D6E13,0x7C0162C0,0x4CF871D0,
            0xFBD7B3E6,0xA4DB0458,0x6DB8C62F,0xCBD5B26E,0xE624C062,0xE885EF16,
            0x110AD1D2,0x91E9231C,0x17BEC168
        };
        for(auto control:controls) inv.invoke_void(nh::PAD::DISABLE_CONTROL_ACTION,0,control,false);
    }
    template<class Inv> bool retire(const Inv& inv,uint64_t now){
        if(!id){began=0;return true;}
        closing=true;
        if(attached){
            const auto exists=inv.template try_call<bool>(nh::ENTITY::DOES_ENTITY_EXIST,device);
            if(!exists)return true; // unavailable is not evidence it is safe to free
            if(*exists){
                const auto current=screen(inv,device);
                if(!current || *current<=0)return true;
                if(*current==id || (!confirmed && *current==original && !restore_at)){
                    if(!restore_at || now-restore_at>=200){
                        if(assign(inv,original))restore_at=now;
                    }
                    // It may take several ticks for the display to be released.
                    return true;
                }
                // Another app can take the phone. Never clobber its display.
            }
            attached=false;confirmed=false;
        }
        if(!settle_until)settle_until=now+500;
        if(now>=settle_until && inv.invoke_void(nh::GRAPHICS::_DEALLOCATE_RENDER_TARGET,id))
            *this=Surface{};
        return true;
    }
    template<class Inv> bool step(const Inv& inv,Handle ped,bool active,uint64_t now,
                                  uint64_t picture,uint32_t textureHash){
        if(!active || closing)return retire(inv,now);
        if(!began)began=now;
        if(!picture || !textureHash){
            if(now-began>2500)return fail("no handset image");
            return true;
        }
        auto held=handset(inv,ped);
        if(!held.valid()){
            if(!id && now-began<1500)return true;
            return fail("no matching phone in hand");
        }
        if(id && held!=device)return fail("handset changed");
        if(!id){
            auto created=inv.template try_call<int32_t>(nh::GRAPHICS::_ALLOCATE_RENDER_TARGET,690,1206,28,false);
            if(!created || *created<=0)return fail("handset target allocation failed");
            id=*created;device=held;
        }
        if(attached){
            auto current=screen(inv,device);
            if(current && *current==id)confirmed=true;
            // Some runners continue returning the original slot even after
            // the new image is visible. An unchanged slot is not a takeover.
            else if(current && *current>0 && (confirmed || *current!=original))
                return fail("handset changed owners");
        }
        const auto normal=inv.template try_call<int32_t>(nh::HUD::GET_DEFAULT_SCRIPT_RENDERTARGET_RENDER_ID);
        if(!normal || *normal<0 || *normal==id)return fail("default display unavailable");
        if(!inv.invoke_void(nh::HUD::SET_TEXT_RENDER_ID,id))return fail("cannot address handset");
        // No allocations, callbacks or early returns until the previous render target is restored.
        const bool sent=inv.invoke_void(nh::GRAPHICS::_DRAW_SCRIPT_SPRITE_WITH_UV,picture,textureHash,
            .5f,.5f,1.f,1.f,0.f,255,255,255,255,0.f,0.f,1.f,1.f);
        if(!inv.invoke_void(nh::HUD::SET_TEXT_RENDER_ID,*normal)){
            inv.invoke_void(nh::HUD::SET_TEXT_RENDER_ID,*normal);
            return fail("cannot restore default draw target");
        }
        if(!sent)return fail("handset draw failed");
        if(!attached && ++warm>=3){
            const auto previous=screen(inv,device);
            if(!previous || *previous<=0 || *previous==id)return fail("original phone display unavailable");
            original=*previous;
            if(!assign(inv,id))return fail("handset assignment failed");
            swap_at=now;attached=true;
        }
        return true;
    }
};
} // namespace vicephone
