#pragma once
#include <string>
#include <vector>
namespace fm::menu {
// User choices live outside radio.ini. No script text is passed to playback logs.
enum class NinaUse { off, once, rotate };
struct NinaDraft {
    std::string text;
    NinaUse use=NinaUse::off;
    bool rewind=true, ready=false, failed=false;
    std::string ticket; // Exact local selection, used to reject stale button presses.
    int slot=-1;
    bool queuedThisDrive=false;
};
struct NinaInbox {
    std::vector<NinaDraft> entries;
    std::string note;
    size_t fresh=0;  // Number shown from the Inbox, followed by earlier selections.
};
struct NinaChange {
    NinaUse use=NinaUse::off;
    bool rewind=true;
};
} // namespace fm::menu
