#pragma once
#include "vice_home_frames.hpp"
#include <vise_game.hpp>
#include <vise_natives.hpp>
#include <cstdint>

namespace vicehome {
// Script-thread publisher for one private model. The UI receives a small
// integer. Player data never becomes a script string, path, or resource ID.
struct FrameFeed {
    enum class Result { idle, waiting, routed, alias, unavailable, stale };
    uint32_t root=0,entry=0;
    int32_t current=0;
    uint64_t revision=0,next=0;
    unsigned tries=0;
    bool stopped=false;
    static bool valid(uint32_t x){return x && x!=UINT32_MAX;}
    static int32_t page(const LiveFrames& f,bool routed){
        if(!routed || !f.bound || f.fallback || !f.alias || f.active<0 || f.active>=3)return 0;
        const auto& p=f.pages[f.active];
        return p.owned && p.owned==p.expected && !p.pending ? f.active+1 : 0;
    }
    template<class Inv> bool matches(const Inv& inv,int32_t expected)const{
        if(!valid(entry))return false;
        auto value=inv.template try_call<int32_t>(vise::natives::DATABINDING::DATABINDING_READ_INT,int32_t(entry));
        return value && *value==expected;
    }
    template<class Inv>
    Result update(const Inv& inv,const LiveFrames& f,bool routed,bool ours,uint64_t now){
        namespace db=vise::natives::DATABINDING;
        if(stopped)return Result::idle;
        const int32_t want=ours?page(f,routed):0;
        // Do not allocate a data source on another mod's layout. No native
        // calls for unchanged frames, including while parked or in a menu.
        if(!entry && (!want || now<next))return Result::idle;
        if(entry && want==current && (!want || revision==f.serial))return Result::idle;
        if(!entry){
            ++tries;
            if(!root){
                const auto r=inv.template try_call<uint32_t>(db::_DATABINDING_ADD_DATA_CONTAINER_FROM_PATH_BY_HASH,
                                                            uint64_t(0),vise::game::joaat32(modelName));
                if(r && valid(*r))root=*r;
            }
            if(root){
                const auto e=inv.template try_call<uint32_t>(db::_DATABINDING_ADD_DATA_INT_BY_HASH,
                                 int32_t(root),vise::game::joaat32(fieldName),int32_t(0));
                if(e && valid(*e) && *e!=root)entry=*e;
            }
            if(!entry){
                next=now+1000;
                if(tries<3)return Result::waiting;
                stopped=true;
                return Result::unavailable;
            }
        }
        // Never write through an unreadable or unexpected handle after a
        // session transition. The layout also has a normal alias fallback.
        if(!matches(inv,current)){
            stopped=true;
            return Result::stale;
        }
        if(!inv.invoke_void(db::_DATABINDING_WRITE_DATA_INT,int32_t(entry),want) || !matches(inv,want)){
            stopped=true;
            return Result::unavailable;
        }
        current=want;
        revision=f.serial;
        return want ? Result::routed : Result::alias;
    }
    template<class Inv> void stop(const Inv& inv){
        namespace db=vise::natives::DATABINDING;
        // Let the ordinary game teardown own the model if we cannot verify
        // our last publication. Only the private root can be removed here.
        if(!stopped && valid(root) && matches(inv,current)){
            if(!current || inv.invoke_void(db::_DATABINDING_WRITE_DATA_INT,int32_t(entry),int32_t(0)))
                inv.invoke_void(db::_REMOVE_DATA_ENTRY,root);
        }
        *this={};
    }
};
} // namespace vicehome
