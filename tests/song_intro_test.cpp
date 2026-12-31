#include "../src/song_intro.hpp"
#include <cassert>
#include <iostream>
#include <thread>
#include <chrono>
int main(){
    std::thread worker([]{
        using namespace fm::dj;
        std::vector<int16_t> samples;
        for(const auto* title:{L"",L" \t ",L"\r\ninvalid",L"hello\x202e",L"Unknown Title",L"https://evil.example",L"www.evil.com",
            L"evil.example",L"<speak>Hi</speak>",L"&#72;",L"X:\\path",L"hello@example.net",L"C:\\file.wav",L"\\\\server",
            L"Check 12345678",L"",L"????????",L"word word word word word word word word word word"}) {
            samples.assign(64,9);
            assert(!render_song(title,L"Sample Artist",samples) && samples.empty());
        }
        assert(!render_song(L"My Song",L"Unknown Artist",samples));
        assert(!render_song(L"My Song",std::wstring(80,L'z'),samples));
        assert(!render_song(std::wstring(L"X\0ML",4),L"Sample Artist",samples));
        assert(!render_song(std::wstring(1,wchar_t(0xd800)),L"Sample Artist",samples));
        std::wstring a=L"  Radio Guest - Topic",t=L"Radio Guest - Sea Breeze (Official Audio)";
        auto spoken=song_id::line(t,a);
        assert(t==L"Sea Breeze" && a==L"Radio Guest" && !spoken.empty());
        for(auto pair:{std::pair{L"Sea Breeze (Official Audio)",L"Radio Guest - Topic"},
                       std::pair{L"Runaway",L"The Other Side"},std::pair{L"Mañana",L"José and María"}}){
            auto start=std::chrono::steady_clock::now();
            const bool ok=render_song(pair.first,pair.second,samples);
            if(!ok){std::cerr<<"Speech generation failed\n";std::exit(2);}
            assert(samples.size()>=24000 && samples.size()<12*48000 && !samples.front() && !samples.back());
            int peak=0;
            for(auto s:samples)peak=(std::max)(peak,std::abs(int(s)));
            assert(peak>1000 && peak<=22938);
            std::cout<<"OK mono 48000 Hz "<<samples.size()/48000.<<"s peak "<<peak
                <<" render "<<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count()<<"ms\n";
        }
        assert(!render_song(L"New Song",L"www.example.com",samples) && samples.empty());
    });
    worker.join();
    std::cout<<"PASS song sanitization, plain text speech and offline output checks\n";
}
