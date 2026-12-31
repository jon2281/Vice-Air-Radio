// Exercise the production WIC reader and the wheel's bind/restore logic
// with synthetic 24-bit BMPs. Never opens a real player or graphics device.
#include "../src/logo_off.cpp"
#include <cassert>
#include <iostream>
#include <thread>
using Bytes=std::shared_ptr<const std::vector<uint8_t>>;
using Image=std::shared_ptr<const fm::CoverImage>;
static Bytes bitmap(int tint){
    std::vector<uint8_t> b(54+24,0);
    b[0]='B';b[1]='M';b[2]=uint8_t(b.size());b[10]=54;b[14]=40;
    b[18]=4;b[22]=2;b[26]=1;b[28]=24;b[34]=24;
    for(size_t i=54;i<b.size();i+=3){b[i]=17;b[i+1]=96;b[i+2]=uint8_t(tint);}
    return std::make_shared<const std::vector<uint8_t>>(std::move(b));
}
struct Target{unsigned changes=0,binds=0,releases=0;uint8_t tint=0;uint64_t pinned=0;bool fail=false;};
// Exercise the real alias code with two different apps, ordinary stations,
// non-sequential station IDs and a second shortcut to the same service.
#include <map>
#include <set>
static void separateTiles(const Image& a,const Image& b){
    using namespace fm;
    struct Ui {
        std::map<uint64_t,uint64_t> aliases;
        std::map<uint64_t,int> tint;
        std::set<uint64_t> released;
        unsigned uploads=0,binds=0;
        bool noSpace=false,wait=false,bad=false;
    } mock;
    g_ui={};g_ui.ctx=&mock;g_ui.size=sizeof g_ui;
    g_started=g_ui_ok=g_custom=g_has_off=true;
    g_on.key=41;g_off.key=42;g_ui_off=false;
    g_ui.picture_rgba=[](void* p,const char* name,uint32_t w,uint32_t h,const uint8_t* px,size_t bytes,uint64_t* out){
        auto& q=*static_cast<Ui*>(p);
        assert(w==2 && h==2 && bytes==16);
        ++q.uploads;
        if(q.noSpace)return VISE_ERR_OUT_OF_MEMORY;
        *out=ui_texture_key(name);
        for(const auto& [_,bound]:q.aliases)assert(*out!=bound);
        q.tint[*out]=px[0];
        return VISE_OK;
    };
    g_ui.picture_bind=[](void* p,uint64_t alias,uint64_t key){
        auto& q=*static_cast<Ui*>(p);
        assert(key!=alias);
        if(q.tint.count(key) && q.wait)return VISE_ERR_UNAVAILABLE;
        if(q.tint.count(key) && q.bad)return VISE_ERR_INVALID_ARG;
        ++q.binds;q.aliases[alias]=key;
        return VISE_OK;
    };
    g_ui.picture_release=[](void* p,uint64_t key){
        auto& q=*static_cast<Ui*>(p);
        for(const auto& [_,bound]:q.aliases)assert(key!=bound);
        assert(q.released.emplace(key).second);return VISE_OK;
    };
    using P=TilePlayer;
    static_assert(tile_player(1,false)==P::spotify && tile_player(1,true)==P::youtube);
    static_assert(tile_player(0,true)==P::none && tile_player(2,false)==P::none);
    const std::vector<P> players{P::none,P::none,P::youtube,P::none,P::spotify,P::spotify};
    const auto ids=station_keys(L"",std::vector<std::wstring>(players.size()),players);
    assert(ids.size()==6 && !ids[0] && !ids[1] && !ids[3] && g_stations.size()==3);
    assert(ids[2] && ids[4] && ids[5] && ids[4]!=ids[5] && ids[4]!=ids[2] && ids[2]!=kCustomLogoAsset);
    assert(g_stations[0].extra==2 && g_stations[1].extra==4 && g_stations[2].extra==5);
    // The second tile has its own previously loaded station logo.
    g_stations[1].p.key=46;
    auto key=[&](int i){return mock.aliases.at(i?ids[i]:kCustomLogoAsset);};
    logo_off_tick(.3,true);
    assert(key(0)==42 && key(2)==41 && key(4)==46 && key(5)==41);
    logo_off_tick(.3,false,a,false,4);
    const auto sp=key(4);
    assert(mock.tint.at(sp)==225 && key(2)==41 && key(0)==42);
    logo_off_tick(.3,false,b,false,2); // old app still reporting
    assert(key(2)==41 && key(4)==sp);
    logo_off_tick(.3,false,b,true,2);
    const auto yt=key(2);
    assert(mock.tint.at(yt)==150 && yt!=sp && key(4)==sp);
    unsigned n=mock.binds;
    for(int i=0;i<1200;i++)logo_off_tick(.016,false,b,true,2);
    assert(mock.binds==n && mock.uploads==2);
    logo_off_tick(.3,false,a,true,1); // live stream, no alias
    assert(mock.binds==n && key(2)==yt && key(4)==sp && key(5)==41);
    logo_off_tick(.3,false,{},false,4); // missing cover
    assert(key(4)==46 && key(2)==yt);
    mock.wait=true;logo_off_tick(.3,false,b,false,4);assert(key(4)==46);
    auto count=mock.uploads;
    mock.wait=false;logo_off_tick(.3,false,b,false,4);
    assert(mock.uploads==count && key(4)!=yt && mock.tint.at(key(4))==150);
    mock.noSpace=true;logo_off_tick(.3,false,a,false,4);
    assert(key(4)==46 && key(2)==yt);
    mock.noSpace=false;logo_off_tick(.3,false,b,false,4);
    mock.bad=true;logo_off_tick(.3,false,a,false,4);
    assert(key(4)==46 && key(2)==yt);
    mock.bad=false;logo_off_tick(.3,false,b,false,4);
    for(int i=0;i<500;i++){
        auto pic=(i%2)?a:b;
        logo_off_tick(.3,false,pic,true,2);
        logo_off_tick(.3,false,pic,false,4);
        assert(key(2)!=key(4) && mock.tint.at(key(4))==pic->rgba[0]);
        assert(mock.tint.at(key(2))==pic->rgba[0] && key(0)==42 && key(5)==41);
    }
    assert(mock.tint.size()==6);
    logo_off_tick(.3,false,b,true,2,false);
    assert(key(2)==41 && key(4)==46 && key(5)==41 && key(0)==42);
    logo_off_tick(.3,false,a,false,5);
    assert(mock.tint.at(key(5))==225 && key(4)==46 && key(2)==41);
    logo_off_stop();
    for(auto [_,bound]:mock.aliases)assert(!bound);
    assert(mock.released.size()==mock.tint.size()+3);
    std::cout<<"Separate app covers: isolation, stale session, fallback, retry, 1000 changes, teardown passed\n";
}
int main(){
    using namespace fm;
    CoverArt worker;
    worker.start(nullptr);
    auto read=[&](Bytes b){
        Image item;
        for(int i=0;i<200 && !item;i++){
            item=worker.tick("same-key",{},b);
            if(!item)Sleep(5);
        }
        assert(item && item->w==4 && item->h==2);
        return item;
    };
    auto a=bitmap(225),b=bitmap(150);
    auto img=read(a);
    assert(img->rgba[0]==225 && read(a)==img);
    // Rapid skips including bogus/missing art and a reused cache key.
    assert(!worker.tick("same-key",{},std::make_shared<const std::vector<uint8_t>>(32,1)));
    for(int i=0;i<50;i++)worker.tick("flicker",{},i%2?a:b);
    auto next=read(b);
    assert(next!=img && next->rgba[0]==150);
    worker.stop();
    Target t;
    g_started=g_ui_ok=g_custom=g_has_off=true;
    g_on.key=41;g_off.key=42;g_ui.ctx=&t;g_ui.size=sizeof g_ui;
    g_ui.picture_rgba=[](void* p,const char* name,uint32_t w,uint32_t h,const uint8_t* px,size_t bytes,uint64_t* k){
        auto& t=*static_cast<Target*>(p);
        assert(bytes==16 && w==2 && h==2);
        if(t.fail)return VISE_ERR_OUT_OF_MEMORY;
        t.tint=px[0];++t.changes;
        for(unsigned i=0;i<3;++i){
            if(std::strcmp(name,WheelCover::names[i])==0){
                *k=43+i;assert(t.pinned!=*k);return VISE_OK;
            }
        }
        assert(false);return VISE_ERR_INVALID_ARG;
    };
    g_ui.picture_bind=[](void* p,uint64_t asset,uint64_t picture){
        auto& t=*static_cast<Target*>(p);
        assert(asset==kCustomLogoAsset);++t.binds;t.pinned=picture;return VISE_OK;
    };
    g_ui.picture_release=[](void* p,uint64_t picture){
        auto& t=*static_cast<Target*>(p);
        assert(t.pinned!=picture);++t.releases;return VISE_OK;
    };
    logo_off_tick(1,false,{});assert(t.pinned==41);
    for(int i=0;i<100;i++)logo_off_tick(.3,false,img,false);
    assert(t.pinned==43 && t.changes==1 && t.binds==2 && t.tint==225);
    logo_off_tick(.3,false,next,true);
    assert(t.pinned==44 && t.changes==2 && t.binds==3 && t.tint==150);
    logo_off_tick(.3,false,{},true);assert(t.pinned==41);
    logo_off_tick(.3,true,next,true);assert(t.pinned==42);
    logo_off_tick(.3,false,next,true);assert(t.pinned==44 && t.changes==2);
    t.fail=true;logo_off_tick(.3,false,img,false);assert(t.pinned==41);
    t.fail=false;logo_off_tick(.3,false,next,true);assert(t.pinned==44);
    // The simulated game keeps a cached title until the alias is rebound.
    // Every change must issue one bind, while idle frames issue none.
    auto binds=t.binds;
    for(int i=0;i<300;++i){
        const auto id=t.pinned;
        auto frame=i%2?next:img;
        logo_off_tick(.3,false,frame,false);
        assert(t.pinned>=43 && t.pinned<=45 && t.pinned!=id);
        assert(t.tint==(i%2?150:225) && t.binds==++binds);
        logo_off_tick(.3,false,frame,false);
        assert(t.binds==binds);
    }
    TrackArt gate;
    Bytes px=a;
    assert(gate.sample(px,true,true,0) && gate.current==a);
    px=bitmap(225);assert(gate.sample(px,true,true,0) && !px && !gate.current);
    px=a;assert(!gate.sample(px,false,true,1) && !px);
    px=b;assert(gate.sample(px,false,true,2) && gate.current==b);
    px=a;assert(!gate.sample(px,false,true,3) && gate.current==b);
    px=b;assert(gate.sample(px,true,true,0) && !px);
    px=b;assert(gate.sample(px,true,true,0) && !px);
    px=b;assert(gate.sample(px,false,true,2) && gate.current==b);
    px=bitmap(150);assert(!gate.sample(px,false,true,3) && gate.current==b);
    logo_off_stop();
    assert(t.releases==5 && t.pinned==0);
    separateTiles(img,next);
    std::cout<<"Custom wheel decode, late covers, cache collision, reuse, fallback, switch, release passed\n";
}
