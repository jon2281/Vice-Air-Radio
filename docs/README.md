[← Vice Air Radio](../README.md) · [Download for Windows](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.4/Vice-Air-Radio-5.4-Windows-x64.zip) · [Installation help](../setup/README.md)

# Using Vice Air

Install the full Windows ZIP once. The phone player and After Hours are included. The screenshots below show the earlier phone layout with sample metadata.

## Choose a source

| Source | Before you start |
| --- | --- |
| Spotify | Open Spotify desktop, start a song, pause it and leave the app open. |
| YouTube Music | With Google Chrome installed, open `plugins\gta6-custom-radio\dj-r4\RadioWeb.exe`. Use the dedicated Chrome window to sign in and queue a track. Pause the track and leave the window open. |
| Local files | Place supported music files in `plugins\gta6-custom-radio\music` and select local playback. |

In **Pause → Custom Radio**, choose the matching **Music player** for a streaming source. Start with **Wheel** mode, **Use game audio** on and **Multiple stations** off. Restart if prompted. Tune to **Custom** in a car. Allow a few seconds for the player to report a title.

## Using the radio wheel

Hold **D-pad Left** on Custom. Tap **X / Square** for next or hold for about **0.8 seconds** for previous. Release the button before closing the wheel.

For a parked car, **Follow car radio power** follows the engine's radio behavior. For a timed fade, turn that off and enable **Keep music near parked car**. Try **25 m / 60 s**.

With YouTube Music in game-audio mode, the first few seconds can be quiet while the vehicle radio powers up. The game radio fades in over 350 ms. If the car takes longer than five seconds, a very quiet backup speaker fades in. Your normal volume stays in place. On exit, the sound follows the car and changes with distance and direction. Return and the car radio picks up the same stream.

The optional **Quit Game** row belongs to VISE Menu. On a compatible VISE 1.1.0 setup, enable **Pause Menu → Quit Game** in VISE Menu if another plugin is not already providing an exit row. Save first. Select the row twice within five seconds to confirm. The radio installer leaves VISE settings alone.

