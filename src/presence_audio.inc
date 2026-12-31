    const bool presenceSettings=native || g_menu.visible();
    fm::presence::sample(inv, ped, g_game_paused || presenceSettings, [&](fm::presence::Frame& report){
        // A stopped clock alone does not identify a menu. Report this even with radio off.
        report.menu=fm::presence::menu_state(g_game_paused,presenceSettings,
                                            g_game_paused && !presenceSettings && fm::pause_hud_visible());
        const bool extra=!portable && x_here() && g_cur_x>=0 && g_cur_x<int(g_extras.size()) &&
                        g_xeng[g_cur_x] && (g_x_live || (!active && presenceExtraRunning));
        if(!(extra || portable || (selected && in_vehicle) || outside || heard)) return;
        auto& engine=extra?*g_xeng[g_cur_x]:g_engine;
        const int feed=extra?g_cur_x+1:0, idx=engine.station_index();
        const int target=engine.media_target(idx);
        if(target==1 && vice_web_player())report.source=1;
        if(sceneHeld || g_game_paused || g_user_paused || (!focused && g_cfg.pause_unfocused)){report.playback=1;return;}
        if(idx<0)return;
        report.playback=2;
        fm::presence::label(report.station,extra?g_extras[g_cur_x].name:g_cfg.station_name);
        if((g_break_station==feed && (g_ad_hold || g_break!=BreakState::idle)) ||
           (on_car && host.busy()) || (extra && g_extras[g_cur_x].name=="Vice Air News") ||
           !(extra?presenceExtraRunning:active) || engine.volume()<=0)return;
        if(target) {
            if(target<1 || target>3 || !engine.media_requested(idx) || GetTickCount64()<phone_changing_until)return;
            if(target==1){
                const auto binding=fm::radio_web::bound.load();
                if(bool(binding.pid)!=vice_web_player() || (binding.pid && !fm::radio_web::valid(binding)))return;
                report.source=binding.pid?1:2;
            } else report.source=target==2?3:4;
            const auto player=fm::spotify_state();
            if(!player.found || player.target!=target)return;
            if(!player.playing){report.playback=1;return;}
            fm::presence::media_fields(report,player.artist,player.title);
        } else {
            if(engine.youtube_car_source(idx))report.source=5;
            const auto track=engine.now_playing();
            if(engine.station_index()!=idx || track.pos_s<=0)return;
            fm::presence::tagged_fields(report,track);
        }
    }, sceneHeld);
