// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from the R5.2 offline spotify_parked_output_test.cpp.
// All waveOut functions, timing and feed reads are replaced below.
// Compile without winmm.lib. No game, media player or audio device is used.
#include "game_audio.hpp"
#include "spatial_dsp.hpp"
#include "IgnitionLevel.hpp"
#include "parked_volume.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (false)
namespace mock {
constexpr int cabin_blocks = 16, exit_blocks = 16;
struct Device {
    int feed = 0;
    bool mono = false;
    bool opened = false, fail_open = false, bad_count = false;
    bool paused = false, fail_pause = false, fail_restart = false;
    int pauses = 0, restarts = 0;
    size_t primed = 0;
    int fail_prepare = 0, fail_write = 0, reset_failures = 0, close_failures = 0;
    int prepares = 0, unprepares = 0, writes = 0, resets = 0, closes = 0, reads = 0;
    size_t sourceFrames=0, completedFrames=0;
    size_t available = 480 * 100;
    ULONGLONG now = 0, finish_at = 0;
    std::vector<WAVEHDR*> queue;
    std::vector<int16_t> audio;
} d;

void complete(size_t count) {
    CHECK(count <= d.queue.size());
    while (count--) {
        d.completedFrames+=d.queue.front()->dwBufferLength/4;
        auto& flags = d.queue.front()->dwFlags;
        flags = (flags & ~WHDR_INQUEUE) | WHDR_DONE;
        d.queue.erase(d.queue.begin());
    }
}
ULONGLONG tick() { return d.now; }
void sleep_ms(DWORD ms) {
    d.now += ms;
    if (d.finish_at && d.now >= d.finish_at) complete(d.queue.size());
    CHECK(d.now < 2000);
}
MMRESULT open_dev(HWAVEOUT* out, UINT mapper, const WAVEFORMATEX* f, DWORD_PTR cb, DWORD_PTR user, DWORD flags) {
    CHECK(!d.opened && mapper == WAVE_MAPPER && !cb && !user && flags == CALLBACK_NULL);
    CHECK(f->nChannels == 2 && f->wBitsPerSample == 16 && f->nSamplesPerSec == 48000);
    CHECK(f->nBlockAlign == 4 && f->nAvgBytesPerSec == 192000 && f->wFormatTag == WAVE_FORMAT_PCM && !f->cbSize);
    if (d.fail_open) return MMSYSERR_NODRIVER;
    d.opened = true;
    *out = reinterpret_cast<HWAVEOUT>(&d);
    return MMSYSERR_NOERROR;
}
MMRESULT prepare(HWAVEOUT, WAVEHDR* h, UINT n) {
    CHECK(d.opened && h->lpData && n == sizeof(*h) && !h->dwFlags && h->dwBufferLength == 1920);
    if (++d.prepares == d.fail_prepare) return MMSYSERR_ERROR;
    h->dwFlags = WHDR_PREPARED;
    return MMSYSERR_NOERROR;
}
MMRESULT pause_dev(HWAVEOUT) {
    CHECK(d.opened && !d.paused && d.queue.empty());
    ++d.pauses;
    if (d.fail_pause) return MMSYSERR_NOTSUPPORTED;
    d.paused = true;
    return MMSYSERR_NOERROR;
}
MMRESULT restart(HWAVEOUT) {
    CHECK(d.opened && d.paused && !d.queue.empty());
    ++d.restarts;
    if (d.fail_restart) return MMSYSERR_ERROR;
    d.primed = d.queue.size();
    d.paused = false;
    return MMSYSERR_NOERROR;
}
MMRESULT write(HWAVEOUT, WAVEHDR* h, UINT n) {
    CHECK(d.opened && h->dwFlags == WHDR_PREPARED && n == sizeof(*h));
    CHECK(h->dwBufferLength && h->dwBufferLength <= 1920 && !(h->dwBufferLength % 4));
    CHECK(d.queue.size() < exit_blocks && std::find(d.queue.begin(), d.queue.end(), h) == d.queue.end());
    if (++d.writes == d.fail_write) return MMSYSERR_ERROR;
    const auto* p = reinterpret_cast<const int16_t*>(h->lpData);
    d.audio.insert(d.audio.end(), p, p + h->dwBufferLength/2);
    h->dwFlags |= WHDR_INQUEUE;
    d.queue.push_back(h);
    return MMSYSERR_NOERROR;
}
MMRESULT reset(HWAVEOUT) {
    ++d.resets;
    if (d.reset_failures > 0) { --d.reset_failures; return MMSYSERR_ERROR; }
    d.paused = false;
    complete(d.queue.size());
    return MMSYSERR_NOERROR;
}
MMRESULT unprepare(HWAVEOUT, WAVEHDR* h, UINT n) {
    CHECK(d.opened && n == sizeof(*h) && (h->dwFlags & WHDR_PREPARED));
    if (h->dwFlags & WHDR_INQUEUE) return WAVERR_STILLPLAYING;
    h->dwFlags &= ~WHDR_PREPARED;
    ++d.unprepares;
    return MMSYSERR_NOERROR;
}
MMRESULT close_dev(HWAVEOUT) {
    CHECK(d.opened && d.queue.empty());
    ++d.closes;
    if (d.close_failures > 0) { --d.close_failures; return MMSYSERR_ERROR; }
    d.paused = false;
    d.opened = false;
    return MMSYSERR_NOERROR;
}
} // namespace mock

