// game_audio.cpp  --  see game_audio.hpp.
#include "game_audio.hpp"
#include "windows_dj.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <vector>

namespace fm {
namespace {

constexpr unsigned kRate = 48000;                  // the game's rate
constexpr size_t kRing = kRate * 8;                // 8 s of your music, stereo
constexpr uint64_t kLead = kRate * 35 / 100;       // a reader that fell far behind restarts this far behind the newest

LogFn g_log = nullptr;
std::atomic<bool> g_on{false};
std::atomic<float> g_feed_boost{1.0f};
// Limiter for music_boost: rides the volume instead of bending the wave. When a boosted peak would pass
// kCeiling the gain drops at once just enough, then comes back up over about a quarter second. Same gain on
// both channels, so the stereo picture stays put.
constexpr float kCeiling = 0.95f;
const float kLimRelease = 1.0f - std::exp(-1.0f / (0.25f * 48000.0f));

// Vice Air's presenter has one playhead. Other stations can keep filling while the
// player listens, but only the selected station may mix or measure this broadcast.
std::atomic<int> g_dj_feed{0};
std::mutex g_dj_mu;
constexpr uint64_t kTooOld = kRate * 4;
struct Parked {
    bool active = false;
    uint64_t cursor = 0;
    unsigned long long returning_ms = 0;
};

// One station's buffer.
struct Feed {
    std::mutex mu;
    std::vector<float> ring;         // kRing stereo frames, made at the first push
    uint64_t written = 0;            // frames written so far
    uint64_t flush_at = 0;           // frame where the newest song / skip starts
    unsigned in_rate = 0;
    double in_pos = 1.0;             // resampler read position in work
    std::vector<float> work = std::vector<float>(3 * 2, 0.0f);   // last 3 input frames, then the new ones (stereo)
    float lim_gain = 1.0f;           // under mu
    std::atomic<bool> reader_on{false};
    std::atomic<uint64_t> reader_cursor{0};
    std::atomic<unsigned long long> last_heard{0};
    // Keep the handoff on this ring. A concurrent station change must never
    // read, clear or duck a different station's audio.
    bool live = false, playlist = false, cabin_available = false;
    Parked parked;
    uint64_t hand_cursor = 0;
    unsigned long long hand_ms = 0;
    std::atomic<float> spotify_gain{1.0f};
    float last_gain = 1.0f;          // the live gain at the end of the last read (under mu)
};
Feed g_feeds[kFeeds];
Feed& feed_of(int f) { return g_feeds[(f >= 0 && f < kFeeds) ? f : 0]; }

} // namespace

bool game_audio_install(LogFn log)
{
    g_log = log;
    g_on = true;
    return true;
}

void game_audio_uninstall() { g_on = false; }

void game_feed_set_boost_db(float db) { g_feed_boost = std::pow(10.0f, std::clamp(db, -12.0f, 18.0f) / 20.0f); }

void game_feed_set_dj(int feed)
{
    if (feed < 0 || feed >= kFeeds) feed = -1;
    if (g_dj_feed.load() == feed) return;
    std::lock_guard<std::mutex> handover(g_dj_mu);
    if (g_dj_feed.exchange(feed) != feed) {
        dj::host.silence();
        dj::music_energy = 0.f;
    }
}

void game_feed_push(const int16_t* in, size_t frames, unsigned rate, float gain, int feed)
{
    if (!g_on.load() || !rate || !frames) return;
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> lk(F.mu);
    if (F.ring.empty()) F.ring.assign(kRing * 2, 0.0f);
    if (rate != F.in_rate) {
        F.in_rate = rate;
        F.in_pos = 1.0;
        F.work.assign(3 * 2, 0.0f);
    }
    const float k = gain / 32768.0f;
    const float boost = g_feed_boost.load();
    const size_t old = F.work.size() / 2;
    F.work.resize((old + frames) * 2);
    for (size_t i = 0; i < frames * 2; ++i) F.work[old * 2 + i] = in[i] * k;
    const size_t total = F.work.size() / 2;
    const double step = (double)rate / kRate;
    std::unique_lock<std::mutex> presenter(g_dj_mu, std::defer_lock);
    bool speaking = false;
    if (g_dj_feed.load() == feed && presenter.try_lock()) {
        if (g_dj_feed.load() == feed) {
            speaking = dj::host.begin_block();
            if (!speaking) {
                // No song history or PCM leaves the mixer. Measure ~1/32 of the samples.
                double squares = 0;
                for (size_t i = 0; i < frames; i += 32) {
                    const float x = in[2*i] / 32768.f;
                    squares += x * x;
                }
                const float rms = float(std::sqrt(squares / ((frames + 31) / 32)));
                const float old = dj::music_energy.load(std::memory_order_relaxed);
                dj::music_energy.store(old + (rms - old) * (std::min)(1.f, float(frames) / (rate * 6.f)),
                                       std::memory_order_relaxed);
            }
        }
        if (!speaking) presenter.unlock();
    }
    // Cubic (Catmull-Rom) resampling to 48 kHz.
    while (F.in_pos + 2.0 < (double)total) {
        const size_t i = (size_t)F.in_pos;
        const float t = (float)(F.in_pos - (double)i);
        const size_t w = (size_t)(F.written % kRing) * 2;
        float out[2];
        for (int c = 0; c < 2; ++c) {
            const float y0 = F.work[(i - 1) * 2 + c], y1 = F.work[i * 2 + c], y2 = F.work[(i + 1) * 2 + c],
                        y3 = F.work[(i + 2) * 2 + c];
            const float a = -0.5f * y0 + 1.5f * y1 - 1.5f * y2 + 0.5f * y3;
            const float b = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
            const float d = -0.5f * y0 + 0.5f * y2;
            out[c] = (((a * t + b) * t + d) * t + y1) * boost;
        }
        if (speaking) speaking = dj::host.mix(out, gain * boost);
        const float peak = (std::max)(std::fabs(out[0]), std::fabs(out[1]));
        const float want = peak > kCeiling ? kCeiling / peak : 1.0f;
        F.lim_gain = want < F.lim_gain ? want : F.lim_gain + (want - F.lim_gain) * kLimRelease;
        for (int c = 0; c < 2; ++c) F.ring[w + c] = std::clamp(out[c] * F.lim_gain, -1.0f, 1.0f);
        ++F.written;
        F.in_pos += step;
    }
    // Keep the last 3 input frames for the next call.
    const size_t keep_from = total - 3;
    F.work.erase(F.work.begin(), F.work.begin() + keep_from * 2);
    F.in_pos -= (double)keep_from;
}

void game_feed_flush(int feed)
{
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> lk(F.mu);
    F.flush_at = F.written;
    F.in_rate = 0;   // the next push starts afresh: no interpolation history from the song before
    F.parked = {};
    F.cabin_available = true;
    F.hand_cursor = F.hand_ms = 0;
    F.last_gain = F.spotify_gain.load();
}

uint64_t game_feed_reader_start(unsigned lead_frames, int feed)
{
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> rl(F.mu);
    const uint64_t back = F.written > lead_frames ? F.written - lead_frames : 0;
    return back < F.flush_at ? F.flush_at : back;
}

size_t game_feed_peek(uint64_t* cursor, int16_t* out, size_t max_frames, int feed)
{
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> rl(F.mu);
    if (F.parked.active) return 0;   // the parked car's output has the music now
    if (F.parked.returning_ms) {
        // Back from the parked output: Custom's voices go on where it got to (flush_at was set there).
        F.parked = {};
    }
    const uint64_t asked = *cursor;
    if (*cursor < F.flush_at) *cursor = F.flush_at;                          // a skip: straight to the new audio
    if (F.written > *cursor + kRing - kRate) *cursor = F.written - kLead;    // fell far behind: catch up
    if (*cursor > F.written) *cursor = F.written;
    size_t n = (size_t)(F.written - *cursor);
    if (n > max_frames) n = max_frames;
    // Spotify's live gain (dialogue, parked car), ramped over at most 5 ms from the last read's (not after a jump:
    // that is new audio anyway).
    const bool live = F.live || F.playlist;
    const float level = live ? F.spotify_gain.load() : 1.0f;
    const float from = live && *cursor == asked ? F.last_gain : level;
    const size_t ramp = (std::min)(n, (size_t)(kRate / 200));
    for (size_t i = 0; i < n; ++i) {
        const size_t k = (size_t)((*cursor + i) % kRing) * 2;
        const float a = (i + 1 < ramp && level != from) ? from + (level - from) * (float(i + 1) / ramp) : level;
        for (int c = 0; c < 2; ++c)
            out[i * 2 + c] = (int16_t)std::lround(std::clamp(F.ring[k + c] * a, -1.0f, 1.0f) * 32767.0f);
    }
    F.last_gain = level;
    if (live && n) {
        F.cabin_available = false;
        F.hand_cursor = *cursor + n;
        F.hand_ms = GetTickCount64();
    }
    return n;
}

void game_feed_set_reader(uint64_t cursor, bool on, int feed)
{
    Feed& F = feed_of(feed);
    F.reader_cursor = cursor;
    F.reader_on = on;
}

long long game_feed_reader_ahead(uint64_t cursor, int feed, FeedStatus* status)
{
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> rl(F.mu);
    if (status) *status = {F.live, F.parked.active, F.parked.returning_ms != 0};
    if (F.parked.active) return 0;   // nothing for Custom's voices while parked
    if (cursor < F.flush_at) cursor = F.flush_at;   // a skip: only the new audio counts
    return F.written > cursor ? (long long)(F.written - cursor) : 0;
}

uint64_t game_feed_written(int feed)
{
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> rl(F.mu);
    return F.written;
}

long long game_feed_depth(int feed)
{
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> rl(F.mu);
    // A paused car decoder cannot clock a playlist. Pace against the parked reader instead.
    if (F.playlist && F.parked.active && F.parked.cursor <= F.written)
        return (long long)(F.written - F.parked.cursor);
    if (!F.reader_on.load()) return -1;
    uint64_t from = F.reader_cursor.load();
    if (from < F.flush_at) from = F.flush_at;
    return F.written > from ? (long long)(F.written - from) : 0;
}

void game_audio_note_heard(int feed) { feed_of(feed).last_heard = GetTickCount64(); }

bool game_audio_custom_heard(unsigned ms, int feed)
{
    const unsigned long long t = feed_of(feed).last_heard.load();
    return t && GetTickCount64() - t < ms;
}

// ---- Spotify in cars (PR #124 by jon2281), ported to the native radio's buffer ----
void game_feed_set_spotify_gain(float gain, int feed)
{
    feed_of(feed).spotify_gain = std::isfinite(gain) ? std::clamp(gain, 0.0f, 1.0f) : 1.0f;
}

void game_feed_set_live(bool on, int feed)
{
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> lk(F.mu);
    if (F.live == on) return;
    F.live = on;
    F.parked = {};
    if (!on) F.cabin_available = false;
}

void game_feed_set_playlist_car(bool on, int feed)
{
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> lk(F.mu);
    F.playlist = on;
    if (!on) F.parked = {};
}

bool game_feed_begin_parked(unsigned* depth_ms, unsigned* cursor_age_ms, int feed)
{
    if (cursor_age_ms) *cursor_age_ms = 0;
    if (depth_ms) *depth_ms = 0;
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> lk(F.mu);
    if (!g_on.load() || (!F.live && !F.playlist) || F.parked.active) return false;
    // A fast second exit can come before Custom's voices read again after the last one.
    uint64_t at = F.parked.returning_ms ? F.parked.cursor : F.hand_cursor;
    const unsigned long long last = F.parked.returning_ms ? F.parked.returning_ms : F.hand_ms;
    const unsigned long long age = last ? GetTickCount64() - last : ~0ull;
    if (F.playlist) {
        // A paused playlist keeps its sample position. No decoder yet? Only use
        // samples from the current playlist, bounded by the most recent flush.
        if (F.written <= F.flush_at) return false;
        if (!last || at < F.flush_at || at > F.written || F.written - at > kTooOld)
            at = (std::max)(F.flush_at, F.written > kLead ? F.written - kLead : uint64_t(0));
        if (at == F.written) return false;
    } else if (!last || age > 1500 || at < F.flush_at || (!F.parked.returning_ms && at == F.flush_at) ||
               at >= F.written || F.written - at > kTooOld) return false;
    if (cursor_age_ms && last) *cursor_age_ms = unsigned(age);
    F.parked = {true, at, 0};
    F.cabin_available = false;
    if (depth_ms) *depth_ms = unsigned((F.written - at) * 1000 / kRate);
    return true;
}

bool game_feed_start_cabin(unsigned* depth_ms, int feed)
{
    constexpr unsigned lead_ms = 360;
    constexpr uint64_t lead = kRate * lead_ms / 1000;
    if (depth_ms) *depth_ms = 0;
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> lk(F.mu);
    // Only a real read by one of Custom's voices uses up the fresh start.
    if (!g_on.load() || !F.live || !F.cabin_available || F.parked.active || F.parked.returning_ms ||
        F.written - F.flush_at < lead)
        return false;
    F.parked = {true, F.written - lead, 0};
    F.cabin_available = false;
    if (depth_ms) *depth_ms = lead_ms;
    return true;
}

size_t game_feed_read_parked(int16_t* stereo, size_t frames, int feed)
{
    if (!stereo || !frames) return 0;
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> lk(F.mu);
    if (!F.parked.active || (!F.live && !F.playlist) || !g_on.load() || F.ring.empty()) return 0;
    uint64_t& at = F.parked.cursor;
    if (at < F.flush_at || at >= F.written || F.written - at > kTooOld) return 0;
    const size_t count = (std::min)(frames, size_t(F.written - at));
    for (size_t i = 0; i < count; ++i, ++at) {
        const size_t k = size_t(at % kRing) * 2;
        for (int c = 0; c < 2; ++c) stereo[2 * i + c] = int16_t(std::clamp(F.ring[k + c] * 32768.f, -32768.f, 32767.f));
    }
    return count;
}

void game_feed_end_parked(bool resume_native, int feed)
{
    Feed& F = feed_of(feed);
    std::lock_guard<std::mutex> lk(F.mu);
    if (!F.parked.active && !F.parked.returning_ms) return;
    if (resume_native && !F.parked.active) return;
    const uint64_t at = F.parked.cursor;
    if (resume_native && (F.live || F.playlist) && g_on.load() && at >= F.flush_at && at <= F.written && F.written - at <= kTooOld) {
        // A decoder can start exactly at the return cursor. In that case it
        // would ramp down from the *previous* stream's last gain for 5 ms,
        // even though ignition deliberately handed back a silent first block.
        if (F.live && F.spotify_gain.load()==0.f) F.last_gain=0.f;
        F.flush_at = at;   // Custom's voices go on from here (none was further: they got nothing while parked)
        F.parked = {false, at, GetTickCount64()};
    } else {
        F.flush_at = F.written;
        F.parked = {};
    }
}

} // namespace fm
