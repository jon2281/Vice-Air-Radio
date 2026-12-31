// Local manual QA only. No state change callbacks, voice launch or private text output.
// Use real linked Inbox data with the test INI isolated under a fresh directory.
static int check_live_drafts_read_only(const fs::path& scratch){
    using namespace fm::menu;
    namespace picks=vice_air_desk::drafts;
    REQUIRE(scratch.is_absolute() && fs::is_empty(scratch));
    const auto reg=vice_air_desk::registration();
    const auto real=vice_air_desk::Bridge{reg}.read();
    const auto expected=picks::browse(reg);
    REQUIRE(real.linked && expected.fresh>0 && !expected.entries.empty());
    const std::string data="mode=wheel\r\ngame_sound=1\r\ndj_enabled=1\r\ndj_voice=3\r\n";
    {std::ofstream f(scratch/"radio.ini",std::ios::binary);f<<data;REQUIRE(!!f);}
    g_dir=g_data_dir=scratch.wstring();
    g_cfg=parse_config(data);
    setup_radio_menu();
    auto a=g_menu.act;
    a.nina_pick={};a.nina_change={};a.save_batch={};
    NativePane p;
    p.open(a);p.tab(0);
    auto ix=[&](const std::string& id){
        const auto& items=p.items();
        return unsigned(std::find_if(items.begin(),items.end(),[&](const auto& x){return x.id==id;})-items.begin());
    };
    auto row=[&](const std::string& id){return p.items().at(ix(id));};
    auto enter=[&](const std::string& id,int value=1){
        auto i=ix(id);return i<p.items().size()&&p.apply(i,value,p.items().at(i).token)&&fm::pause_row::publish(p);
    };
    const auto roots=p.items().size(),count=expected.entries.size();
    REQUIRE(row("nina.latest").kind==NativeRow::choice && row("nina.latest").enabled==(count>1));
    REQUIRE(ix("nina.latest")==ix("nina.open")+1 && fm::pause_row::publish(p));
    unsigned shown=0;
    for(size_t i=0;i<count;++i){
        if(i)REQUIRE(enter("nina.latest",int(i)));
        const auto& d=expected.entries[i];
        auto r=row("nina.latest");
        auto prefix=(i<expected.fresh?"Latest drafts ":"Saved pick ")+std::to_string(i+1)+"/"+std::to_string(count)+"  ";
        REQUIRE(r.label.starts_with(prefix)&&r.label.size()<=38 && r.help.starts_with(d.text));
        REQUIRE(r.current==int(i) && p.items().size()==roots && !enter("nina.latest",int(i)));
        REQUIRE(row("nina.try").current==(d.use==NinaUse::once) && row("nina.keep").current==(d.use==NinaUse::rotate));
        REQUIRE(!row("nina.try").enabled && !row("nina.keep").enabled && !row("nina.rewind").enabled);
        ++shown;
    }
    for(size_t n=count;n>1;--n){
        REQUIRE(enter("nina.latest",int(n-2)) && row("nina.latest").help.starts_with(expected.entries[n-2].text));
        REQUIRE(row("nina.latest").flags&NativeRow::focus);
    }
    REQUIRE(enter("nina.open") && (row("nina.host").flags&NativeRow::focus));
    for(size_t i=0;i<count;++i){
        const auto& d=expected.entries[i];
        REQUIRE(row("nina.preview").help.starts_with(d.text));
        REQUIRE(row("nina.once").current==(d.use==NinaUse::once) && row("nina.rotate").current==(d.use==NinaUse::rotate));
        REQUIRE(!row("nina.once").enabled && !row("nina.rotate").enabled && enter("nina.preview"));
        ++shown;
    }
    REQUIRE(row("nina.preview").help.starts_with(expected.entries.front().text));
    REQUIRE(p.command(7,ix("nina.preview"),row("nina.preview").token));
    REQUIRE(row("nina.open").flags&NativeRow::focus);
    REQUIRE(row("nina.latest").help.starts_with(expected.entries.front().text));
    std::printf("PASS real linked Inbox, %zu recent, %zu total, %u previews, %zu roots, inline index %u, both directions, child and Back, no voice or pick callbacks\n",expected.fresh,count,shown,roots,ix("nina.latest"));
    p.close();
    return 0;
}
