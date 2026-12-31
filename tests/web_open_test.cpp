// Exercise the actual file and launch gate with an inert callback. This test
// cannot open a browser or play any track. The optional argument is read-only.
#include "../src/web_player.cpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cassert>
using namespace fm::radio_web;
namespace fs=std::filesystem;
int wmain(int argc,wchar_t** argv){
    auto root=fs::temp_directory_path()/(L"Vice-Open-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    auto folder=root/L"RadioWeb",exe=folder/L"RadioWeb.exe";
    assert(fs::create_directory(root) && fs::create_directory(folder));
    assert(SetEnvironmentVariableW(L"LOCALAPPDATA",root.c_str()));
    int calls=0;
    auto dispatch=[&](const std::wstring& chosen,const std::wstring& cwd){
        assert(chosen==exe.wstring() && cwd==folder.wstring());
        const HANDLE f=CreateFileW(chosen.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        assert(f==INVALID_HANDLE_VALUE);
        ++calls;return true;
    };
    auto yes=[](){return true;};
    assert(openChecked([]{return false;},dispatch)==Open::changed);
    assert(openChecked(yes,dispatch)==Open::unavailable);
    {std::ofstream f(exe,std::ios::binary);f<<"fake";}
    assert(openChecked(yes,dispatch)==Open::unavailable);
    {std::ofstream f(exe,std::ios::binary);f<<std::string(4608,'x');}
    assert(openChecked(yes,dispatch)==Open::unavailable && !calls);
    if(argc==2){
        fs::copy_file(argv[1],exe,fs::copy_options::overwrite_existing);
        int polls=0;
        assert(openChecked([&]{return ++polls<2;},dispatch)==Open::changed && !calls);
        assert(openChecked(yes,dispatch)==Open::started && calls==1);
        assert(openChecked(yes,[](auto&,auto&){return false;})==Open::unavailable);
        {std::fstream f(exe,std::ios::binary|std::ios::in|std::ios::out);int c=f.get();f.seekp(0);f.put(char(c^1));}
        assert(openChecked(yes,dispatch)==Open::unavailable && calls==1);
        std::cout<<"PASS verified helper, replacement lock, cancellation, failed start, byte change (mock launch)\n";
        auto data=root/L"Copy with spaces"/L"gta6-custom-radio";
        auto dj=data/L"dj-r4",pack=dj/L"RadioWeb.exe";
        assert(fs::create_directories(dj));
        fs::copy_file(argv[1],pack);
        setRadioFolder(data.wstring());
        int fresh=0;
        auto portable=[&](const std::wstring& chosen,const std::wstring& cwd){
            assert(chosen==pack.wstring() && cwd==dj.wstring());
            auto out=CreateFileW(chosen.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
            assert(out==INVALID_HANDLE_VALUE && GetLastError()==ERROR_SHARING_VIOLATION);
            ++fresh;return true;
        };
        assert(openChecked(yes,portable)==Open::unavailable && !fresh);
        assert(fs::remove(exe));
        assert(openChecked(yes,portable)==Open::started && fresh==1);
        int ticks=0;
        assert(openChecked([&]{return ++ticks<2;},portable)==Open::changed && fresh==1);
        fs::copy_file(argv[1],exe);
        assert(openChecked(yes,dispatch)==Open::started && calls==2 && fresh==1);
        fs::remove(exe);
        setRadioFolder(L"..\\invalid");
        assert(openChecked(yes,portable)==Open::unavailable && fresh==1);
        setRadioFolder(L"\\\\some\\share\\radio");
        assert(openChecked(yes,portable)==Open::unavailable && fresh==1);
        setRadioFolder(data.wstring());
        {std::fstream f(pack,std::ios::binary|std::ios::in|std::ios::out);int c=f.get();f.seekp(0);f.put(char(c^1));}
        assert(openChecked(yes,portable)==Open::unavailable && fresh==1);
        setRadioFolder({});
        std::cout<<"PASS fresh radio folder, locked verified helper, existing copy priority, changed helper, cancellation and unavailable path (mock launch)\n";
    }
    fs::remove_all(root);
    std::cout<<"PASS missing, wrong size and wrong helper, no browser launched\n";
}
