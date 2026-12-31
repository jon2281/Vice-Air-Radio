// Bounded rotating textures for the Custom wheel entry. Images have already been
// decoded by CoverArt. No files or player/network requests from the UI thread.
#pragma once
#include "cover_art.hpp"
#include <vise/game_ui.hpp>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
namespace fm {
struct WheelCover {
    using Image=std::shared_ptr<const CoverImage>;
    Image displayed,failed;
    // Style the same Custom asset throughout. A new upload must be a new
    // dictionary entry so show() does not skip the next alias bind.
    static constexpr const char* names[]={
        "vice_air_custom_now_01","vice_air_custom_now_02","vice_air_custom_now_03"
    };
    std::array<uint64_t,3> owned{};
    unsigned next=0,serial=0;
    uint64_t key=0;
    bool owns(uint64_t value)const{
        return value && std::find(owned.begin(),owned.end(),value)!=owned.end();
    }
    int tries=0;
    Image retry;
    // Only the active Custom source can change the artwork. Keep existing
    // station and off logos available on every failure, including out of slots.
    uint64_t prepare(const vise_gameui_api_v1& api,const Image& current,uint64_t bound=0,
                     const std::string& bank={}) {
        if(!current || !api.ctx || api.size<offsetof(vise_gameui_api_v1,picture_rgba)+sizeof api.picture_rgba ||
           !api.picture_rgba || !api.picture_release)return 0;
        if(current==failed)return 0;
        // A transient failure for A must not blacklist it forever when a
        // skipped B still happens to be our last successful upload.
        failed.reset();
        if(current==displayed){retry.reset();tries=0;return key;}
        if(current!=retry){retry=current;tries=0;}
        unsigned slot=next;
        // A failed bind leaves the previous alias active. Never recycle it.
        if(bound && owned[slot]==bound)slot=(slot+1)%3;
        const int w=current->w,h=current->h,n=std::min(w,h);
        if(n<1||w>512||h>512||current->rgba.size()!=size_t(w)*h*4)return 0;
        const auto* pixels=current->rgba.data();
        std::vector<uint8_t> crop;
        if(w!=h){
            crop.resize(size_t(n)*n*4);
            for(int y=0;y<n;++y)
                std::memcpy(crop.data()+size_t(y)*n*4,pixels+((y+(h-n)/2)*w+(w-n)/2)*4,n*4);
            pixels=crop.data();
        }
        uint64_t out=0;
        // Upload only on a new decoded image. Each extra has its own three
        // names so rebinding one service can't replace another service's art.
        const auto label=bank.empty()?std::string{}:bank+"_now_"+std::to_string(slot+1);
        auto st=api.picture_rgba(api.ctx,bank.empty()?names[slot]:label.c_str(),n,n,pixels,size_t(n)*n*4,&out);
        if(st!=VISE_OK || !out){
            if(st!=VISE_ERR_UNAVAILABLE || ++tries>=4)failed=current;
            return 0;
        }
        owned[slot]=out;
        next=(slot+1)%3;++serial;
        key=out;displayed=current;failed.reset();retry.reset();tries=0;
        return key;
    }
    void release(const vise_gameui_api_v1& api){
        for(size_t i=0;i<owned.size();++i){
            const auto id=owned[i];
            if(id && api.picture_release && std::find(owned.begin(),owned.begin()+i,id)==owned.begin()+i)
                api.picture_release(api.ctx,id);
        }
        *this={};
    }
};
// Some Windows players announce a title before they publish their picture.
// Recheck a provisional thumbnail after a title change. All samples are
// scheduled on the media worker. No disk, player or network I/O in a draw.
struct TrackArt {
    using Bytes=std::shared_ptr<const std::vector<uint8_t>>;
    Bytes previous,current;
    // Protect fast A -> B -> C skips too. If B never had artwork, A's
    // delayed cover still needs a second independent confirmation on C.
    bool sample(Bytes& art,bool changed,bool stream,unsigned index){
        if(changed){
            if(stream && current)previous=current;
            if(!stream)previous.reset();
            current.reset();
        }
        if(stream && previous && art && *previous==*art && (!current || *current!=*art)){
            // A different valid cover already won. Ignore a late regression.
            // A real shared album cover may be reused after the settling time.
            if(current || index<2)art.reset();
        }
        if(!changed && (!art || (current && *current==*art)))return false;
        current=art;
        return true;
    }
};
struct ArtWindow {
    uint64_t next=0;
    unsigned i=0;
    bool due(uint64_t now,bool changed,bool enabled){
        if(changed){i=0;next=0;return true;}
        return enabled && next && now>=next;
    }
    void sampled(uint64_t now,bool found,bool stream=false){
        constexpr uint64_t delays[]={650,1550,3500,7000};
        // Both RadioWeb and Spotify can send the old cover at +650 ms.
        // Sample once more at +2200 ms, continuing only for missing art.
        next=(i>=4 || (found && i>=(stream?2u:1u)))?0:now+delays[i];
        if(i<4)++i;
    }
};
} // namespace fm
