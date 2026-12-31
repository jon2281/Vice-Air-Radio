// Give a deliberate station change the same dedicated player as the phone.
// A missing Windows session is normal on a freshly opened RadioWeb page.
// The media worker owns all browser calls. This object runs on the game tick.
#pragma once
#include "web_launch.hpp"

namespace viceair {
struct WheelWebStart {
    using Outcome=fm::radio_web::Outcome;
    using Binding=fm::radio_web::Binding;
    struct Sample {
        uint64_t now=0;
        // -1 no selected music station, otherwise the actual station slot.
        int webSlot=-1;
        bool vehicle=false, changedCar=false, powered=false, selecting=false;
        bool autoEntry=false, focused=false, blocked=false, manual=false;
        bool otherStation=false,allowOpen=false;
    };
    static constexpr uint64_t settleMs=700, inputGraceMs=900, pendingMs=4500;
    int previous=-1,armed=-1;
    uint64_t inputAt=0,entryAt=0,chosen=0,probeAfter=0,ticket=0;
    bool cold=false,entry=false;
    Binding owner{};

    void finish(bool accepted=false){
        if(ticket)fm::radio_web::launch.end(ticket,accepted);
        ticket=chosen=probeAfter=0;
        cold=entry=false;
        owner={};armed=-1;
    }
    void reset(){
        finish();
        previous=-1;inputAt=entryAt=0;
    }
    // Inspect returns 1 for a settled driver and station, 0 while retuning,
    // and -1 for a different seat or a different station.
    template<class Inspect,class Playing,class Log,class Resolve=decltype(&fm::radio_web::from_shortcut)>
    void tick(const Sample& f,Inspect inspect,Playing playing,Log log,
              Resolve resolve=&fm::radio_web::from_shortcut){
        auto& box=fm::radio_web::launch;
        const uint64_t now=f.now;
        if(!now || !f.vehicle){reset();return;}
        if(f.changedCar){
            reset();
            if(f.autoEntry && f.focused && !f.blocked && !f.manual)entryAt=now;
        }
        const bool changed=f.webSlot!=previous;
        previous=f.webSlot;
        if(changed && armed>=0)finish();
        const bool suspend=ticket && cold && !f.focused && !f.blocked;
        if(f.manual || f.blocked || (!f.focused && !suspend)){
            if(ticket)log("cancelled on interruption");
            finish();entryAt=inputAt=0;return;
        }
        if(!f.autoEntry || f.otherStation || f.selecting ||
           (entryAt && (now<entryAt || now-entryAt>12000)))entryAt=0;
        if(!f.powered){
            // Entering a parked car can report OFF until its engine starts.
            // A user switching the radio off must cancel an existing request.
            if(armed>=0)entryAt=0;
            finish();inputAt=0;return;
        }
        if(f.selecting)inputAt=now;
        if(changed && f.webSlot>=0){
            const bool picked=inputAt && now>=inputAt && now-inputAt<=inputGraceMs;
            if(picked || entryAt){
                armed=f.webSlot;entry=!picked;
                chosen=now;probeAfter=now+settleMs;
                entryAt=inputAt=0;
            }
        }
        if(armed<0)return;
        if(f.otherStation || (entry && !f.autoEntry) || now<chosen ||
           (!ticket && now-chosen>(entry?12000u:pendingMs))){
            finish();return;
        }
        if(!suspend && now>=probeAfter){
            probeAfter=now+250;
            const auto driver=inspect();
            if(driver<0 || (!driver && ticket)){finish();return;}
            if(!driver)return;
            if(!ticket){
                // A normal Windows session may already have handled the switch.
                if(box.active() || playing()){finish();return;}
                owner=resolve();
                cold=!owner.pid;
                if(cold && !f.allowOpen){
                    finish();log("automatic launch disabled, open YouTube Music - Radio");return;
                }
                ticket=cold?box.beginOpen(now,true):box.begin(owner,now,true);
                if(!ticket){finish();return;}
                log(entry?"vehicle entry requested YouTube Music":"station switch requested YouTube Music");
                return;
            }
        }
        if(!ticket)return;
        const auto result=box.poll(ticket,now,&owner,suspend);
        if(result==Outcome::starting)return;
        const bool ok=!suspend && result==Outcome::ready && owner.pid &&
            fm::radio_web::same_binding(owner,resolve());
        finish(ok);
        log(ok?"YouTube Music playback confirmed":result==Outcome::ambiguous?
            "multiple players detected, no further attempts":result==Outcome::unavailable?
            "open YouTube Music - Radio manually":result==Outcome::cancelled?
            "keeping manual pause":"no confirmed queue, no further attempts");
    }
};
} // namespace viceair
