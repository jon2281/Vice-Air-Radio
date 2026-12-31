// Named selection is queued until the same Custom engine resumes on the game tick.
// Station slots are append-only for the lifetime of the engine.
std::atomic<int> g_tune_source{-1};
static std::vector<fm::menu::SourceRow> custom_tuning(){
    std::vector<fm::menu::SourceRow> out;
    const int n=std::min(int(g_engine.station_count()),int(source_ids.size()));
    int selected=g_tune_source.load();
    if(selected<0 || g_engine.station_off(selected))selected=g_engine.station_index();
    for(int i=0;i<n;++i){
        if(g_engine.station_off(i) || g_moved_sources.count(i) || source_ids[i].empty())continue;
        const bool app=i==g_spotify_station;
        auto name=app?std::string(g_cfg.dj_youtube_web?"YouTube Music":"Spotify"):narrow(g_engine.station_name(i));
        if(name.empty())name="Source "+std::to_string(i+1);
        std::string help="Select this source for Custom when you resume. Your radio power and manual pause stay as set.";
        if(app)help+="\n\nUse Music player to change between Spotify and YouTube Music.";
        if(source_ids[i].starts_with("stream:"))
            help+="\n\nLive radio follows the broadcast. Song skipping and song rewind are unavailable.";
        out.push_back({source_ids[i],std::move(name),std::move(help),i==selected});
    }
    return out;
}
static std::string queue_custom_tuning(const std::string& id){
    const int n=std::min(int(g_engine.station_count()),int(source_ids.size()));
    for(int i=0;i<n;++i)if(!id.empty() && source_ids[i]==id &&
                          !g_engine.station_off(i) && !g_moved_sources.count(i)){
        g_tune_source.store(i);
        return "Selected for Custom. Resume the game to listen.";
    }
    return "Source no longer available. Refresh the list.";
}
static std::string import_live_stations(bool saved){
    if(g_started_separate)return saved?"Station saved. Restart to add its own wheel tile.":
        "Multiple stations is on. Restart to load new tiles.";
    const auto path=std::filesystem::path(g_dir)/L"streams.txt";
    std::string text;
    if(!fm::menu::read_file(path,text))return "Could not read streams.txt.";
    unsigned count=0;
    for(const auto& item:viceair::stations::existing(text)){
        const auto key=source_key("stream:",item.url);
        if(std::find(source_ids.begin(),source_ids.end(),key)!=source_ids.end())continue;
        if(!can_add_nonlocal_source())return "No free source slots. Your list stays saved.";
        fm::Station st;
        st.name=widen(item.name);st.url=item.url;st.live_ffmpeg=true;
        if(!fm::yt_started())fm::yt_start(&logf,yt_config(),{},[](int,std::vector<fm::YtTrack>){});
        const int slot=g_engine.add_station(std::move(st));
        if(slot<0 || slot>=int(source_ids.size()))return "Station saved. Restart to refresh the list.";
        source_ids[slot]=key;
        if(g_sources_off.count(key))g_engine.set_station_off(slot,true);
        ++count;
    }
    logf("vice-sources: added %u live stations, selected source unchanged",count);
    if(!count)return saved?"Saved. Station already loaded.":"All saved stations are loaded.";
    return count==1?"Station added. Select it under Play on Custom.":"Stations added. Select one under Play on Custom.";
}
