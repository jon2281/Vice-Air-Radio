// capture_rate.hpp  --  the rate a recording really arrives at (#118).
//
// The app recordings ask Windows for 48 kHz, but on some PCs the frames come at the app's own
// rate (Spotify and Apple Music play at 44.1 kHz). Taken as 48 kHz, that plays about 9% too fast
// and runs dry every few seconds. Count frames against the clock only over uninterrupted
// windows. A temporary delivery slowdown can look like a lower sample rate.
#pragma once

#include <cmath>
#include <cstdint>

namespace fm {

struct CaptureRate {
    unsigned rate = 48000;     // the rate the frames are taken as
    unsigned measured = 0;     // last window's measurement, rounded
    double window = 4.0;       // seconds per measurement

    // A packet of n frames arrived at now (seconds). Returns true when rate changed.
    bool add(uint32_t n, double now)
    {
        // A gap (the app paused, or the recording restarted) starts a new window. Frames that
        // arrive with the window's first packet were recorded before it started: not counted.
        if (!n || !std::isfinite(now)) { gap(); return false; }
        if (start_ < 0 || now < last_ || now - last_ > 0.25) {
            gap();
            start_ = last_ = now;
            return false;
        }
        last_ = now;
        if (!frames_) packet_size_ = n;
        else if (packet_size_ != n) packet_size_ = 0;
        frames_ += n;
        if (now - start_ < window) return false;
        const double r = (double)frames_ / (now - start_);
        start_ = now;
        frames_ = 0;
        measured = (unsigned)std::lround(r);
        const unsigned snap = nearest(r);
        if (!snap || snap == rate) { clear_candidate(); return false; }
        if (snap != candidate_) {
            clear_candidate();
            candidate_ = snap;
        }
        // Two windows suffice for typical 10 ms packets (441 frames at 44.1 kHz).
        // If the packet size doesn't corroborate a slowdown, e.g. 480 frames still
        // arriving, require a third window. Other packet sizes remain supported.
        if (snap < rate && packet_size_ * 100u != snap) required_ = 3;
        if (++agree_ < required_) return false;
        rate = snap;
        clear_candidate();
        return true;
    }
    void gap()
    {
        start_ = -1;
        frames_ = 0;
        clear_candidate();
    }

    // Allow up to 40 ms of timing error in a four-second window.
    static unsigned nearest(double r)
    {
        static const unsigned k[] = {22050, 24000, 32000, 44100, 48000, 88200, 96000, 176400, 192000};
        for (unsigned s : k)
            if (std::fabs(r - s) <= s * 0.01) return s;
        return 0;
    }

private:
    void clear_candidate() { candidate_ = 0; agree_ = 0; required_ = 2; }
    double start_ = -1, last_ = 0;
    uint64_t frames_ = 0;
    uint32_t packet_size_ = 0;
    unsigned candidate_ = 0;
    int agree_ = 0, required_ = 2;
};

} // namespace fm