namespace fm {
size_t game_feed_read_parked(int16_t* p, size_t n, int feed) {
    auto& d = mock::d;
    ++d.reads;
    CHECK(n == 480 && feed==d.feed);
    if (d.bad_count) return n+1;
    n = (std::min)(n, d.available);
    d.available -= n;
    d.sourceFrames+=n;
    for (size_t i = 0; i < n; ++i) {
        p[2*i] = 24000;
        p[2*i+1] = d.mono ? 24000 : -24000;
    }
    return n;
}
}

#define waveOutOpen mock::open_dev
#define waveOutPrepareHeader mock::prepare
#define waveOutPause mock::pause_dev
#define waveOutRestart mock::restart
#define waveOutWrite mock::write
#define waveOutReset mock::reset
#define waveOutUnprepareHeader mock::unprepare
#define waveOutClose mock::close_dev
#define GetTickCount64 mock::tick
#define Sleep mock::sleep_ms
#include "spotify_parked_output.hpp"
// Compile the original 60/80 ms implementation against the very same mocks.
#define SpotifyParkedOutput OriginalOutput
#include "reference/spotify_parked_output.hpp"
#undef SpotifyParkedOutput
#undef waveOutOpen
#undef waveOutPrepareHeader
#undef waveOutPause
#undef waveOutRestart
#undef waveOutWrite
#undef waveOutReset
#undef waveOutUnprepareHeader
#undef waveOutClose
#undef GetTickCount64
#undef Sleep

// Push an exact whole-block lead, then advance the playback clock while the
// worker is stalled. A partially played head block cannot be reused yet.
struct ReplayResult { int uncovered,drains; };
template<class Speaker>
static ReplayResult replay(bool parked,int capacity,int phase,int gap,bool starved) {
    using namespace mock;
    using Start=typename Speaker::Start;
    d={};
    d.now=100;
    Speaker out;
    CHECK(out.prepare() && out.open(parked ? Start::from_car : Start::fresh));
    CHECK(out.pump(.5f) && int(d.primed)==capacity && d.now==100);
    CHECK(d.writes==capacity && d.reads==capacity);
    CHECK(out.fade_ms()==(parked?80:160));
    d.now+=phase;
    CHECK(out.pump(.5f) && d.reads==capacity);
    d.now+=gap;
    int completed=(std::min)(capacity,(phase+gap)/10);
    complete(completed);
    const auto surviving=d.queue;
    const int dryMs=(std::max)(0,phase+gap-10*capacity);
    if(starved)d.available=0;
    CHECK(out.pump(.5f) && out.worst_gap_ms()==unsigned(gap));
    const unsigned drains=completed==capacity?1u:0u;
    CHECK(out.queue_drains()==drains && out.short_reads()==unsigned(starved));
    CHECK(d.queue.size()>=surviving.size() && std::equal(surviving.begin(),surviving.end(),d.queue.begin()));
    if(starved) {
        CHECK(d.queue.size()==surviving.size() && d.writes==capacity);
        d.available=480*capacity;
        CHECK(out.pump(.5f) && out.queue_drains()==drains && out.short_reads()==1);
    }
    CHECK(d.queue.size()==size_t(capacity) && d.writes==capacity+completed);
    CHECK(d.pauses==1+int(drains) && d.restarts==d.pauses);
    CHECK(d.sourceFrames==size_t(d.writes)*480 && d.sourceFrames==d.audio.size()/2);
    // A controlled handoff finishes its tail with no forced reset or discarded frames.
    d.finish_at=d.now+capacity*10;
    out.close(true);
    CHECK(d.now==d.finish_at && !d.opened && !d.resets && d.queue.empty());
    CHECK(d.sourceFrames==d.completedFrames);
    return {dryMs,int(out.queue_drains())};
}

