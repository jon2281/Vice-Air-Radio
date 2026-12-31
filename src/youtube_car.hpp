#pragma once
#include <string_view>

namespace fm {
// SoundCloud, Plex and Subsonic also use the playlist queue. Classify only
// actual YouTube hosts once when a station is added, never on the audio tick.
constexpr bool youtube_car_link(std::string_view url) {
    const auto prefix=url.starts_with("https://") ? 8u : url.starts_with("http://") ? 7u : 0u;
    if (!prefix) return false;
    url.remove_prefix(prefix);
    const auto slash=url.find('/');
    if (slash==url.npos || slash+1==url.size()) return false;
    const auto host=url.substr(0,slash);
    const auto matches=[&](std::string_view name) {
        if (name.size()!=host.size()) return false;
        for (size_t i=0;i<host.size();++i) {
            const char c=host[i];
            if ((c>='A' && c<='Z' ? c+32 : c)!=name[i]) return false;
        }
        return true;
    };
    return matches("music.youtube.com") || matches("youtube.com") || matches("www.youtube.com") ||
           matches("m.youtube.com") || matches("youtu.be") || matches("www.youtu.be");
}
} // namespace fm
