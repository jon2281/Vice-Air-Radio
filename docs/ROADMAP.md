# Vice Air Radio · testing and next steps

[Install the radio](../README.md) · [Player guide](README.md) · [Report an issue](https://github.com/jon2281/Vice-Air-Radio/issues/new)

## R5.3 listening test

We tested YouTube Music in a vehicle on Vodka Continued 1.1.2 with VISE 1.1.0. Both the radio and VISE Menu loaded. The listener reported a smooth first start, natural fades while refueling and no obvious clipping or missing audio.

| Check | What we observed |
| --- | --- |
| First car entry | The temporary speaker buffered silently for about three seconds. The game radio then took over with a 350 ms fade. |
| Speech | Music dropped to 25% twice with the test settings and recovered each time. |
| Exit and return | The parked speaker used an 80 ms fade on both exits. Re-entry continued the same stream. On the walk away the distance multiplier fell from 0.66 at 1.6 m to 0.10 at 7.2 m. |
| Buffering | Some refills were partial. One capture gap reached 46 ms. The queue never emptied during startup or either exit. Capture reported no discontinuities. |
| Activity | The optional companion connected automatically. Discord desktop accepted the activity, then the companion cleared it on exit. |

Timing counters cannot measure clipping at the speakers. The game does not label refueling in the radio log. The refueling check comes from the listener. In separate simulations, all 295,200 stereo frames of the exterior comparison matched the previous listening build. We also checked three-, four- and seven-second starts and a silent first decoder block.

The full installer passed 24 offline checks covering a clean install, upgrades, settings preservation, rollback and damaged files. A separate fresh-PC listening test is still open. The [earlier cutscene test](https://github.com/jon2281/Vice-Air-Radio/blob/r5.2.1/docs/ROADMAP.md) covers a natural story scene. Normal mission driving can have music.

## Favorites, playlists and shuffle

**In R5.3** the heart adds a bookmark to **Saved on PC**. Up to three mixes can hold those bookmarks across restarts. Replay can seek a matching track that is already loaded. Playlist export opens searches. A heart in Vice Air does not confirm a like on a streaming account.

**What we are working toward**

1. **Play saved songs from the phone.** Open Favorites or a mix, choose a track or Play all, and move through the list in order or shuffle it locally. Support named playlists and remember the queue. Store the service and exact track ID or link where available. Ask for a match on older title-only bookmarks rather than choosing a different recording silently.
2. **Connect likes to the right account.** Keep local saves available without signing in. Explore opt-in sync for Spotify and YouTube Music individually, confirm each change with the service and show a separate account status. A failed or unavailable account action should never erase a local heart.
3. **Make shuffle reliable.** A listener reported that shuffle did not consistently match the selected player. Check source and account changes, external toggles and restarts. Keep a local queue's shuffle separate from the player's setting. Show the player's actual state when the app can confirm it.

These are development goals. Account features depend on the player, user permissions and supported controls. [Current controls and limits](README.md#2--save-search-and-make-a-mix)

## Next listening checks

- **Leonida pronunciation.** In a local test, 22 reporter clips and six Studio clips now say *lee-uh-NYE-duh*. The reporter can play while Fennec is selected. None of the 140 original Fennec scripts mention Leonida. We want a setting to hear both readings, choose one and restore the original. The R5.3 download keeps the original voices.
- **DJ Nina.** We are testing a British guest presenter with 12 original Vice City breaks and four returns after the news. We are comparing the first takes with different pacing, pauses and microphone sound at matched loudness. Her recordings are still in local testing.
- **Pause and resume.** Pause on foot beside a parked car for five seconds. Resume and check for silence, a repeated phrase or a sudden jump in volume.
- **Calls and cutscenes.** Try skipped scenes, interrupted DJ lines, a manual pause and switching stations. Repeat on Spotify and extra stations. Check longer drives and saved mixes after a restart.
- **Audio diagnostics.** Investigate opt-in peak counters that keep no audio. Compare partial refills with actual buffer underruns before changing the exterior mix.

Please include the player, runner and VISE versions and a short description of what you heard. Omit story details, account information, file paths and full logs.

## Multiplayer observation

One group of 6M passengers reported hearing the driver's music in the car. We have not confirmed how it reached them. The radio feeds local game audio. We found no dedicated 6M audio sender in this plugin. A controlled two-PC test with an original spoken clip, no voice chat or screen sharing, and a passenger without the clip is still needed.

[Earlier test reports](https://github.com/jon2281/Vice-Air-Radio/blob/r5.2.1/docs/ROADMAP.md) · [Companion testing](https://github.com/jon2281/Vodka-Presence/blob/main/docs/ROADMAP.md)
