// No account, real game, browser, or audio needed. Drive the actual request box.
#include "vice_wheel_web.hpp"
#include <cassert>
#include <iostream>
#include <string>
using namespace fm::radio_web;
using Web=viceair::WheelWebStart;
struct Ride {
    Web web;
    Web::Sample s{};
    Binding browser{21,2200};
    int checks=0,reads=0,seat=1;
    bool already=false;
    std::string note;
    Ride(){
        s.vehicle=s.powered=s.focused=s.allowOpen=true;
        tick(500);
    }
    ~Ride(){web.reset();assert(!launch.active());}
    void tick(uint64_t at){
        s.now=at;
        web.tick(s,[&]{++checks;return seat;},[&]{return already;},
                 [&](const char* t){note=t;},[&]{++reads;return browser;});
    }
    void select(int slot=1,uint64_t at=1000){
        s.webSlot=slot;s.selecting=true;tick(at);s.selecting=false;
    }
    uint64_t ready(){
        select();tick(1699);assert(!launch.active() && !checks);
        tick(1700);
        const auto q=launch.snapshot();
        assert(q.serial && q.automatic && q.status==Outcome::starting);
        return q.serial;
    }
};
int main(){
    {
        Ride t;
        const auto id=t.ready();
        assert(!launch.snapshot().opening && same_binding(launch.snapshot().owner,t.browser));
        assert(launch.snapshot().respectsManualPause(t.browser,true));
        assert(!launch.begin(t.browser,1710));
        assert(launch.answer(id,Outcome::ready,1750));t.tick(1760);
        assert(t.note=="YouTube Music playback confirmed");
        for(int n=1800;n<75000;n+=10)t.tick(n);
        assert(!launch.active() && !t.web.ticket && t.reads==2 && t.checks==1);
    }
    {
        Ride t;t.browser={};const auto id=t.ready();
        assert(launch.snapshot().opening);
        t.s.focused=false;t.tick(1800);
        assert(launch.snapshot().paused && !launch.waiting(id,1801));
        t.s.focused=true;t.tick(2100);t.browser={88,555};
        assert(launch.attach(id,t.browser,2110));
        assert(launch.answer(id,Outcome::ready,2140));t.tick(2170);
        assert(t.note=="YouTube Music playback confirmed");
    }
    {
        Ride t;t.browser={};t.s.allowOpen=false;t.select();t.tick(1800);
        assert(!launch.active() && t.note.find("disabled")!=std::string::npos);
    }
    {
        Ride t;t.s.allowOpen=false;assert(t.ready()); // existing player
    }
    {
        Ride t;t.already=true;t.select();t.tick(1800);
        assert(!launch.active() && !t.reads);
    }
    {
        Ride t;t.select();t.s.webSlot=-1;t.tick(1450);t.tick(1850);
        assert(!launch.active() && !t.reads && !t.checks);
    }
    for(int k=0;k<9;k++){
        Ride t;const auto id=t.ready();
        switch(k){
        case 0:t.s.manual=true;break;
        case 1:t.s.blocked=true;break; // menu, cutscene, phone, news, rewind
        case 2:t.s.powered=false;break;
        case 3:t.s.focused=false;break; // warm browser
        case 4:t.s.vehicle=false;break;
        case 5:t.s.changedCar=true;break;
        case 6:t.s.otherStation=true;break;
        case 7:t.s.webSlot=-1;break;
        case 8:t.seat=-1;break;
        }
        t.tick(1999);assert(!launch.waiting(id,2000));
        assert(!launch.answer(id,Outcome::ready,2010));
        assert(!t.web.ticket && !launch.active());
    }
    {
        Ride t;
        t.s.webSlot=1;t.tick(1000);t.tick(2000);
        t.s.selecting=true;t.tick(2100);t.tick(3900);
        assert(!launch.active() && !t.checks); // reopening the same tile is not a source change
    }
    {
        Ride t;t.s.selecting=true;t.tick(1000);
        t.s.selecting=false;t.s.webSlot=1;t.tick(1750);t.tick(2460);
        assert(t.web.ticket); // retune just after closing the wheel
    }
    {
        Ride t;t.s.selecting=true;t.tick(1000);
        t.s.selecting=false;t.s.webSlot=1;t.tick(2200);t.tick(3500);
        assert(!t.web.ticket && !t.reads);
    }
    {
        Ride t;t.seat=0;t.select();t.tick(1700);t.tick(1800);t.tick(1950);
        assert(t.checks==2 && !t.reads);t.seat=1;t.tick(2200);assert(t.web.ticket);
    }
    {
        Ride t;t.seat=0;t.select();t.tick(1700);t.tick(5501);
        t.seat=1;t.tick(5800);assert(!t.web.ticket && !t.reads);
    }
    {
        Ride t;t.seat=-1;t.select();t.tick(1710);
        t.seat=1;t.tick(2650);assert(!t.web.ticket && !t.reads);
    }
    {
        Ride t;t.s.changedCar=t.s.autoEntry=true;t.s.powered=false;t.tick(1000);
        t.s.changedCar=false;t.s.powered=true;t.s.webSlot=1;t.tick(1500);t.tick(2200);
        assert(t.web.ticket && launch.snapshot().automatic);
        t.s.autoEntry=false;t.tick(2250);assert(!t.web.ticket);
    }
    {
        Ride t;t.s.changedCar=true;t.s.webSlot=1;t.tick(1000);
        t.s.changedCar=false;t.tick(2500);assert(!t.web.ticket && !t.reads);
    }
    {
        Ride t;t.s.changedCar=t.s.autoEntry=true;t.s.manual=true;t.tick(1000);
        t.s.changedCar=t.s.manual=false;t.s.webSlot=1;t.tick(1400);t.tick(2100);
        assert(!t.web.ticket);
    }
    {
        Ride t;const auto id=t.ready();t.browser.created++; // PID reused
        assert(launch.answer(id,Outcome::ready,1780));t.tick(1800);
        assert(launch.snapshot().status==Outcome::cancelled);
    }
    {
        Ride t;const auto id=t.ready();
        assert(launch.answer(id,Outcome::ambiguous,1950));t.tick(1975);
        assert(!launch.active() && !t.web.ticket);
        t.tick(3100);assert(!t.web.ticket && t.reads==1);
        t.s.webSlot=-1;t.tick(3200);t.select(1,3400);t.tick(4100);
        assert(t.web.ticket && t.web.ticket!=id && t.reads==2);
    }
    {
        Ride t;
        const auto phone=launch.begin(t.browser,1050);
        t.select(1,1100);t.tick(1800);
        assert(!t.web.ticket && launch.waiting(phone,1801));
        t.web.reset();assert(launch.waiting(phone,1802));launch.end(phone);
    }
    {
        Ride t;t.ready();t.tick(3000);
        assert(!launch.active() && !t.web.ticket); // expired game heartbeat
    }
    std::cout<<"Wheel web cases passed: warm, cold, pause, cutscene, power, focus, vehicle, retune, identity and phone.\n";
}
