#define NOMINMAX
#include "../src/radio_web.hpp"
#include <cassert>
#include <iostream>
int wmain(int argc,wchar_t** argv){
    using namespace fm::radio_web;
    assert(session(L"Chrome.music.youtube.com_/.MusicProfile.Default"));
    assert(!session(L"Chrome"));
    assert(!session(L"Chrome.music.youtube.com_/.Default"));
    assert(!session(L"Chrome.music.youtube.com_/.MusicProfile.Default.extra"));
    assert(!session(L"Chrome.music.youtube.com.evil_/.MusicProfile.Default"));
    assert(!session(L"MSEdge.music.youtube.com_/.MusicProfile.Default"));
    assert(!session(L"Spotify.exe"));
    assert(!valid({}));
    assert(!owns(GetCurrentProcessId()));
    bound=from_shortcut();
    assert(enabled() && valid(bound));
    assert(!valid({bound.pid,bound.created-1}));
    assert(owns(bound.pid));
    assert(!owns(GetCurrentProcessId()));
    assert(!owns(0));
    if (argc==2) {
        const DWORD audio=wcstoul(argv[1],nullptr,10);
        assert(audio!=bound.pid && owns(audio) && owns(audio));
        ++bound.created;
        assert(!owns(audio));
    }
    std::cout<<"PASS dedicated YouTube Music session, isolated browser process, stale PID rejection, audio child and cache checks\n";
}