static void replayGaps() {
    using namespace mock;
    int lostBefore=0,lostAfter=0,drainsBefore=0,drainsAfter=0;
    for(bool parked : {false,true}) {
        for(int gap : {47,78,125,141}) {
            int peakBefore=0,peakAfter=0,countBefore=0,countAfter=0;
            for(int phase=0;phase<10;++phase) {
                const auto before=replay<fm::OriginalOutput>(parked,parked?8:6,phase,gap,false);
                const auto after=replay<fm::SpotifyParkedOutput>(parked,16,phase,gap,false);
                CHECK(after.uncovered==0 && before.uncovered==(std::max)(0,phase+gap-(parked?80:60)));
                CHECK(replay<fm::SpotifyParkedOutput>(parked,16,phase,gap,true).drains==0);
                countBefore+=before.drains;
                countAfter+=after.drains;
                peakBefore=(std::max)(peakBefore,before.uncovered);
                peakAfter=(std::max)(peakAfter,after.uncovered);
                lostBefore+=before.uncovered;lostAfter+=after.uncovered;
            }
            drainsBefore+=countBefore;drainsAfter+=countAfter;
            std::printf("REPLAY %s gap %d ms, drains across 10 phases %d -> %d, worst uncovered ms %d -> %d\n",
                parked?"parked":"ignition",gap,countBefore,countAfter,peakBefore,peakAfter);
        }
    }
    CHECK(drainsBefore==58 && !drainsAfter && lostBefore>0 && !lostAfter);
    std::printf("PASS 80 full-feed trials per version, drains %d -> %d, uncovered ms %d -> %d, 80 temporary starvation and refill trials\n",
        drainsBefore,drainsAfter,lostBefore,lostAfter);
    for(bool parked : {false,true}){
        using Start=fm::SpotifyParkedOutput::Start;
        fm::SpotifyParkedOutput out;
        for(int i=0;i<12;++i){
            d={};d.now=100;
            CHECK(out.prepare() && out.open(parked?Start::from_car:Start::fresh));
            CHECK(out.pump(.4f) && !out.queue_drains() && !out.short_reads() && !out.worst_gap_ms());
            d.now+=i;
            if(i>=10)complete(1);
            out.close(false);
            CHECK(d.now==100u+i && d.resets==1 && !d.opened && d.queue.empty());
            CHECK(!out.active() && !out.prepared() && !out.pump(.4f));
        }
    }
    std::puts("PASS 24 immediate pause/stop cycles, no drain wait or stale queue");
}

