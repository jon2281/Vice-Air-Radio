#include "../src/windows_dj.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
using namespace fm::dj;
int wmain(int argc,wchar_t** argv) {
    Schedule s;
    auto tick=[&](const char* label,bool allow=true,int source=1) {
        return s.tick(source,label,.25,allow,1,10);
    };
    for (int i=0;i<30;++i) assert(tick("Intro")==Break::none);
    assert(tick("")==Break::none);
    assert(tick("Intro")==Break::none);
    assert(tick("Next")==Break::line);
    assert(tick("Skip")==Break::none);
    for (int i=0;i<41;++i) assert(tick("Skip")==Break::none);
    assert(tick("Talk",false)==Break::none);
    assert(tick("Talk")==Break::none);
    assert(tick("YT",true,2)==Break::none);
    for(int i=0;i<250;++i) assert(tick("YT",true,2)==Break::none);
    assert(tick("YT2",true,2)==Break::bulletin);
    s.reaction=true;
    assert(tick("YT2",true,2)==Break::reaction);
    s.leave();
    assert(tick("Returned")==Break::none);
    assert(argc==2);
    Host h;
    assert(h.start(argv[1],70,3));
    auto loadClip=[&](bool news) {
        int id=h.speak(news,0,0,false);
        assert(news ? id<0 : id>0);
        assert(h.speak(false,0)==0);
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while (!h.begin_block()) {
            assert(!h.error());
            assert(std::chrono::steady_clock::now()<until);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return id;
    };
    bool used[141]={};
    double seconds=0;
    for(int i=0;i<140;++i) {
        const int id=loadClip(i>=100);
        const int key=id<0?100-id:id;
        assert(key>0 && key<=140 && !used[key]); used[key]=true;
        int frames=0;
        float peak=0, audio[2];
        do {
            audio[0]=.12f; audio[1]=-.12f;
            bool more=h.mix(audio,.79f);
            ++frames;
            assert(std::isfinite(audio[0]) && std::isfinite(audio[1]));
            assert(std::abs(audio[0])<1 && std::abs(audio[1])<1);
            peak=std::max(peak,std::abs(.5f*(audio[0]+audio[1])));
            if (!more) break;
        } while (frames<int(maximum)+1);
        assert(frames>rate && frames<=maximum && peak>.015f);
        assert(std::abs(audio[0]-.12f)<1e-5f && std::abs(audio[1]+.12f)<1e-5f);
        assert(!h.busy()); seconds+=double(frames)/rate;
    }
    loadClip(false);
    for(int i=0;i<10000;++i) {float a[2]={}; assert(h.mix(a,0)); assert(a[0]==0 && a[1]==0);}
    h.silence();
    for(int i=0;i<1205 && h.busy();++i) {float a[2]={};h.mix(a,.79f);}
    assert(!h.busy());
    h.close();
    assert(h.start(std::wstring(argv[1])+L"\\does-not-exist",70,11));
    assert(h.speak(false)>0);
    for(int i=0; i<500 && h.busy();++i) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(h.error()>0 && !h.busy());
    h.close();
    std::cout<<"PASS schedule, cooldown, source change, speech, news, cancellation, missing pack and 140 tracks ("<<seconds<<" s) mixed offline\n";
}
