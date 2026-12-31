// Song IDs for the local Windows preview. Invoke on the DJ loader, never a game
// tick or audio callback. The metadata stays in memory and never becomes XML.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <windows.h>
#include <sapi.h>
#include <wrl/client.h>
#pragma comment(lib,"sapi.lib")
#pragma comment(lib,"ole32.lib")

namespace fm::dj::song_id {
using Microsoft::WRL::ComPtr;

inline bool clean(std::wstring& s, bool artist) {
    if (s.empty() || s.size()>96) return false;
    std::wstring t;
    t.reserve(s.size());
    for (wchar_t ch:s) {
        // Only names and a small set of printable punctuation. No tags, paths,
        // line breaks, bidi overrides, control tokens or unpaired surrogates.
        WORD type=0;
        if (!GetStringTypeW(CT_CTYPE1,&ch,1,&type)) return false;
        if (type&C1_CNTRL) return false;
        if (ch==L' ' || ch==0xa0) {
            if(!t.empty() && t.back()!=L' ')t.push_back(L' ');
            continue;
        }
        if(ch==0x2019 || ch==0x2018) ch=L'\'';
        if(ch==0x2013 || ch==0x2014) ch=L'-';
        if(!(type&(C1_ALPHA|C1_DIGIT)) && std::wstring_view(L"'&.,-()[]!?+").find(ch)==std::wstring_view::npos)
            return false;
        t.push_back(ch);
    }
    if (!t.empty() && t.back()==L' ') t.pop_back();
    std::wstring key=t;
    for(auto& c:key) if(c>=L'A' && c<=L'Z') c+=32;
    for(auto stop:{L"http",L"www.",L"ftp.",L"dot com",L"dot net",L"subscribe",L"click here",L"download now",
                   L"follow me",L"call now",L"official website",L"playlist",L"full album",L"advertisement"})
        if(key.find(stop)!=std::wstring::npos)return false;
    for(auto suffix:{L" - topic",L" (official video)",L" (official music video)",L" [official video]",
                     L" (official audio)",L" [official audio]",L" (lyrics)",L" [lyrics]",L" (audio)"}) {
        if(key.ends_with(suffix)) {
            t.resize(t.size()-std::wstring_view(suffix).size());
            key.resize(t.size());
        }
    }
    if(t.empty() || t.size()>(artist?34u:46u))return false;
    for(auto reject:{L"unknown",L"unknown artist",L"unknown title",L"various artists",L"youtube music",
                     L"spotify",L"custom",L"youtube",L"untitled",L"music",L"null"})
        if(key==reject)return false;
    int words=1,digits=0,letters=0,punct=0,run=0;
    for(size_t i=0;i<t.size();++i) {
        const auto c=t[i];
        if(c==L' ') {++words; run=0; continue;}
        if(c==L'.' && i+1<t.size() && t[i+1]!=L' ')return false; // no domains
        WORD type=0;
        if (!GetStringTypeW(CT_CTYPE1,&c,1,&type))return false;
        if(type&C1_ALPHA)++letters;
        else if(type&C1_DIGIT)++digits;
        else ++punct;
        if(++run>22 || (i>=3 && t[i-1]==c && t[i-2]==c && t[i-3]==c)) return false;
    }
    if(words>(artist?6:9) || digits>4 || !letters || punct>5)return false;
    s.swap(t);
    return true;
}

inline std::wstring line(std::wstring& title, std::wstring& artist) {
    if (!clean(title,false) || !clean(artist,true) || title.size()+artist.size()>65 ||
        _wcsicmp(title.c_str(),artist.c_str())==0)return {};
    // Some media sessions put the artist in both fields.
    const auto n=artist.size();
    if(title.size()>n+3 && title.compare(n,3,L" - ")==0 && !_wcsnicmp(title.c_str(),artist.c_str(),n))
        title.erase(0,n+3);
    if(title.empty()) return {};
    switch ((title.size()+2*artist.size()+unsigned(title[0]))%3) {
        case 0: return L"Here's "+artist+L", with "+title+L".";
        case 1: return L"On the radio, "+title+L", by "+artist+L".";
        default: return L"You're listening to "+artist+L". This is "+title+L".";
    }
}

struct Apartment {
    HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    ~Apartment(){if(SUCCEEDED(hr)) CoUninitialize();}
};

inline bool local_voice(ISpVoice* speaker) {
    // Use only the built-in offline Microsoft desktop voices. Do not dispatch
    // to the user's default voice, which might rely on an online provider.
    for (auto id:{L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\Voices\\Tokens\\TTS_MS_EN-US_ZIRA_11.0",
                  L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\Voices\\Tokens\\TTS_MS_EN-US_DAVID_11.0"}) {
        ComPtr<ISpObjectToken> t;
        if (SUCCEEDED(CoCreateInstance(CLSID_SpObjectToken,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(t.GetAddressOf()))) &&
            SUCCEEDED(t->SetId(nullptr,id,FALSE)) && SUCCEEDED(speaker->SetVoice(t.Get()))) return true;
    }
    return false;
}

inline bool synthesize(const std::wstring& text,std::vector<int16_t>& out) {
    Apartment apartment;
    if (FAILED(apartment.hr))return false;
    ComPtr<IStream> memory;
    ComPtr<ISpStream> stream;
    ComPtr<ISpVoice> speaker;
    WAVEFORMATEX format{WAVE_FORMAT_PCM,1,48000,96000,2,16,0};
    if (FAILED(CreateStreamOnHGlobal(nullptr,TRUE,memory.GetAddressOf())) ||
        FAILED(CoCreateInstance(CLSID_SpStream,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(stream.GetAddressOf()))) ||
        FAILED(stream->SetBaseStream(memory.Get(),SPDFID_WaveFormatEx,&format)) ||
        FAILED(CoCreateInstance(CLSID_SpVoice,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(speaker.GetAddressOf()))) ||
        FAILED(speaker->SetOutput(stream.Get(),FALSE)) || !local_voice(speaker.Get()) ||
        FAILED(speaker->SetRate(1)) ||
        FAILED(speaker->Speak(text.c_str(),SPF_IS_NOT_XML|SPF_ASYNC,nullptr)))return false;
    if (speaker->WaitUntilDone(3000)!=S_OK) {
        speaker->Speak(nullptr,SPF_PURGEBEFORESPEAK|SPF_ASYNC,nullptr);
        return false;
    }
    STATSTG stat{};
    if (FAILED(memory->Stat(&stat,STATFLAG_NONAME)))return false;
    auto bytes=stat.cbSize.QuadPart;
    if (bytes<48000 || bytes>=12*96000 || bytes%2 || FAILED(memory->Seek({},STREAM_SEEK_SET,nullptr)))return false;
    std::vector<int16_t> samples(size_t(bytes/2));
    ULONG got=0;
    if (FAILED(memory->Read(samples.data(),ULONG(bytes),&got)) || got!=bytes)return false;
    // Same active-speech level, peak ceiling, and 5 ms edge ramp as DJ banks.
    double energy=0,peak=0;
    size_t voiced=0;
    for(auto v:samples) {
        const double x=std::abs(double(v)/32768.);
        peak=(std::max)(x,peak);
        if(x>.02){energy+=x*x; ++voiced;}
    }
    if(voiced<2400)return false;
    const double gain=(std::min)({.13/std::sqrt(energy/voiced),.70/peak,2.});
    for(size_t i=0;i<samples.size();++i) {
        const auto edge=(std::min)({i,samples.size()-1-i,size_t(240)});
        samples[i]=int16_t(std::lround(samples[i]*gain*double(edge)/240.));
    }
    out.swap(samples);
    return true;
}
} // namespace fm::dj::song_id

namespace fm::dj {
inline bool render_song(std::wstring title,std::wstring artist,std::vector<int16_t>& pcm) {
    pcm.clear();
    try {
        const auto text=song_id::line(title,artist);
        return !text.empty() && song_id::synthesize(text,pcm);
    } catch(...) {return false;}
}
} // namespace fm::dj