// Render the same parked-car trajectory twice. Test 2's output and level
// sources are unchanged; the second run also exercises the new startup state.
static std::vector<int16_t> walk(bool guarded) {
    using namespace mock;
    d={};d.now=10;d.mono=true;d.available=480*650;
    fm::IgnitionLevel level;
    fm::SpotifySpeakerLevel smooth;
    fm::SpotifyParkedOutput out;
    CHECK(out.prepare() && out.open(fm::SpotifyParkedOutput::Start::from_car));
    if(guarded){
        level.begin(true,0);
        level.handoff(1);  // Even exiting in the middle of the fade must cancel it.
        level.clear();
    }
    fm::SpatialParams p{};
    p.active=true;p.point=1.f;p.device=.4f;
    for(int i=0;i<600;++i){
        if(i)complete(1);
        d.now+=10;
        const float distance=std::abs(300-i)/300.f;
        p.pan=1.f-float(i)/300.f;
        p.muffle=.52f+(1.f-distance)*.20f;
        const float target=(.13f+.53f*distance)*.5f*(i>=100 && i<180?.25f:1.f);
        const float gain=smooth.follow(target,d.now);
        CHECK(!guarded || (level.speaker(gain,d.now)==gain && level.powered(gain,d.now)==gain));
        CHECK(out.pump(guarded?level.speaker(gain,d.now):gain,0,p));
    }
    CHECK(!out.queue_drains() && !out.short_reads());
    out.close();
    return d.audio;
}

static void ignitionLevels() {
    using namespace mock;
    for(unsigned duration : {3000u,4000u,6000u,7000u,19000u}) {
        d={};d.available=480*(duration/10+65);
        fm::SpotifyParkedOutput out;
        fm::IgnitionLevel level;
        level.begin(true,0);
        CHECK(out.prepare() && out.open(fm::SpotifyParkedOutput::Start::fresh));
        for(unsigned ms=0;ms<=duration;ms+=10){
            if(ms)complete(1);
            d.now=ms;
            CHECK(out.pump(level.speaker(.50f,ms)));
            if(ms<=5000)CHECK(d.audio.back()==0);
        }
        CHECK(!out.queue_drains() && !out.short_reads());
        CHECK(d.sourceFrames==(duration/10+16)*480);
        for(size_t i=0;i<d.audio.size();++i) {
            if(i<(500+16)*480*2)CHECK(d.audio[i]==0);
            CHECK(std::abs(int(d.audio[i]))<=960); // .50 * .08 * 24000
        }
        if(duration>=fm::IgnitionLevel::wait_ms+fm::IgnitionLevel::fallback_ms)
            CHECK(d.audio.back()==-960);
        else if(duration<=fm::IgnitionLevel::wait_ms)CHECK(d.audio.back()==0);
        else CHECK(d.audio.back()<0 && d.audio.back()>-960);
        out.close();
        level.handoff(duration);
        float prev=0;
        for(unsigned t=0;t<=400;++t){
            float a=level.powered(1.f,duration+t);
            CHECK(a>=prev && a<=1.f);
            if(!t)CHECK(a==0.f);
            if(t==175)CHECK(a==.5f);
            if(t>=350)CHECK(a==1.f);
            CHECK(level.powered(.25f,duration+t)==.25f*a);
            CHECK(level.powered(0.f,duration+t)==0.f);
            prev=a;
        }
    }
    fm::IgnitionLevel level;
    level.begin(false,15);
    CHECK(level.speaker(.8f,35)==.8f);
    level.handoff(45);
    CHECK(level.powered(.6f,46)==.6f);
    level.begin(true,1200);
    CHECK(level.speaker(1.f,1195)==0.f);
    level.clear();
    CHECK(level.speaker(.7f,1300)==.7f && level.powered(.4f,1400)==.4f);
    const auto a=walk(false),b=walk(true);
    CHECK(a==b && a.size()==615*480*2);
    CHECK(std::any_of(a.begin(),a.end(),[](int16_t x){return x!=0;}));
    std::printf("PASS silent 3s/4s ignition, 6s/7s/19s bounded fallback, 350ms fade, ducking and early exit. %zu parked stereo frames identical.\n",a.size()/2);
}

