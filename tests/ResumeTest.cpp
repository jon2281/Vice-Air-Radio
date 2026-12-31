#include "ResumeSpeaker.hpp"
#include "IgnitionLevel.hpp"
#include "spotify_route.hpp"
#include "spotify_capture.hpp"
#include "game_audio.cpp"
#include <cassert>
#include <cstdio>

int main(){
    using namespace fm;
    using namespace fm::resume;
    // Two field cases on 29 December: Spotify launched six seconds before
    // ignition, then a second car waited 19 seconds before entering Settings.
    // Use no player, recording or audio device. Report both failure paths.
    const auto initial=classify(true,true,true,false,false,true,true,false,false);
    int failures=0;
    for(bool web:{false,true}){
        IgnitionLevel guard;
        guard.begin(protectedRoute(initial,0,web,true,true),1000);
        bool quiet=guard.waiting();
        for(unsigned ms=0;ms<=19000;ms+=10){
            const auto out=guard.speaker(0.5f,1000+ms);
            if(out<0.f || out>(ms<=5000?0.f:0.040001f))quiet=false;
        }
        guard.handoff(20000);
        const bool fade=guard.powered(1.f,20000)==0.f &&
            guard.powered(.25f,20175)==.125f && guard.powered(1.f,20350)==1.f;
        std::printf("%s cold car %s, level guard %d, handoff %d\n",quiet&&fade?"PASS":"FAIL",
                    web?"YouTube Music":"Spotify",int(quiet),int(fade));
        if(!quiet || !fade)++failures;
    }
    // A matching cursor on the first decoder callback must not interpolate
    // from the previous song's full level for the first five milliseconds.
    {
        g_on=true;
        game_feed_set_spotify_gain(1.f);game_feed_flush();game_feed_set_live(true);
        const std::vector<int16_t> source(34560,24000);
        game_feed_push(source.data(),17280,kRate,1.f);
        unsigned d=0;assert(game_feed_start_cabin(&d));
        int16_t data[960]{};
        assert(game_feed_read_parked(data,480)==480);
        game_feed_set_spotify_gain(0.f);game_feed_end_parked(true);
        auto cursor=game_feed_reader_start(kRate);
        assert(game_feed_peek(&cursor,data,480)==480);
        int peak=0;for(auto v:data)peak=std::max(peak,std::abs(int(v)));
        std::printf("%s first zero-gain return block peak %d\n",peak?"FAIL":"PASS",peak);
        if(peak)++failures;
        game_feed_set_live(false);game_feed_set_spotify_gain(1.f);game_feed_flush();
    }
    if(failures)return 1;
    // Poll the same state machine as the worker during the prefill, power
    // switch and 90 ms reader confirmation. No sleeps or actual speaker.
    for(bool web:{false,true}){
        const bool protectedSeat=protectedRoute(initial,0,web,true,true);
        for(unsigned delay:{10u,125u,359u,360u,361u,1000u,6000u,19000u}){
            IgnitionLevel level;
            bool local=false;int fades=0;
            for(unsigned ms=0;ms<delay;++ms){
                const bool pending=ms<360;
                assert(!level.advance(protectedSeat,true,pending,local,ms));
                if(ms==360){local=true;level.begin(protectedSeat,ms);}
                assert(level.waiting() && level.powered(.93f,ms)==0.f);
                assert(level.speaker(.5f,ms)<=.040001f);
            }
            const auto transferMs=delay+(local?90u:0u);
            for(unsigned ms=delay;ms<=transferMs+400;++ms){
                if(level.advance(true,false,false,local,ms))++fades;
                if(local && ms==transferMs){level.handoff(ms);++fades;local=false;}
                const float speech=ms>=transferMs+80 && ms<transferMs+260?.25f:1.f;
                const float gain=level.powered(speech,ms);
                assert(gain>=0.f && gain<=speech);
                if(ms<=transferMs)assert(gain==0.f);
                if(ms==transferMs+175)assert(gain==.125f);
                if(ms>=transferMs+350)assert(gain==speech);
            }
            assert(fades==1);
        }
        // Power loss in a running car is a warm, on-foot style takeover.
        // No waiting phase or unrequested second ignition fade.
        IgnitionLevel warm;
        assert(!warm.advance(protectedSeat,true,false,false,50));
        assert(!warm.waiting() && warm.speaker(.32f,51)==.32f);
        warm.begin(true,100);
        assert(!warm.advance(false,true,false,true,200));
        assert(warm.speaker(.31f,210)==.31f && warm.powered(.83f,210)==.83f);
        warm.begin(true,300);warm.handoff(500);
        assert(!warm.advance(false,false,false,false,505));
        assert(warm.powered(.7f,510)==.7f);
    }
    std::puts("PASS 16 starts 10 ms to 19 s, one fade on quick and buffered handoffs, immediate exit and warm return");
    for(unsigned bits=0;bits<256;bits++){
        bool game=bits&1,app=bits&2,bridge=bits&4,portable=bits&8,follow=bits&16;
        bool seated=bits&32,selected=bits&64,car=bits&128;
        const auto c=classify(game,app,bridge,portable,follow,seated,selected,car,car);
        assert((c!=Car::none)==(game && app && bridge && !portable && !follow && (seated?selected:car)));
        assert(!protectedRoute(c,1,true,true,true) && !protectedRoute(c,1,false,true,true));
        assert(protectedRoute(c,0,false,true,true)==(c==Car::transition));
        assert(protectedRoute(c,0,true,true,true)==(c!=Car::none));
        assert(!protectedRoute(c,0,false,false,true) && !protectedRoute(c,0,false,true,false));
        assert(!protectedRoute(c,0,true,false,true) && !protectedRoute(c,0,true,true,false));
        assert(!mayPrime(false,c,false));
    }
    auto outside=classify(true,true,true,false,false,false,false,true,true);
    auto car=protectedRoute(outside,0,true,true,true);
    assert(outside==Car::outside && car);
    assert(classify(true,true,true,false,false,false,false,true,false)==Car::none);
    assert(classify(true,true,true,false,false,true,true,false,true)==Car::transition);
    SpotifyCabinStart old, resumed;
    assert(!old.update(100,true,false,true)); // original post-menu failure on foot
    assert(resumed.update(100,true,mayPrime(false,outside,car),true));
    assert(resumed.update(400,true,mayPrime(true,Car::transition,true),true));
    assert(resumed.update(2599,true,true,true));
    assert(!resumed.update(2600,true,true,true) && !resumed.update(2601,true,true,true));
    assert(holdDirect(car,true,false) && !holdDirect(false,true,true));
    assert(holdDirect(car,false,true) && !holdDirect(car,false,false));
    assert(retain_native_volume(true,false,false,true) && !retain_native_volume(true,false,false,false));
    std::puts("PASS reproduced old on-foot resume failure, guarded restart and timeout, 256 route combinations");

    // Drive the actual feed on the interrupted path. The old flush and all
    // pre-pause PCM must remain unreadable. Only new capture may be claimed.
    g_on=true;
    unsigned depth=0;
    std::vector<int16_t> pcm(48000*2,1000);
    game_feed_flush();game_feed_set_live(true);
    game_feed_push(pcm.data(),22000,kRate,1.f);
    assert(game_feed_start_cabin(&depth));
    game_feed_end_parked(false); game_feed_flush();game_feed_set_live(false);
    assert(!game_feed_start_cabin(&depth));
    resumed={};
    assert(resumed.update(5000,true,mayPrime(false,outside,car),true));
    game_feed_flush();game_feed_set_live(true);
    std::fill(pcm.begin(),pcm.end(),-1000);
    game_feed_push(pcm.data(),17279,kRate,1.f);
    assert(!game_feed_start_cabin(&depth));
    game_feed_push(pcm.data(),1,kRate,1.f);
    assert(game_feed_start_cabin(&depth) && depth==360);
    resumed.finish();
    assert(!game_feed_start_cabin(nullptr));
    int16_t in[960]={};
    assert(game_feed_read_parked(in,480)==480 && in[958]<0);
    SpotifyHandoff transfer;
    assert(transfer.update(5400,true,true,true,5380,false)==SpotifyHandoff::keep);
    assert(transfer.update(5500,false,true,true,5480,true)==SpotifyHandoff::keep);
    assert(transfer.update(5589,false,true,true,5560,true)==SpotifyHandoff::keep);
    assert(transfer.update(5590,false,true,true,5580,true)==SpotifyHandoff::resume);
    game_feed_end_parked(true);
    assert(!game_feed_read_parked(in,480));
    assert(transfer.update(5600,false,true,false,5590,true)==SpotifyHandoff::idle);
    std::puts("PASS pause, cold restart at 360ms with new PCM only, fresh reader and single powered handback");

    // Exercise the live feed's real read/return cursor. The reader must be
    // silent from the first block, including the handoff's 90ms grace time.
    game_feed_flush();game_feed_set_live(true);
    game_feed_push(pcm.data(),42000,kRate,1.f);
    auto cursor=game_feed_reader_start(kRate);
    assert(game_feed_start_cabin(&depth));
    IgnitionLevel start;
    start.begin(protectedRoute(Car::transition,0,true,true,true),1000);
    SpotifyHandoff actual;
    assert(actual.update(4900,false,true,true,4890,true)==SpotifyHandoff::keep);
    assert(actual.update(4989,false,true,true,4970,true)==SpotifyHandoff::keep);
    assert(start.speaker(.5f,4989)==0.f);
    assert(game_feed_read_parked(in,480)==480 && in[0]<0);
    assert(game_feed_peek(&cursor,in,480)==0);
    assert(actual.update(4990,false,true,true,4970,true)==SpotifyHandoff::resume);
    game_feed_set_spotify_gain(0.f);
    game_feed_end_parked(true);
    start.handoff(5150);
    for(unsigned ms=0;ms<=360;ms+=10){
        float speech=ms>=140 && ms<200?.25f:1.f;
        float expected=start.powered(speech,5150+ms);
        game_feed_set_spotify_gain(expected);
        assert(game_feed_peek(&cursor,in,480)==480);
        if(!ms)for(auto value:in)assert(value==0);
        assert(std::abs(in[958]+1000.f*expected)<1.5f);
    }
    std::puts("PASS live feed silent first decoder block, continuous cursor, speech duck and full gain at 350ms");
}
