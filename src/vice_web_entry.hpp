// A single automatic handoff after the driver's Custom radio has powered up.
// No station changes, re-arming on focus, or browser work on the game thread.
#pragma once
#include "entry_power.hpp"
#include "web_launch.hpp"

namespace viceair {
struct WebEntry {
    using Check=EntryPower::Check;
    using Result=fm::radio_web::Outcome;
    bool armed=false,sawPower=false,cold=false;
    uint64_t start=0,next=0,stable=0,ticket=0;
    fm::radio_web::Binding owner{};

    void reset(bool accepted=false){
        if(ticket)fm::radio_web::launch.end(ticket,accepted);
        *this={};
    }
    template<class Inspect,class Playing,class Log,class Resolve=decltype(&fm::radio_web::from_shortcut)>
    void tick(const EntryPower::Sample& f,bool selected,bool focused,bool interrupted,
              Inspect inspect,Playing playing,Log log,Resolve resolve=&fm::radio_web::from_shortcut){
        const auto now=f.now;
        if(!f.inVehicle || f.entering){
            reset();
            if(f.entering && f.inVehicle && selected && !f.manual && !f.otherStation){
                armed=true;start=now;next=now+200;sawPower=f.powered;
            }
            return;
        }
        if(!armed)return;
        if(!selected || f.manual || f.otherStation || (sawPower && !f.powered) ||
           now<start || (!ticket && now-start>30000)){
            if(ticket)log("cancelled on playback or vehicle change");
            reset();return;
        }
        sawPower|=f.powered;
        if(ticket){
            const bool suspended=cold && !focused && !interrupted;
            if(interrupted || !f.custom || !f.powered || (!suspended && f.block)){
                reset();log("cancelled on interruption");return;
            }
            // Re-check the driver's seat at low frequency during a cold start.
            if(!suspended && now>=next){
                next=now+250;
                if(inspect()!=Check::alreadyOn){reset();log("cancelled on driver change");return;}
            }
            const auto result=fm::radio_web::launch.poll(ticket,now,&owner,suspended);
            if(result==Result::starting)return;
            const bool ok=!suspended && result==Result::ready && owner.pid &&
                fm::radio_web::same_binding(owner,resolve());
            reset(ok);
            log(ok?"YouTube Music confirmed":result==Result::unavailable?
                "open YouTube Music - Radio manually":"no confirmed queue, no further attempts");
            return;
        }
        if(f.block || !focused || interrupted || !f.powered || !f.custom){
            stable=0;return;
        }
        if(now<next)return;
        next=now+250;
        const auto check=inspect();
        if(check==Check::passenger || check==Check::other){reset();return;}
        if(check!=Check::alreadyOn){
            if(check==Check::parked)start=now;
            stable=0;return;
        }
        if(!stable || now-stable>1300){stable=now;return;}
        if(now-stable<500)return;
        if(playing() || fm::radio_web::launch.active()){reset();return;}
        owner=resolve();
        cold=!owner.pid;
        ticket=cold?fm::radio_web::launch.beginOpen(now,true):fm::radio_web::launch.begin(owner,now,true);
        if(!ticket){reset();return;}
        log(cold?"opening YouTube Music":"checking YouTube Music queue");
    }
};
} // namespace viceair