int main() {
    using namespace mock;
    ignitionLevels();
    replayGaps();
    d={};
    fm::SpotifyParkedOutput out;
    CHECK(!out.prepared() && !out.active() && !out.pump(.5f));
    CHECK(out.prepare() && out.prepared() && !out.active() && d.prepares==exit_blocks);
    d.now = 600000;
    CHECK(out.prepare() && !out.pump(1.f) && d.opened && d.prepares==exit_blocks && !d.reads && !d.writes);
    d.available = 0;
    CHECK(out.open() && out.active() && out.prepared() && d.prepares==exit_blocks && !d.reads && !d.writes);
    d.now += 499;
    CHECK(out.pump(.5f) && out.prepare() && out.active() && out.open() && !d.writes);
    ++d.now;
    CHECK(!out.pump(.5f) && !out.active() && !out.prepared() && !d.opened && d.unprepares==exit_blocks);
    CHECK(!d.pauses && !d.restarts);
    d = {};
    CHECK(out.prepare());
    out.close(true);
    CHECK(!d.opened && !d.reads && !d.writes && !d.resets && d.unprepares==exit_blocks && !d.now);
    d = {};
    {
        fm::SpotifyParkedOutput standby;
        CHECK(standby.prepare() && !standby.active());
    }
    CHECK(!d.opened && d.unprepares==exit_blocks && !d.writes && !d.reads && !d.resets);
    std::puts("PASS 10 minute standby, no reads or writes, activation-only watchdog, close and destructor");

    // A warm takeover should reach the quiet door target in eight blocks.
    // Do not allow this path on cold starts or ignition, even after standby.
    using Start = fm::SpotifyParkedOutput::Start;
    d = {};
    CHECK(out.open(Start::from_car) && out.fade_ms() == 160);
    CHECK(!out.submitted() && !out.queue_drains());
    out.close();
    d = {};
    CHECK(out.prepare() && out.open(Start::from_car) && out.fade_ms() == 80);
    CHECK(out.open() && out.fade_ms() == 80 && !out.submitted());
    d.feed=2;
    auto parked=[&]{return out.pump(.455f,d.feed,fm::SpatialParams{});};
    CHECK(parked() && out.submitted() && d.audio.size()==exit_blocks*480*2);
    CHECK(d.queue.size()==exit_blocks && d.pauses==1 && d.restarts==1 && d.primed==exit_blocks && !d.paused);
    CHECK(d.audio.front()==0 && d.audio.back()==-10920);
    for(size_t i=0; i<exit_blocks*480; ++i) {
        const float x=(std::min)(1.f,float(i)/float(80*48-1));
        const auto v=d.audio[i*2];
        CHECK(v >= 0 && v <= 10920 && v == -d.audio[i*2+1]);
        CHECK(!i || v >= d.audio[i*2-2]);
        CHECK(std::abs(v - 10920.f*x*x*(3.f-2.f*x)) < 1.f);
    }
    CHECK(parked() && !out.queue_drains() && d.reads==exit_blocks);
    // Five buffers complete in 55 ms. The sixth is still playing. Only
    // those five returned slots may be reused, with no new pause or attack.
    d.now+=55;
    complete(5);
    auto *current=d.queue.front();
    CHECK(parked() && d.audio.back()==-10920 && !out.queue_drains());
    CHECK(d.queue.size()==exit_blocks && d.queue.front()==current && d.reads==exit_blocks+5);
    CHECK(d.pauses==1 && d.restarts==1);
    complete(exit_blocks);
    d.available=0;
    CHECK(parked() && parked() && out.queue_drains()==1 && d.pauses==1);
    d.available=exit_blocks*480;
    CHECK(parked() && out.queue_drains()==1 && d.audio.back()==-10920);
    CHECK(d.queue.size()==exit_blocks && d.pauses==2 && d.restarts==2 && d.primed==exit_blocks && !d.paused);
    complete(exit_blocks);
    CHECK(parked() && parked() && out.queue_drains()==2 && d.queue.empty());
    d.available=exit_blocks*480;
    CHECK(parked() && d.primed==exit_blocks && d.pauses==3 && d.restarts==3);
    out.close();
    CHECK(!d.opened && !out.active() && d.queue.empty() && d.resets==1 && out.queue_drains()==2);
    CHECK(out.prepare() && out.open() && out.fade_ms()==160 && !out.queue_drains());
    out.close();
    std::puts("PASS primed 16 x 10 ms warm exit, 80 ms smooth attack at .455, 55 ms gap, two dry/refill cycles, clean close and reset");

    // Supply identical channels so only the spatial DSP can create a stereo
    // difference. Reversing pan should invert the balance without a hard step.
    d = {};
    d.mono = true;
    fm::SpatialParams position{};
    position.active=true;
    position.point=1.f;
    position.pan=1.f;
    position.muffle=.4f;
    position.device=.4f;
    CHECK(out.prepare() && out.open(Start::from_car));
    auto move=[&]{return out.pump(.50f,0,position);};
    auto balance=[&]{return int(d.audio.back())-int(d.audio[d.audio.size()-2]);};
    CHECK(move() && !d.audio.front() && d.queue.size()==exit_blocks);
    CHECK(balance()>1000);
    position.pan=-1.f;
    for (int i=0;i<28;++i) {complete(1); d.now+=10; CHECK(move());}
    CHECK(balance()<-1000);
    position.active=false;
    for (int i=0;i<34;++i) {complete(1); d.now+=10; CHECK(move());}
    CHECK(!balance() && d.audio.back()==12000 && !out.queue_drains());
    for (auto value:d.audio) CHECK(std::abs(int(value))<=12000);
    CHECK(d.pauses==1 && d.restarts==1);
    out.close();
    CHECK(!d.opened && d.queue.empty());
    std::puts("PASS active spatial processing, right-to-left balance, dry return and peak bound");

    d = {};
    CHECK(out.prepare());
    CHECK(out.open() && out.active() && out.open() && d.prepares == exit_blocks);
    CHECK(out.pump(.75f) && d.queue.size() == cabin_blocks && d.reads == cabin_blocks);
    CHECK(d.pauses == 1 && d.restarts == 1 && d.primed == cabin_blocks && !d.paused);
    CHECK(out.pump(.1f) && d.reads == cabin_blocks); // do not advance the cursor while full
    for(int i=cabin_blocks+1;i<=16;++i) {
        complete(1);
        CHECK(out.pump(.75f) && d.writes == i);
    }
    CHECK(d.audio.size() == 15360 && !d.audio.front() && d.audio.back() == -18000);
    for (size_t i = 0; i < 7680; ++i) {
        const float x = float(i)/7679.f;
        const auto v = d.audio[2*i];
        CHECK(std::abs(v - 18000.f*x*x*(3.f - 2.f*x)) < 1.f);
        CHECK(v == -d.audio[2*i+1] && (!i || v >= d.audio[2*i-2]));
    }
    for (float target : {.25f, .15f, .20f, 2.f, -1.f, 1.f, std::numeric_limits<float>::quiet_NaN()}) {
        const int initial = -d.audio.back();
        const auto offset = d.audio.size();
        complete(1);
        CHECK(out.pump(target));
        const int goal = std::isfinite(target) ? int(std::lround(std::clamp(target,0.f,1.f)*24000)) : 0;
        CHECK(d.audio.back() == -goal && d.audio[offset] == initial);
        for (size_t i = offset+2; i < d.audio.size(); i += 2) {
            CHECK(d.audio[i] == -d.audio[i+1]);
            CHECK(initial <= goal ? d.audio[i] >= d.audio[i-2] : d.audio[i] <= d.audio[i-2]);
        }
    }
    d.finish_at = 33;
    out.close(true);
    CHECK(d.now == 33 && !d.resets && !d.opened && d.unprepares == exit_blocks && !out.active());
    out.close();
    CHECK(d.closes == 1);
    std::puts("PASS 48 kHz stereo, 16 x 10 ms cabin queue, bounded read ahead, 160 ms attack, bounded per-block envelope, drain");

    d = {};
    CHECK(out.open() && out.pump(.5f));
    // A 50 ms worker gap leaves eleven blocks of audio. Refill only the five
    // returned headers, without pausing the block still playing.
    d.now += 50;
    complete(5);
    CHECK(out.pump(.5f) && !out.queue_drains() && d.queue.size() == cabin_blocks);
    CHECK(d.reads == cabin_blocks + 5 && d.pauses == 1 && d.restarts == 1);
    complete(cabin_blocks);
    d.available = 0;
    CHECK(out.pump(.5f) && out.pump(.5f) && out.queue_drains() == 1 && d.pauses == 1);
    d.available = 480 * cabin_blocks;
    CHECK(out.pump(.5f) && out.queue_drains() == 1 && d.pauses == 2 && d.restarts == 2);
    CHECK(d.primed == cabin_blocks && !d.paused && d.audio.back() == -12000);
    out.close();
    d = {};
    d.fail_pause = true;
    CHECK(out.open() && out.pump(1.f) && d.pauses == 1 && !d.restarts && d.queue.size() == cabin_blocks);
    out.close();
    d = {};
    d.fail_restart = true;
    CHECK(out.open() && !out.pump(1.f) && !out.active() && !d.opened && d.resets == 1);
    CHECK(d.unprepares == exit_blocks && !d.paused && d.queue.empty());
    std::puts("PASS 50 ms worker gap, empty queue recovery, unsupported pause and restart failure");

    d = {};
    d.available = 17;
    CHECK(out.open() && out.pump(1.f) && d.audio.size() == 34 && d.queue.front()->dwBufferLength == 68);
    CHECK(d.primed == 1 && d.restarts == 1 && !d.paused);
    CHECK(d.audio.front() == 0 && d.audio.back() > -10); // attack restarted
    complete(1);
    d.now = 490;
    CHECK(out.pump(1.f) && d.writes == 1);
    d.available = 480;
    CHECK(out.pump(1.f) && d.audio.size() == (17 + 480)*2);
    const float partial = 496.f / 7679.f;
    CHECK(std::abs(d.audio.back() + 24000.f*partial*partial*(3.f-2.f*partial)) < 1.f);
    complete(1);
    d.now += 499;
    CHECK(out.pump(.5f));
    ++d.now;
    CHECK(!out.pump(.5f) && !out.active() && !d.opened && d.unprepares == exit_blocks);
    d = {};
    CHECK(out.open() && out.pump(1.f));
    d.now = 500; // driver never returns the queued headers
    CHECK(!out.pump(1.f) && !d.opened && d.resets == 1 && d.reads == cabin_blocks);
    d = {};
    CHECK(out.open() && out.pump(1.f));
    out.close(true);
    CHECK(d.now == 180 && d.resets == 1 && !d.opened);
    std::puts("PASS short reads, starvation/recovery, stalled device and bounded drain");

    d = {};
    d.fail_open = true;
    CHECK(!out.prepare() && !out.prepared() && !out.active() && !d.opened && !d.closes);
    d = {};
    d.fail_prepare = 3;
    CHECK(!out.prepare() && !out.prepared() && !out.active() && !d.opened && d.unprepares == 2);
    CHECK(out.open() && out.active() && d.opened && d.prepares==3+exit_blocks);
    out.close();
    CHECK(!out.prepared() && !d.opened && d.unprepares==2+exit_blocks);
    d = {};
    d.fail_write = 3;
    CHECK(out.open() && !out.pump(.2f) && !out.prepared() && !d.opened && d.resets == 1 && d.unprepares == exit_blocks);
    d = {};
    d.bad_count = true;
    CHECK(out.open() && !out.pump(.2f) && !d.opened && !d.writes);
    d = {};
    d.reset_failures = 1;
    CHECK(out.open() && out.pump(.3f));
    out.close();
    CHECK(!d.opened && d.resets == 2 && d.unprepares == exit_blocks && !d.now);
    d = {};
    d.close_failures = 1;
    {
        fm::SpotifyParkedOutput scoped;
        CHECK(scoped.open() && scoped.pump(.75f));
    }
    CHECK(!d.opened && d.resets == 1 && d.closes == 2 && d.unprepares == exit_blocks && !d.now);
    std::puts("PASS open/prepare/write failures, reset and close retries, immediate RAII cleanup. No audio calls.");
}
