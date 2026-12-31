// Content of an open control is independent of the transient skip notice.
// The picture and the two labels always belong to the same engine snapshot.
#pragma once
#include "cover_art.hpp"
#include <cstdint>
#include <string>
#include <memory>

namespace fm::live {

struct Card {
    bool valid=false;
    int source=0;
    unsigned revision=0;
    std::string title,artist;
    bool prompt=false;
    template<class Reader>
    bool refresh(int slot,unsigned seq,Reader read){
        if(valid && source==slot && revision==seq)return false;
        auto value=read();
        source=slot;revision=seq;valid=true;
        title=value.title;artist=value.artist;prompt=value.prompt;
        return true;
    }
    // Mode 1 is still the user's opt-in to skip/switch notifications only.
    // The wheel may extend an existing notice but must not generate one.
    bool pinned(bool inWheel,int mode,bool eligibleNotice)const{
        return valid && inWheel && !prompt && !title.empty() &&
               (mode==2 || (mode==1 && eligibleNotice));
    }
};

struct Labels {
    unsigned observed=0,tries=0;
    bool started=false,station=false,song=false;
    uint64_t next=0;
    bool ready(unsigned seq,bool setName,bool setSong,uint64_t now){
        if(!started || observed!=seq){
            started=true;observed=seq;tries=0;station=song=false;next=0;
        }
        return ((setName && !station)||(setSong && !song)) && now>=next && tries<6;
    }
    void attempted(uint64_t now){
        next=now+(100u<<tries);
        ++tries;
    }
};

// The renderer can outlive a track and a player. Keep the uploaded image
// alive until it is replaced so recycling an allocator address is harmless.
struct Canvas {
    using Image=std::shared_ptr<const CoverImage>;
    void* owner=nullptr;
    uint32_t id=0;
    int w=0,h=0;
    Image sent;
    uint64_t retry=0;
    unsigned fails=0;
    void reset(){*this={};}
    uint32_t delay(uint64_t now){
        retry=now+(100u<<(fails<4?fails:4));
        if(fails<4)++fails;
        return 0;
    }
    template<class Bridge>
    uint32_t upload(const Bridge* ui,const Image& frame,uint64_t now,bool canDestroy){
        if(!ui || !frame || !ui->create_canvas || !ui->update_canvas ||
           frame->w<1 || frame->h<1 || frame->w>2048 || frame->h>2048 ||
           frame->rgba.size()!=size_t(frame->w)*frame->h*4)return 0;
        if(owner!=ui->ctx){reset();owner=ui->ctx;}
        if(id && sent==frame)return id;
        if(now<retry)return 0;
        if(id && (w!=frame->w || h!=frame->h)){
            if(!canDestroy || !ui->destroy_canvas)return 0;
            ui->destroy_canvas(owner,id);
            id=0;sent.reset();
        }
        if(!id){
            w=frame->w;h=frame->h;
            id=ui->create_canvas(owner,w,h);
            if(!id)return delay(now);
        }
        if(!ui->update_canvas(owner,id,frame->rgba.data(),frame->rgba.size(),uint32_t(w)*4)){
            // The old image must not appear with the new label.
            sent.reset();
            if(fails>=2 && canDestroy && ui->destroy_canvas){ui->destroy_canvas(owner,id);id=0;}
            return delay(now);
        }
        sent=frame;retry=0;fails=0;
        return id;
    }
};
// A new image uses the other surface. A busy GPU can keep sampling the last
// one until the end of the frame. A normal static card uploads only once.
// Track draw rejection separately from the CPU upload result.
struct CardFrames {
    Canvas page[2];
    unsigned front=0,misses=0;
    void* context=nullptr;
    void reset(){*this={};}
    template<class Bridge>
    uint32_t upload(const Bridge* ui,const Canvas::Image& art,uint64_t now,bool canDestroy){
        if(!ui || !art)return 0;
        if(context!=ui->ctx){reset();context=ui->ctx;}
        const auto next=page[front].sent && page[front].sent!=art?1u-front:front;
        auto& slot=page[next];
        const auto id=slot.upload(ui,art,now,canDestroy);
        if(!id)return 0;
        if(next!=front)misses=0;
        front=next;
        return id;
    }
    template<class Bridge>
    void drawn(const Bridge* ui,bool ok,uint64_t now,bool canDestroy){
        if(ok){misses=0;return;}
        if(++misses<3)return;
        misses=0;
        auto& slot=page[front];
        if(ui && context==ui->ctx && canDestroy && ui->destroy_canvas && slot.id){
            ui->destroy_canvas(context,slot.id);
            slot.id=0;
        }
        slot.sent.reset();
        slot.delay(now);
    }
};
} // namespace fm::live
