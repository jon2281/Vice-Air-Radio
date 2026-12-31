#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace fm::live {

// A key reassigned by VISE reaches the next open. A wheel that is already
// open may retain the previous picture until the row itself changes.
// One temporary reference at most, owned by the visible player station.
struct TileFrame {
    int slot=-1;
    uint64_t alias=0,picture=0,labels=0;
    bool valid()const noexcept{return slot>=0 && alias && picture && picture!=alias;}
};
struct TileRecord {
    size_t index=0;
    uint32_t hash=0,label=0;
    uint64_t alias=0;
    // Match only a row appended by this instance to its own table.
    // Never adopt an entry by scanning for an art key or a station name.
    bool matches(const uint8_t* data,size_t count,size_t capacity,
                 uint64_t current,uint64_t wantedAlias)const noexcept{
        if(!data || !hash || !label || !alias || !current || alias!=wantedAlias ||
           count>capacity || count>200 || index>=count)return false;
        const uint8_t* row=data+index*24;
        uint32_t owner=0,name=0;
        uint64_t image=0;
        std::memcpy(&owner,row,4);
        std::memcpy(&name,row+4,4);
        std::memcpy(&image,row+8,8);
        return owner==hash && name==label && image==current;
    }
};

struct WheelRedraw {
    enum class Result { idle,armed,art,labels,both,restored,declined };
    TileFrame shown{};
    uint64_t direct=0,after=0,waitText=0;
    bool refused=false;
    // A short grace period normally coalesces an early title and the next
    // decoded picture. A much later thumbnail still gets its own redraw.
    static constexpr uint64_t intervalMs=220,graceMs=125;

    template<class Apply> Result tick(TileFrame fresh,uint64_t now,Apply&& apply){
        if(!fresh.valid())fresh={};
        if(fresh.slot!=shown.slot || fresh.alias!=shown.alias){
            // On closing or tuning elsewhere, restore the normal alias. It
            // already points to the latest picture; no audio or input action.
            const bool old=direct!=0;
            const bool restored=!old || apply(shown.slot,shown.alias,direct,shown.alias,false);
            shown=fresh;direct=0;after=0;waitText=0;refused=false;
            if(!restored)return Result::declined;
            return old?Result::restored:fresh.valid()?Result::armed:Result::idle;
        }
        if(!fresh.valid() || refused)return Result::idle;
        const bool picture=fresh.picture!=shown.picture;
        const bool words=fresh.labels!=shown.labels;
        if(!words)waitText=0;
        if(!picture && !words)return Result::idle;
        if(words && !waitText)waitText=now+graceMs;
        if(now<after || (!picture && now<waitText))return Result::idle;
        const uint64_t was=direct?direct:shown.alias;
        // Use the already uploaded picture itself as the visible reference.
        // Replacing pixels under a retained name would keep the old frame.
        if(!apply(shown.slot,shown.alias,was,fresh.picture,true)){
            refused=true;
            return Result::declined;
        }
        direct=fresh.picture;shown=fresh;
        after=now+intervalMs;waitText=0;
        return picture?(words?Result::both:Result::art):Result::labels;
    }
};
} // namespace fm::live
