// No Chrome, account, live controller or game required.
#include "vice_web_entry.hpp"
#include <cassert>
#include <iostream>
#include <string>
using namespace fm::radio_web;
using E=viceair::EntryPower;
struct Ride {
    E::Sample f{};
    E::Check seat=E::Check::alreadyOn;
    bool selected=true,focused=true,busy=false,playing=false;
    Binding browser{};
    int probes=0,reads=0;
    std::string log;
    viceair::WebEntry entry;
    Ride(){f.inVehicle=f.powered=f.custom=true;}
    ~Ride(){entry.reset();}
    void tick(uint64_t time){
        f.now=time;
        entry.tick(f,selected,focused,busy,[&]{++probes;return seat;},
                   [&]{return playing;},[&](const char* msg){log=msg;},[&]{++reads;return browser;});
    }
    void begin(){
        f.entering=true;tick(1000);f.entering=false;
        tick(1200);tick(1450);tick(1700);
    }
};
int main(){
    LaunchBox q;
    {
        const Binding a{17,1700};
        auto test=q.begin(a,100,true);
        assert(test && q.snapshot().respectsManualPause(a,true));
        assert(!q.snapshot().respectsManualPause(a,false));
        assert(!q.snapshot().respectsManualPause({17,1800},true));
        q.end(test);
        test=q.begin(a,300);
        assert(test && !q.snapshot().respectsManualPause(a,true));
        q.end(test);
    }
    auto id=q.beginOpen(1000);assert(id && !q.beginOpen(1020));
    assert(!q.answer(id,Outcome::ready,1100));
    assert(!q.attach(id,{17,0},1100));
    assert(q.poll(id,1150,nullptr,true)==Outcome::starting && !q.waiting(id,1151));
    assert(!q.attach(id,{17,11},1151));
    assert(q.poll(id,1400)==Outcome::starting);
    assert(q.attach(id,{17,11},1410) && !q.attach(id,{17,12},1411));
    Binding b{};
    assert(q.answer(id,Outcome::ready,1420));
    assert(q.poll(id,1430,&b)==Outcome::ready && same_binding(b,{17,11}));
    q.end(id,true);
    auto late=q.beginOpen(2000);q.end(late);
    assert(!q.attach(late,{12,1},2450));
    auto expired=q.beginOpen(3000);
    for(int i=3300;i<19000;i+=500)assert(q.poll(expired,i)==Outcome::starting);
    assert(q.poll(expired,19000)==Outcome::timeout);
    assert(!q.attach(expired,{44,1},19001));
    fm::vice_transport::Startup startup;
    assert(startup.marker(1200) && !startup.marker(1201) && startup.marker(1325));
    assert(startup.retry(1600,1000,false) && !startup.due(2199) && startup.due(2200));
    assert(startup.retry(2200,1000,false) && !startup.retry(2950,1000,false));
    startup={};
    for(auto t:{1600,2200,2950,3850})assert(startup.retry(t,1000,true));
    assert(!startup.retry(4900,1000,true));
    for(int n=0;n<9;++n){
        Ride r;
        if(n==0)r.playing=true;
        if(n==1)r.selected=false;
        if(n==2)r.f.manual=true;
        if(n==3)r.f.powered=false;
        if(n==4)r.f.otherStation=true;
        if(n==5)r.seat=E::Check::passenger;
        if(n==6)r.f.custom=false;
        if(n==7)r.busy=true;
        if(n==8)r.f.block=true;
        r.begin();assert(!r.entry.ticket && !launch.active() && !r.reads);
    }
    for(int n=0;n<8;++n){
        Ride r;r.begin();
        const auto x=r.entry.ticket;
        assert(x && launch.waiting(x,1710) && launch.snapshot().automatic);
        if(n==0)r.f.manual=true;
        if(n==1)r.f.inVehicle=false;
        if(n==2)r.f.otherStation=true;
        if(n==3)r.seat=E::Check::passenger;
        if(n==4)r.busy=true;
        if(n==5)r.f.powered=false;
        if(n==6)r.selected=false;
        if(n==7)r.f.custom=false;
        r.tick(1970);assert(!r.entry.ticket && !launch.active());
        assert(!launch.attach(x,{41,22},2000));
    }
    {
        Ride r;r.begin();auto x=r.entry.ticket;
        r.focused=false;r.f.block=true;r.tick(1800);assert(!launch.waiting(x,1810));
        r.focused=true;r.f.block=false;r.tick(1950);assert(launch.waiting(x,1950));
        r.browser={44,9};assert(launch.attach(x,r.browser,1980));
        assert(launch.answer(x,Outcome::ready,2000));
        r.tick(2030);assert(r.log=="YouTube Music confirmed");
        for(int t=2100;t<60000;t+=160)r.tick(t);
        assert(!launch.active() && !r.entry.ticket && r.reads==2);
    }
    {
        Ride r;r.browser={63,66};r.begin();
        assert(same_binding(launch.snapshot().owner,r.browser));
        assert(launch.answer(r.entry.ticket,Outcome::ready,1750));
        ++r.browser.created;r.tick(1800);
        assert(launch.snapshot().status==Outcome::cancelled);
    }
    std::cout<<"PASS one-shot launch, queue checks, identity, focus, driver, manual controls and release\n";
}
