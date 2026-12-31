#include "vice_live_card.hpp"
#include "station_controls.hpp"
#include <cassert>
#include <cstdio>
using namespace fm;
struct Driver {
    unsigned creates=0,updates=0,destroys=0;
    bool busy=false;
    uint8_t shown=0;
};
struct Sim {
    void* ctx;
    uint32_t create_canvas(void* context,int,int)const{
        auto& d=*static_cast<Driver*>(context);
        ++d.creates;return d.busy?0:d.creates;
    }
    bool update_canvas(void* context,uint32_t,const uint8_t* rgba,size_t bytes,uint32_t width)const{
        auto& d=*static_cast<Driver*>(context);
        assert(bytes==width*2);
        ++d.updates;if(d.busy)return false;
        d.shown=rgba[0];return true;
    }
    void destroy_canvas(void* context,uint32_t)const{++static_cast<Driver*>(context)->destroys;}
};
struct Api{
    void* ctx;
    uint32_t (*create_canvas)(void*,int,int)=[](void* s,int w,int h){return Sim{s}.create_canvas(s,w,h);};
    bool (*update_canvas)(void*,uint32_t,const uint8_t*,size_t,uint32_t)=
        [](void* s,uint32_t id,const uint8_t* data,size_t bytes,uint32_t width){return Sim{s}.update_canvas(s,id,data,bytes,width);};
    void (*destroy_canvas)(void*,uint32_t)=[](void* s,uint32_t id){Sim{s}.destroy_canvas(s,id);};
};
static auto image(int n,int w=2){
    auto p=std::make_shared<CoverImage>();
    p->w=w;p->h=2;p->rgba.assign(w*8,uint8_t(n));return p;
}
int main(){
    live::Card c;int reads=0;
    auto song=[&]{++reads;return CardSong{"Track A","Band A",false};};
    assert(c.refresh(-1,24,song));
    assert(!c.pinned(false,2,true) && !c.pinned(true,0,true) && !c.pinned(true,1,false));
    assert(c.pinned(true,1,true) && c.pinned(true,2,false));
    for(int i=0;i<600;++i)assert(!c.refresh(-1,24,song));
    assert(reads==1);
    assert(c.refresh(-1,25,[]{return CardSong{"Track B","Band B",false};}));
    assert(c.pinned(true,2,false) && c.title=="Track B" && c.artist=="Band B");
    assert(c.refresh(1,25,[]{return CardSong{"Player","Open player",true};}));
    assert(!c.pinned(true,2,true));
    assert(c.refresh(1,26,[]{return CardSong{};}));
    assert(!c.pinned(true,2,true));
    live::Labels labels;
    assert(labels.ready(35,true,true,1));labels.station=true;labels.attempted(1);
    assert(!labels.ready(35,true,true,2));
    assert(labels.ready(35,true,true,101) && labels.station);
    labels.song=true;labels.attempted(101);
    assert(!labels.ready(35,true,true,3000));
    for(int i=0;i<6;++i){
        assert(labels.ready(36,true,true,4000+i*4000));labels.attempted(4000+i*4000);
    }
    assert(!labels.ready(36,true,true,99999));
    assert(labels.ready(37,true,true,100000));
    live::Canvas cv;Driver d;Api api{&d};
    auto a=image(50),b=image(70);
    d.busy=true;
    assert(!cv.upload(&api,a,50,true));
    d.busy=false;assert(!cv.upload(&api,a,149,true));
    assert(cv.upload(&api,a,151,true)==2 && d.shown==50);
    for(uint64_t ms=152;ms<5000;++ms)assert(cv.upload(&api,a,ms,true)==2);
    assert(d.creates==2 && d.updates==1);
    d.busy=true;
    assert(!cv.upload(&api,b,5000,true) && !cv.sent);
    d.busy=false;assert(!cv.upload(&api,b,5030,true));
    assert(cv.upload(&api,b,5100,true)==2 && d.shown==70);
    for(int i=0;i<300;++i){
        const auto cover=image(i);
        assert(cv.upload(&api,cover,5300+i,true)==2 && d.shown==uint8_t(i));
    }
    assert(d.creates==2 && d.destroys==0);
    auto wide=image(23,4);
    assert(cv.upload(&api,wide,6000,true)==3 && d.destroys==1);
    Driver replacement;api.ctx=&replacement;
    assert(cv.upload(&api,wide,6500,true)==1 && replacement.shown==23);
    auto bad=image(80);bad->rgba.pop_back();assert(!cv.upload(&api,bad,6600,true));
    live::CardFrames pair;
    Driver host;api.ctx=&host;
    assert(pair.upload(&api,a,1,true)==1);
    for(int i=0;i<400;++i)assert(pair.upload(&api,a,i+2,true)==1);
    assert(host.updates==1 && host.creates==1);
    assert(pair.upload(&api,b,450,true)==2 && host.shown==70);
    for(int i=0;i<300;++i){
        const auto frame=image(i);
        assert(pair.upload(&api,frame,500+i,true)==1+unsigned(i%2));
        pair.drawn(&api,true,500+i,true);
        assert(host.shown==uint8_t(i) && host.creates==2 && !host.destroys);
    }
    assert(pair.upload(&api,a,900,true)==1);
    for(int i=0;i<3;++i)pair.drawn(&api,false,901+i,true);
    assert(host.destroys==1 && !pair.upload(&api,a,920,true));
    assert(pair.upload(&api,a,1004,true)==3 && host.shown==50);
    host.busy=true;
    assert(!pair.upload(&api,b,1010,true));
    host.busy=false;
    assert(pair.upload(&api,b,1111,true)==2 && host.shown==70);
    Driver other;api.ctx=&other;
    assert(pair.upload(&api,a,1112,true)==1 && other.shown==50);
    for(int i=0;i<3;++i)pair.drawn(&api,false,1201+i,false);
    assert(!other.destroys && !pair.upload(&api,a,1250,false));
    assert(pair.upload(&api,a,1304,false)==1 && other.updates==2);
    std::puts("PASS open wheel, notices, source change, label retries, missing art, busy renderer, same-size skips, resize, host replacement");
}
