#pragma once
#include <cstdint>
namespace viceair {
// A session-local rotation of recording IDs. A repeat is eligible once three
// other recordings have aired, or twelve minutes have passed, whichever is first.
struct NewsRotation {
    struct Entry { uint32_t id=0; uint64_t at=0; } played[3]{};
    unsigned next=0;
    bool take(uint32_t id,uint64_t now) {
        if(!id)return false;
        for(const auto& entry:played)
            if(entry.id==id && now>=entry.at && now-entry.at<720000)return false;
        played[next]={id,now};
        next=(next+1)%3; return true;
    }
};
}
