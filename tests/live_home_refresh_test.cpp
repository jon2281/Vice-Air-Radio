#ifdef NDEBUG
#undef NDEBUG
#endif
#include "vice_handset.hpp"
#include "vice_home_strip.hpp"
#include "vice_home_feed.hpp"
#include "vice_home_layout.hpp"
#include <optional>
#include <cassert>
#include "station_controls.hpp"
#include "vice_news_trace.hpp"
#include <chrono>
#include <thread>
#include <cstdio>
#include <cstring>

namespace {
using Strip=vicebubble::Strip;
using namespace vicephone;
using Pixels=std::vector<uint8_t>;
using Frames=vicehome::LiveFrames;
namespace db=vise::natives::DATABINDING;
// A held UIImage only re-reads pixels after a property change. Changing
// the alias alone leaves the old image displayed in this model.
// Read the serialized absolute link. A DATABINDING read-back by handle
// can succeed even when the on-screen UIImage is looking under another root.
static bool imageSubscriber(std::string_view path){
    constexpr std::string_view root="ScriptDatastoreRoot.";
    if(!path.starts_with(root))return false;
    path.remove_prefix(root.size());
    const auto dot=path.find('.');
    return dot!=path.npos && path.substr(0,dot)=="viceairhome5313" && path.substr(dot+1)=="frame";
}
static std::string imagePath(){
    using namespace va_rbf;
    Tokens v;
    v.push_back(open("Layout"));
    vicehome::buttons::contents(v,vicehome::artName);
    v.push_back(close());
    auto bytes=write(v);
    Tokens doc;assert(read(bytes.data(),bytes.size(),doc));
    const auto im=vicehome::detail::named(doc,vicehome::buttons::imageName);
    assert(im);
    const auto req=child(doc,child(doc,child(doc,im,"BindingSet"),"LinkRequests"),"Item");
    const auto binding=child(doc,req,"BindingSetup");
    assert(vicehome::detail::value(doc,child(doc,binding,"PathType"),"PATH_ABSOLUTE"));
    const auto k=child(doc,binding,"Path");
    assert(k && doc[k+1].type==kData);
    return doc[k+1].value.c_str();
}
struct HomeModel {
    bool linked=imageSubscriber(imagePath());
    mutable int value=0,writes=0,reads=0,roots=0,removes=0;
    bool invalid=false,refuse=false;
    Pixels held;
    int property=-1;
    template<class T,class... Args>
    std::optional<T> try_call(uint64_t name,Args... args)const{
        const uint64_t v[]={uint64_t(args)...};
        if(name==db::_DATABINDING_ADD_DATA_CONTAINER_FROM_PATH_BY_HASH){
            ++roots;
            assert(sizeof...(args)==2 && !v[0] && v[1]==vise::game::joaat32("viceairhome5313"));
            return invalid?0:51;
        }
        if(name==db::_DATABINDING_ADD_DATA_INT_BY_HASH){
            assert(sizeof...(args)==3 && v[0]==51 && v[1]==vise::game::joaat32("frame") && !v[2]);return 52;
        }
        assert(name==db::DATABINDING_READ_INT && sizeof...(args)==1 && v[0]==52);
        ++reads;return T(value);
    }
    template<class... Args>
    bool invoke_void(uint64_t name,Args... args)const{
        const uint64_t v[]={uint64_t(args)...};
        if(name==db::_REMOVE_DATA_ENTRY){
            assert(sizeof...(args)==1 && v[0]==51 && !value);++removes;return true;
        }
        assert(name==db::_DATABINDING_WRITE_DATA_INT && sizeof...(args)==2 && v[0]==52 && v[1]<4);
        ++writes;if(!refuse)value=int(v[1]);
        return !refuse;
    }
    Pixels render(const std::array<Pixels,4>& pages){
        if(linked && property!=value){
            property=value;assert(!pages.at(value).empty());held=pages.at(value);
        }
        return held;
    }
};
static void rejectUnavailable(){
    using namespace vicehome;
    using R=FrameFeed::Result;
    FrameFeed feed;
    HomeModel m;
    Frames f;
    f.bound=true;f.active=1;f.alias=100;f.serial=1;
    f.pages[1].owned=102;f.pages[1].expected=102;
    assert(feed.update(m,f,true,false,500)==R::idle && !m.roots);
    f.pages[1].pending=true;
    assert(feed.update(m,f,true,true,600)==R::idle && !m.roots);
    f.pages[1].pending=false;
    m.invalid=true;
    assert(feed.update(m,f,true,true,1000)==R::waiting);
    for(int i=1;i<999;i++)assert(feed.update(m,f,true,true,1000+i)==R::idle);
    assert(feed.update(m,f,true,true,2000)==R::waiting);
    assert(feed.update(m,f,true,true,3000)==R::unavailable);
    assert(feed.update(m,f,true,true,8000)==R::idle && m.roots==3 && !m.writes);
    feed.stop(m);
    m.invalid=false;m.refuse=true;
    assert(feed.update(m,f,true,true,9000)==R::unavailable && !m.value);
    feed.stop(m);
    m.refuse=false;
    assert(feed.update(m,f,true,true,10000)==R::routed && m.value==2);
    auto writes=m.writes;
    m.value=89;
    assert(feed.update(m,f,false,true,10010)==R::stale && m.writes==writes);
    feed.stop(m);assert(!m.removes);
}
// Model the game's stale-image failure: the visible image only changes
// after a newly resolved key. No close/reopen occurs in this test.
struct Sink {
    int uploads=0, releases=0, binds=0, refused=0, failures=0;
    uint64_t current=0, cache=0;
    bool direct=false;
    uint64_t held=0,held2=0;
    int releaseAttempts=0;
    std::array<Pixels,4> pixels;
    Pixels display;
    static uint64_t VISE_CALL key(void*,const char* name){
        if(!std::strcmp(name,vicehome::artName))return 100;
        for(int i=0;i<3;++i)if(!std::strcmp(name,Frames::names[i]))return 101+i;
        return 0;
    }
    static vise_status_t VISE_CALL upload(void* ctx,const char* name,uint32_t width,uint32_t height,const uint8_t* bytes,size_t len,uint64_t* out){
        auto& sink=*static_cast<Sink*>(ctx);
        const auto id=key(ctx,name);
        assert(id>=100 && id<=103 && id!=sink.current);
        assert(width==stripWidth && height==stripHeight && len==Strip::size && bytes);
        sink.pixels[id-100].assign(bytes,bytes+len);++sink.uploads;
        if(id==100)sink.direct=true;
        *out=id;
        return VISE_OK;
    }
    static vise_status_t VISE_CALL bind(void* ctx,uint64_t asset,uint64_t picture){
        auto& s=*static_cast<Sink*>(ctx);
        assert(asset==100);
        if(picture){
            assert(!s.direct && picture>=101 && picture<=103 && !s.pixels[picture-100].empty());
            assert(s.current!=picture);
            if(s.refused>0){
                assert(s.current==s.cache);
                --s.refused;++s.failures;
                return VISE_ERR_UNAVAILABLE;
            }
            ++s.binds;
        }
        s.current=picture;
        return VISE_OK;
    }
    static vise_status_t VISE_CALL release(void* ctx,uint64_t id){
        auto& s=*static_cast<Sink*>(ctx);
        assert(id>=100 && id<=103 && id!=s.current && !s.pixels[id-100].empty());
        ++s.releaseAttempts;
        if(id==s.held || id==s.held2)return VISE_ERR_UNAVAILABLE;
        s.pixels[id-100].clear();
        ++s.releases;
        if(id==100)s.direct=false;
        return VISE_OK;
    }
    const Pixels& render(){
        const auto id=direct?100:current;
        if(id!=cache){
            assert(id && !pixels[id-100].empty());
            display=pixels[id-100];cache=id;
        }
        return display;
    }
};
auto cover(int n){
    auto art=std::make_shared<fm::CoverImage>();art->w=art->h=90;
    for(int i=0;i<8100;i++)art->rgba.insert(art->rgba.end(),
        {uint8_t(n*37+30),uint8_t(220-n*26),uint8_t(10+n*55),uint8_t(255)});
    return art;
}
int delta(const Pixels& a,const Pixels& b,int start,int end){
    assert(a.size()==Strip::size && b.size()==Strip::size);
    int count=0;
    for(int y=0;y<stripHeight;y++)for(int x=start;x<end;x++)
        count+=std::memcmp(&a[(y*stripWidth+x)*4],&b[(y*stripWidth+x)*4],4)!=0;
    return count;
}
}
void newsAndCard(){
    using Trace=viceair::NewsTrace;
    using R=Trace::Reason;
    Trace news;
    assert(!news.explain(1000,0,1,R::off));
    assert(news.explain(1000,0,1,R::waiting));
    assert(!news.explain(5000,0,1,R::waiting));
    assert(news.explain(5001,0,1,R::interface_busy));
    assert(!news.explain(5002,0,1,R::audio));
    assert(news.explain(5003,0,1,R::tail));
    assert(!news.explain(5004,0,1,R::tail));
    assert(news.explain(7000,0,2,R::waiting));
    assert(!news.explain(7001,0,2,R::off));
    assert(news.explain(7002,0,2,R::transport));
    for(int mode:{1,2}){
        fm::StationControls c;
        fm::NowPlayingCard card;
        auto step=[&](unsigned seq,uint64_t at,const char* title,bool prompt=false){
            return card.tick(c,{at,seq,true,true,mode,4},[&]{return fm::CardSong{title,"",prompt};});
        };
        card.skipped(-1,900);
        assert(step(1,1000,"First") && card.title=="First");
        card.skipped(-1,1700);
        assert(!step(2,1800,"Open player",true) && !card.card_ms && card.skip_ms==1700);
        assert(!step(3,1950,"") && card.skip_ms==1700);
        assert(step(4,2060,"Second") && !card.skip_ms && card.card_seq==4 && card.title=="Second");
        assert(!step(5,2100,"Open player",true) && !card.card_ms && card.skip_ms);
        assert(step(6,2420,"Third") && card.title=="Third");
        assert(!step(7,2500,"Open player",true) && !card.card_ms);
        assert(!step(7,28000,"Open player",true) && !card.skip_ms);
    }
}
static void retainedConsumer(){
    Sink consumer;
    vise_gameui_api_v1 ui{};ui.size=sizeof ui;ui.ctx=&consumer;
    ui.picture_rgba=Sink::upload;ui.picture_release=Sink::release;ui.picture_bind=Sink::bind;
    Frames frames;
    using State=Frames::State;
    assert(frames.configure(ui,Sink::key,vicehome::artName));
    uint64_t key=0;
    Pixels p(Strip::size,0);
    auto show=[&](uint64_t now,uint8_t id){
        p[0]=id;
        return frames.show(ui,p.data(),stripWidth,stripHeight,p.size(),now,key,true);
    };
    assert(show(1000,10)==Frames::Result::ok && key==101);
    consumer.held=key;
    assert(show(2000,20)==Frames::Result::ok && key==102);
    assert(frames.probe(ui,2549).state==State::none);
    assert(!consumer.releaseAttempts);
    assert(frames.probe(ui,2550).state==State::busy);
    assert(frames.probe(ui,3149).state==State::none && consumer.releaseAttempts==1);
    auto h=frames.probe(ui,3150);
    assert(h.state==State::held && h.serial==1 && h.slot==1 && h.age==1150);
    assert(show(3200,30)==Frames::Result::ok && key==103);
    consumer.held2=102;
    assert(show(3749,40)==Frames::Result::busy);
    assert(frames.probe(ui,3750).state==State::busy);
    assert(show(3751,40)==Frames::Result::busy);
    assert(consumer.pixels[1][0]==10 && consumer.pixels[2][0]==20);
    assert(consumer.current==103 && consumer.pixels[3][0]==30);
    consumer.held2=0;
    assert(frames.probe(ui,4350).state==State::free);
    assert(show(4351,40)==Frames::Result::ok && key==102);
    assert(consumer.pixels[1][0]==10);
    consumer.held=0;
    auto r=frames.probe(ui,4650);
    assert(r.state==State::lateFree && r.serial==1 && r.age==2650);
    assert(consumer.pixels[1].empty());
    assert(show(4651,50)==Frames::Result::ok && key==101);
    frames.release(ui);
    assert(consumer.current==0);
    for(const auto& raw:consumer.pixels)assert(raw.empty());
    std::puts("PASS old frame held across skips, no write while retained, backoff, release, resume");
}

