#include "vice_stations.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
int main(){
    using namespace viceair::stations;
    Item pick;
    assert(candidate("  Beach Drive = https://fm.example.test:8391/live.m3u8?quality=2  \r\n",pick).empty());
    assert(pick.name=="Beach Drive" && pick.host=="fm.example.test");
    const Item named=pick;
    assert(candidate("https://music.example.test/abc?station=x&quality=2",pick).empty());
    assert(pick.name=="music.example.test");
    assert(candidate("Café FM=http://jazz.example.test:80/live.aac",pick).empty());
    assert(candidate("Test=HTTPS://radio.example.test/play",pick).empty());
    for(auto v:{"","one\ntwo","BBC=http://test.test/\nOther=https://another.test/","not a link",
        "file:///x","https:///x","ssh://radio.test/t","http://music.youtube.com/watch?v=hi",
        "https://open.spotify.com/track/xxx","https://login:pass@foo.test/live","https://radio.test:0/live",
        "http://a.test:65536/x","https://radio.test/live#fragment","https://a.test/hello there",
        "x=\\script","test=https://a.test/\"","http radio=https://test.test/live","https://localhost/x",
        "#hide=https://foo.test/",";off=https://test.test/"})assert(!candidate(v,pick).empty());
    auto dir=std::filesystem::temp_directory_path()/(L"ViceAir-sources-test-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    assert(std::filesystem::create_directory(dir));
    std::filesystem::path file=dir/L"streams.txt",prev=dir/L"streams.txt.before-menu";
    const std::string original="\xef\xbb\xbf# private notes\r\n\r\n; disabled=https://old.example.test/\r\nBay FM=https://bay.example.test/a";
    {std::ofstream o(file,std::ios::binary);o<<original;}
    assert(existing(original).size()==1);
    assert(append(file,named).empty());
    std::string raw,old;
    assert(fm::menu::read_file(file,raw) && fm::menu::read_file(prev,old) && old==original);
    assert(raw==original+"\r\n"+named.name+"="+named.url+"\r\n" && existing(raw).size()==2);
    assert(!append(file,named).empty());
    assert(!append(file,{"bay fm","https://different.test/a",{}}).empty());
    assert(!append(file,{"Changed",named.url,{}}).empty());
    assert(!append(file,{"Injected","https://good.test/url\nOther=https://bad.test/",{}}).empty());
    std::string status;
    assert(!fm::menu::replace_file(file,old,"stale write",status));
    assert(fm::menu::read_file(file,old) && old==raw);
    assert(candidate("Second test=https://example.test/2",pick).empty());
    assert(append(file,pick).empty() && fm::menu::read_file(prev,old) && old==raw);
    assert(std::filesystem::remove(file) && std::filesystem::remove(prev) && std::filesystem::remove(dir));
    const auto* automatic=fm::menu::controls_preset("auto");
    assert(automatic);
    const auto& mappings=automatic->bindings;
    auto binding=[&](std::string key){for(auto& [k,v]:mappings)if(k==key)return v;return std::string();};
    assert(binding("key_next_source")=="." && binding("key_prev_source")==",");
    assert(binding("key_next_track")=="=" && binding("key_prev_track")=="-");
    assert(binding("pad_wheel_hold_next_source")=="START" && binding("pad_wheel_hold_prev_source")=="BACK");
    std::cout<<"PASS station validation, duplicate checks, preservation, backups, stale edit refusal and active Auto bindings\n";
}