During detected cutscenes, Vice Air pauses Custom and extra stations and stops the DJ. An interrupted DJ line is discarded. Music can resume after a short delay unless you paused it yourself or another condition is holding playback. Ordinary mission driving can still have music. [How cutscene pause works](../R5.2.md#what-you-should-hear)

## Open the phone

Select the **Vice Air** record icon on the in-game phone. Release the selection button before using playback controls.

## 1 · Play a song

| Sunset | White | Player controls |
| :---: | :---: | :---: |
| [![Sunset player with a filled local heart](local.png)](local.png) | [![Light player with transport controls](xbox.png)](xbox.png) | [![Choose the music player and playback settings](menu.png)](menu.png) |

Press **Down** on Now Playing to change themes. Press **Up** for Controls. Use Up and Down to move, A to choose and B to return. On foot, press Play to try portable audio. In a car, select **Custom** with radio power on.

| Now Playing | Xbox | PlayStation | Keyboard |
| --- | --- | --- | --- |
| Play or pause | A | Cross | K or Enter |
| Previous / next | LB / RB | L1 / R1 | J / L |
| Switch player | X | Square | I |
| Controls | D-pad Up | D-pad Up | Up or M |
| Theme | D-pad Down | D-pad Down | Down or T |
| Save or unsave on this PC | D-pad Right | D-pad Right | Right or H |
| Back | B | Circle | Backspace or R |

**Switching players** works best after both players have played a song. The header shows which service is selected. If you see *Use player* beside Shuffle, set it in the music app. Vice Air only shows On or Off when it can read and change that player’s setting. Repeat uses your Custom Radio repeat count. [See the light Controls screen](menu-white.png).

## 2 · Save, search and make a mix

| Save the current song | Find it later | Type with the controller |
| :---: | :---: | :---: |
| [![Heart and Saved on PC label](local.png)](local.png) | [![Saved songs listed with their players and artists](saved.png)](saved.png) | [![Search by song or artist on a six-column keyboard](search.png)](search.png) |

1. **Save.** While a title is visible on Now Playing, press D-pad Right. A pink heart means the song is saved on this PC. Pressing Right again there unsaves it.
2. **Browse.** Open **Controls → Saved on PC**. Move with Up and Down. LB and RB cycle through favorites and three separate mixes.
3. **Search.** Press Y or Triangle. Move on the grid with the D-pad, enter a character with A or Cross and erase with X or Square. Press Y or Triangle again to show results. B cancels the edit. On keyboard use U to open or finish, the arrows to move, K to type and I to erase. Search checks song and artist names in the current list.
4. **Build a mix.** In Saved on PC, highlight a song. Press Left to choose Mix 1, 2 or 3, then X or Square to add it. Use LB or RB to see that mix. Inside a list, Right asks before removing an entry. A confirms and B cancels. Removing from one list leaves the others alone.
5. **Replay.** A Replay prompt appears only when the selected player already has a matching track loaded. Some players reject seeking. Vice Air compares the service, title and artist, so two recordings with identical metadata may match.

**Want a different song?** Choose **Controls → Export playlists**. This updates `plugins\gta6-custom-radio\Vice Air Playlists.html` without leaving the game. Open that page later and select a song’s Spotify or YouTube Music search link. Choose the right recording in the player. Export again after edits to update the page.

These lists contain bookmarks only. They don’t save audio, sync account Likes, search streaming catalogs inside the game or automatically play a whole mix. The local lists and HTML export contain your listening choices. Keep them private.

[What we are working on for favorites, playlist playback and shuffle](ROADMAP.md#favorites-playlists-and-shuffle)

## Optional audio

### DJ Nina and Vice Air Studio

Leave **DJ Nina** checked in Setup. Her 28 guest lines work with the two included Studio hosts or an existing Fennec pack. [Listen and choose what plays](dj-nina.md) · [Optional creation tools](../Studio/README.md)

### After Hours

Choose **Playback → DJ & news** to select Studio Male or Studio Female, change the spacing and toggle local news. Both voices share a rotation history. After Hours includes adult humor and fictional sponsors.

### Separate stations

With **Use game audio** on and **Wheel** selected, switch on **Stations → Multiple stations**, enable the shared Spotify / YouTube Music source and restart. **Custom** now plays your local music folder. Use **Vice Air Spotify** and **Vice Air Music** for the individual desktop players.

[**Download Vice Air News**](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5-preview1/Vice-Air-News-R5.zip) &nbsp; [![News ZIP downloads](https://raw.githubusercontent.com/jon2281/Vice-Air-Radio/download-counts/news.svg)](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5-preview1/Vice-Air-News-R5.zip)

For a separate station with 30 fictional bulletins, close the game and extract the pack. Copy the entire **Vice Air News** folder into `plugins\gta6-custom-radio\stations`. Leave its name unchanged so the DJ stays out of the reports.

### Fennec by MathGus

[**Download the original voice pack**](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.2-preview1/Vice-Air-Fennec-Original.zip) &nbsp; [![Fennec ZIP downloads](https://raw.githubusercontent.com/jon2281/Vice-Air-Radio/download-counts/fennec.svg)](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.2-preview1/Vice-Air-Fennec-Original.zip) · [MathGus Radio](https://mathgus.github.io/) · [Creator permission](https://github.com/kunaiss/GTA-6-Custom-Radio-Station/pull/80#issuecomment-7930044245)

Close the game and extract the ZIP. If already installed, keep your existing pack. Otherwise back up any previous **dj** folder outside the game, then copy **dj** into **plugins/gta6-custom-radio** beside **dj-r4**. Select **Playback → DJ & news → DJ voice → Fennec**. The 140 original recordings are ready to play. No conversion is needed.

## Quick fixes

| What you see or hear | Try this first |
| --- | --- |
| Setup stops | Extract the whole ZIP outside the runner. Enable VISE, close the game and choose the runner executable. For custom folders see [manual installation](../setup/README.md#manual-installation). |
| No track selected | Check the service in the header, start a song there, then try Play. Use the dedicated Chrome music window for YouTube Music. |
| Two songs at once | Pause the unused desktop player, check **Use game audio**, then tune the car to Custom. |
| No DJ between two songs | Check the spacing and wait for another track change away from dialogue or a call. |
| No heart | Wait for a title and confirm the radio data folder is writable. Avoid editing lists with the game running. |
| App disappears | Return to the phone home screen, release the button and reopen. Include the VISE version and any focus change in your report. |

[See the test checklist and planned fixes](ROADMAP.md) · [Report a problem](https://github.com/jon2281/Vice-Air-Radio/issues/new)
