#pragma once
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <utility>

namespace fm {
struct MixerReading {
    std::uint64_t measured{}, duration{};
    std::uint32_t pid{};
    float volume{-1.f};
};

// One reader and one worker. No COM interfaces cross threads. Never hold
// the publication mutex during a scan, or wait for a scan in the audio loop.
class MixerProbe {
    std::mutex mu_;
    std::condition_variable wake_;
    std::thread thread_;
    std::uint64_t generation_=0, serial_=0;
    bool pending_=false, quitting_=false;
    MixerReading last_{};
public:
    ~MixerProbe(){stop();}
    template<class F> void start(F sample) {
        thread_=std::thread([this, sample=std::move(sample)]() mutable {
            std::unique_lock lock(mu_);
            for (;;) {
                wake_.wait(lock,[&]{return pending_ || quitting_;});
                if (quitting_) return;
                const auto id=generation_, seq=serial_;
                pending_=false;
                lock.unlock();
                MixerReading next{};
                try { next=sample(id); } catch (...) { next={}; }
                lock.lock();
                if(seq==serial_ && id==generation_ && !quitting_) last_=next;
            }
        });
    }
    void request(std::uint64_t id) {
        std::lock_guard lock(mu_);
        if(quitting_ || !id) return;
        if(id!=generation_) {++serial_; generation_=id; last_={};}
        pending_=true;
        wake_.notify_one();
    }
    bool read(std::uint64_t id,std::uint64_t now,MixerReading& out) {
        std::lock_guard lock(mu_);
        if(!id || quitting_ || id!=generation_ || !last_.measured ||
           now<last_.measured || now-last_.measured>500) return false;
        out=last_;
        return true;
    }
    void cancel() {
        std::lock_guard lock(mu_);
        ++serial_; generation_=0; pending_=false; last_={};
    }
    void stop() {
        {
            std::lock_guard lock(mu_);
            quitting_=true; pending_=false;
        }
        wake_.notify_one();
        if(thread_.joinable()) thread_.join();
    }
};
} // namespace fm