int main(){
    // Simulate the old, unrooted path. The property must remain stale
    // even though the producer's selected index has already changed.
    HomeModel previous; previous.linked=imageSubscriber("viceairhome5313.frame");
    previous.held={12};previous.property=1;previous.value=2;
    std::array<Pixels,4> images;images[1]={12};images[2]={29};
    assert(!previous.linked && previous.render(images)==images[1]);
    previous.linked=imageSubscriber(imagePath());
    if(!previous.linked || previous.render(images)!=images[2]){
        std::fprintf(stderr,"FAIL serialized link %s does not reach the script datastore\n",imagePath().c_str());
        return 7;
    }
    std::puts("PASS old missing datastore root reproduced, serialized link delivers a fresh held image");
    rejectUnavailable();
    retainedConsumer();
    newsAndCard();
    Sink sink;
    vise_gameui_api_v1 ui{};ui.size=sizeof ui;ui.ctx=&sink;ui.picture_rgba=Sink::upload;ui.picture_release=Sink::release;
    ui.picture_bind=Sink::bind;
    Compositor worker;Strip strip;
    assert(strip.frames.configure(ui,Sink::key,vicehome::artName));
    uint64_t t=1000;
    assert(strip.clear(ui,t) && strip.id && sink.uploads==1);
    vicehome::FrameFeed feed;
    HomeModel model;
    using Outcome=vicehome::FrameFeed::Result;
    auto publish=[&](){
        const auto result=feed.update(model,strip.frames,strip.routed,true,t);
        assert(result==Outcome::idle || result==Outcome::routed || result==Outcome::alias);
        assert(model.value==(strip.routed?strip.frames.active+1:0));
        const auto rendered=model.render(sink.pixels);
        assert(rendered==sink.render());return rendered;
    };
    assert(publish()==Pixels(Strip::size,0));
    auto show=[&](const char* title,auto art,const std::string& by=std::string{}){
        for(int i=0;i<300;i++){
            t+=17;
            auto result=strip.compose(ui,worker,title,"buttons",true,t,art,by);
            assert(result!=Strip::Result::unavailable);
            if(result==Strip::Result::ready){
                assert(strip.id && strip.visible && strip.prepared && !strip.busy);
                assert(strip.caption==title && strip.art==art && strip.artist==by);
                return publish();
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        assert(false);return Pixels{};
    };
    auto a=cover(0),b=cover(1),c=cover(2),d=cover(3);
    auto first=show("Ocean After Dark",a);
    const int old=sink.uploads;
    const int writes=model.writes,reads=model.reads;
    for(int i=0;i<120;i++)assert(show("Ocean After Dark",a)==first);
    assert(sink.uploads==old);
    assert(model.writes==writes && model.reads==reads);
    auto second=show("Morning Signal",b);
    auto artOnly=show("Morning Signal",c);
    auto titleOnly=show("Return Trip",c);
    auto diff=[](const char* name,const Pixels& from,const Pixels& to,bool expectArt,bool expectTitle){
        int art=delta(from,to,0,75),title=delta(from,to,75,529),buttons=delta(from,to,529,stripWidth);
        std::printf("%s | art %d title %d controls %d changed pixels\n",name,art,title,buttons);
        assert((art>0)==expectArt && (title>0)==expectTitle && buttons==0);
    };
    diff("next",first,second,true,true);
    diff("late cover",second,artOnly,true,false);
    diff("title only",artOnly,titleOnly,false,true);
    const auto prior=sink.uploads;
    t+=400;
    // A superseded frame may be waiting in the worker, but must never replace the final one.
    for(unsigned i=0;i<12;i++)
        assert(strip.compose(ui,worker,"Pending "+std::to_string(i),"buttons",true,++t,d)==Strip::Result::waiting);
    auto final=show("Ocean After Dark",a);
    assert(sink.uploads==prior+1 && final==first && sink.releases==0);
    assert(sink.uploads==sink.binds && sink.binds==6);
    const auto duo=show("Ocean After Dark",a,"Drive Time");
    const auto otherArtist=show("Ocean After Dark",a,"City Signals");
    diff("artist only",duo,otherArtist,false,true);
    const auto duo2=show("New Lights",b,"Skyline");
    diff("cover, title and artist",otherArtist,duo2,true,true);
    assert(show("Ocean After Dark",a)==first);
    // Holding an alias for a short time must not publish partial or stale pixels.
    sink.refused=2;
    auto retry=show("Morning Signal",b);
    assert(retry==second && sink.failures==2 && strip.routed && !strip.failures);
    auto icon=show("Morning Signal",decltype(b){});
    assert(icon!=second && sink.render()==icon);
    t+=1000;strip.suspend(ui,worker,t);
    assert(!strip.visible && publish()==Pixels(Strip::size,0));
    assert(show("Ocean After Dark",a)==first);
    // Allow transient failures to recover. Fall back to the old direct
    // publication path only after three consecutive unavailable results.
    sink.refused=3;
    assert(show("Morning Signal",b)==second);
    assert(sink.direct && !strip.routed && !sink.current && sink.failures==5);
    assert(strip.id==100 && strip.frames.fallback);
    assert(model.value==0 && model.roots==1);
    feed.stop(model);assert(model.removes==1);
    std::puts("PASS phone image property changed on a held view, no idle calls, fallback and stale handles");
    strip.stop(ui,worker);worker.stop();
    assert(sink.releases==4 && !sink.direct && sink.current==0);
    for(const auto& p:sink.pixels)assert(p.empty());
    std::puts("PASS continuous simulated home, late cover, rapid skips, idle, unchanged buttons, retries and fallback, HUD and news trace");
}
