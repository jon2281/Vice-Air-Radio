#pragma once
#include "radio_web.hpp"
#include "vice_transport.hpp"
#include <functional>
#include <mutex>

namespace fm::radio_web {
// Set once by the plug-in before the media worker starts. A fresh install
// ships the same checked helper under the radio's own data directory.
inline std::mutex helperGuard;
inline std::wstring installedRadio;
inline void setRadioFolder(const std::wstring& radio){
    std::lock_guard<std::mutex> lock(helperGuard);
    installedRadio=radio;
}
inline std::wstring radioHelperFolder(){
    std::lock_guard<std::mutex> lock(helperGuard);
    const auto& s=installedRadio;
    if(s.size()<4 || s.size()>=MAX_PATH-30 || !((s[0]>=L'A'&&s[0]<=L'Z')||(s[0]>=L'a'&&s[0]<=L'z'))||
        s[1]!=L':' || s[2]!=L'\\' || s.find(L':',2)!=s.npos || s.find(L'/')!=s.npos)return {};
    if(GetDriveTypeW(s.substr(0,3).c_str())!=DRIVE_FIXED)return {};
    const std::wstring dir=s+L"\\dj-r4";
    for(size_t i=3;i<dir.size();){
        const auto j=dir.find(L'\\',i);
        const auto name=dir.substr(i,j==s.npos?s.npos:j-i);
        if(name.empty() || name.back()==L'.'||name.back()==L' ')return {};
        const auto flags=GetFileAttributesW(dir.substr(0,j).c_str());
        if(flags==INVALID_FILE_ATTRIBUTES || !(flags&FILE_ATTRIBUTE_DIRECTORY) ||
           (flags&(FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_REPARSE_POINT)))return {};
        if(j==s.npos)break;
        i=j+1;
    }
    return dir;
}
// One short-lived request per press. The screen renews the request while
// the same player is being selected. No COM calls while holding this lock.
enum class Outcome { none, starting, ready, missing, ambiguous, declined, timeout, cancelled, unavailable };
struct Request {
    uint64_t serial=0, start=0, live=0;
    Binding owner{};
    Outcome status=Outcome::none;
    bool opening=false, paused=false, automatic=false;
    bool respectsManualPause(Binding current,bool pausedByListener) const {
        return automatic && pausedByListener && owner.pid && owner.created &&
            same_binding(current,owner);
    }
    bool valid(uint64_t now) const {
        // A new browser needs time to publish its window and restore its queue.
        const auto lifetime=opening?16000u:vice_transport::Activation::maxWait;
        return serial && (opening || (owner.pid && owner.created)) && now>=start &&
               now-start<lifetime && (now<live || now-live<1200);
    }
};
class LaunchBox {
    std::mutex mu;
    Request q{};
    std::atomic<bool> pending{false};
    uint64_t sequence=0;
public:
    uint64_t begin(Binding b,uint64_t now,bool automatic=false){
        std::lock_guard l(mu);
        if(!b.pid || !b.created || !now || (q.serial && q.valid(now)))return 0;
        q={++sequence,now,now,b,Outcome::starting,false,false,automatic};
        pending=true;
        return q.serial;
    }
    // An explicit launch is distinct from an invalid or stale player ID.
    uint64_t beginOpen(uint64_t now,bool automatic=false){
        std::lock_guard l(mu);
        if(!now || (q.serial && q.valid(now)))return 0;
        q={++sequence,now,now,{},Outcome::starting,true,false,automatic};
        pending=true;
        return q.serial;
    }
    bool attach(uint64_t id,Binding b,uint64_t now){
        std::lock_guard l(mu);
        if(!b.pid || !b.created || q.serial!=id || !q.opening || q.owner.pid ||
           q.paused || !q.valid(now) || q.status!=Outcome::starting)return false;
        q.owner=b;
        return true;
    }
    bool active() const {return pending.load();}
    Request snapshot(){
        std::lock_guard l(mu);return q;
    }
    bool waiting(uint64_t id,uint64_t now){
        std::lock_guard l(mu);
        return q.serial==id && !q.paused && q.status==Outcome::starting && q.valid(now);
    }
    Outcome poll(uint64_t id,uint64_t now,Binding* owner=nullptr,bool paused=false){
        std::lock_guard l(mu);
        if(!id || q.serial!=id)return Outcome::cancelled;
        if(!q.valid(now)){q.status=Outcome::timeout;pending=false;}
        if(q.status==Outcome::starting){q.live=now;q.paused=paused;}
        if(owner && q.status==Outcome::ready)*owner=q.owner;
        return q.status;
    }
    bool answer(uint64_t id,Outcome o,uint64_t now){
        std::lock_guard l(mu);
        if(q.serial!=id || q.status!=Outcome::starting || !q.valid(now))return false;
        if(o==Outcome::ready && (!q.owner.pid || !q.owner.created || q.paused))return false;
        q.status=o;pending=false;return true;
    }
    void end(uint64_t id,bool accept=false){
        std::lock_guard l(mu);
        if(id && q.serial==id){
            // Keep the disposition until the worker has released its lease.
            q.serial=0;q.status=accept ? Outcome::ready : Outcome::cancelled;
            pending=false;
        }
    }
};
inline LaunchBox launch;
// Cold start only. The dedicated browser may have a loaded song and no
// Windows session yet. Require its exact player bar, duration and Play button.
enum class Click { sent, unavailable, ambiguous, changed, declined };
enum class Open { started, alreadyOpen, unavailable, changed };
Open openInstalledPlayer(const std::function<bool()>& stillAllowed) noexcept;
Click startLoadedPlayer(Binding b,const std::function<bool()>& stillAllowed) noexcept;
}
