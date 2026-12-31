// Build in a VS x64 shell with cl /EHsc /O2 /std:c++20 /DNOMINMAX dj_rotation_test.cpp ole32.lib sapi.lib
// Pass a disposable dj-r4 folder containing the R5.1b Studio and AfterHours banks.
// To also exercise actual private audio pass the second argument "fennec" with dj and FennecLocal installed in the fixture.
#include "../src/windows_dj.hpp"
#include <cassert>
#include <chrono>
#include <set>
#include <iostream>
using namespace fm::dj;
int wmain(int argc,wchar_t** argv){
    assert(argc>=2);
    const std::wstring path=argv[1];
    const std::wstring file=path+L"\\vice-air-rotation-v1.bin";
    assert(!Rotation::exists(file));
    Rotation r;
    r.init(path,1,false);
    assert(r.extended);
    for(int pool=0;pool<int(r.decks.size());++pool){
        const auto expected=r.decks[pool].choices;
        assert(!expected.empty());
        int previous=-1;
        for(int rep=0;rep<2;++rep){
            std::set<int> seen;
            for(size_t i=0;i<expected.size();++i){
                const int id=r.decks[pool].draw(r.rng);
                assert(id!=previous && seen.insert(id).second);
                previous=id;
                if(i==expected.size()/2){
                    assert(r.save());
                    r.init(path,i+91,false);
                }
            }
            assert(std::vector<int>(seen.begin(),seen.end())==expected);
        }
    }
    assert(r.pick(false,true,53,true)==53);
    assert(r.save()); r.init(path,222,false);
    assert(r.pick(false,true,53,true)!=53);
    assert(r.pick(false,false,70,true)==70);
    assert(r.save()); r.init(path,222,false);
    assert(r.pick(false,false,70,true)!=70);
    assert(r.pick(false,true,500,true)==0);
    assert(r.pick(false,false,1000,true)==0);
    r.init(path,7,true);
    for(int j=0;j<30;j++){
        std::set<int> seen;
        for(int i=0;i<4;i++) {
            int id=r.pick(false,true,1001+j,true);
            assert((id-1001)%30==j && seen.insert(id).second);
        }
    }
    assert(r.save());
    FILE* f=nullptr; assert(!_wfopen_s(&f,file.c_str(),L"wb") && f);
    fputs("corrupt",f);fclose(f);
    r.init(path,1,false);
    assert(r.pick(false,true,0,true)>80);
    assert(DeleteFileW(file.c_str()));
    Host h;assert(h.start(path,70,2));
    assert(h.has_extension());
    auto play=[&](int v,int report,bool after){
        int id=h.speak(after,v,report,true);
        assert(id);
        auto until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while(!h.begin_block()){
            assert(!h.error() && std::chrono::steady_clock::now()<until);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        int frames=0;
        for(;;){
            float a[2]{};
            bool more=h.mix(a,.85f);
            assert(std::isfinite(a[0]) && std::abs(a[0])<=1 && a[1]==a[0]);
            ++frames;if(!more)break;
        }
        assert(frames>4800 && frames<=int(maximum) && !h.busy());
        return id;
    };
    for(int v=1;v<=2;++v){
        std::set<int> seen;
        for(size_t i=0;i<r.decks[Rotation::Studio].choices.size();++i){
            int id=play(v,0,false);
            assert(seen.insert(id).second);
            if(i==9){h.close();assert(h.start(path,70,4));}
        }
        seen.clear();
        for(int i=0;i<20;++i)assert(seen.insert(play(v,0,true)).second);
    }
    for(int i=0;i<30;i++){
        std::set<int> seen;
        for(int j=0;j<3;++j)assert(seen.insert(play(1,1001+i,false)).second);
    }
    if(argc>2){
        assert(h.voice(0)==0 && h.extra_lines()>0);
        std::set<int> seen;
        for(int i=0;i<100+h.extra_lines();++i){
            int id=h.speak(false,0,0,false);
            assert(id>0 && seen.insert(id).second);
            auto end=std::chrono::steady_clock::now()+std::chrono::seconds(4);
            while(!h.begin_block()){
                assert(!h.error() && std::chrono::steady_clock::now()<end);
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            float a[2]{};
            while(h.mix(a,.75f)){a[0]=a[1]=0;}
        }
        for(int i=0;i<40+h.extra_returns();++i)assert(seen.insert(play(0,0,true)).second);
    }
    h.close();
    std::cout<<"PASS saved permutations, boundary, event cooldowns, optional bank, corrupt state, both voices, restarts, local reports; local extras "<<h.extra_lines()<<" + "<<h.extra_returns()<<"\n";
}
