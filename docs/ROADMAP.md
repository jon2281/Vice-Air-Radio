# Vice Air Radio · What’s next

[Install R5.4](../README.md) · [Phone guide](README.md) · [Report a problem](https://github.com/jon2281/Vice-Air-Radio/issues/new)

## R5.5 Preview

[R5.5 Preview is available for testing](https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.5-preview). [See the picture guide and current limits](https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/vice-air/NEXT.md). R5.4 remains available.

| Feature | What passed | What we’re checking next |
| --- | --- | --- |
| Music in the car | Switching from Spotify started a queued song in YouTube Music. The first beats stayed even on both players during our skip test. | Start with the browser closed, respect manual pause and radio off, and check the return from a news break. |
| Phone and wheel | The phone row under Reminders refreshed without reopening in a recent test. The left Now Playing card refreshed on both players. | The square station tile can keep the old cover until the wheel reopens. We’re testing repeated skips on both players. |
| DJ Nina | We tested the dedicated British host and brought all 96 recordings together in one installer. | Check fresh installs and upgrades with players who have edited recordings. Check which reactions play with and without Rewind. |
| Optional AI writer | Studio found existing 4B and 27B writers without another download. | Check setup on a clean Windows PC, interrupted downloads and more CPU and GPU combinations. |

The recorded pack works with Studio closed. The [preview Studio guide](https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/preview/vice-air-r5.5/Studio/README.md) walks through optional local writing. The [hardware guide](../Studio/README.md#hardware-recommendations) explains which tools use the CPU or GPU. Automatic voice generation for the next drive is still experimental.

## Other work ahead

- **Saved songs and mixes.** Replay a hearted track in its original player, queue a whole mix and support named playlists. For older bookmarks, ask you to confirm uncertain matches.
- **Likes and shuffle.** Keep local hearts even if a service is offline. Explore separate, opt-in account sync and show confirmation only when the player supports it. Keep local queue shuffle distinct from the player’s own setting.
- **Nina and Studio.** Explore more original line packs, reviewed track facts, optional taste-based suggestions and a choice of Leonida readings. We want a wider range of GPU measurements before recommending minimum hardware for generation.
- **Audio.** Listen for brief jumps on skips and parked-car handoffs. Test interrupted DJ lines, skipped cutscenes and news returns on more players. Consider optional peak readings without recording audio.

These are plans, with no fixed release dates. R5.4 stores hearts locally. Studio makes a text playlist from a favorites file you select. Neither action changes a streaming account.

## R5.4 listening test

| Check | Result |
| --- | --- |
| Four new lines | The high note, White convertible, The billboard and After midnight each reached the last frame once, in order, during a YouTube Music drive with Fennec. The listener reported smooth sound. |
| Song changes | The earlier build mistook a temporary player prompt for the next track. The fix passed the live drive and a replay of both prompt types. |
| Volume | Across 13 measured starts, gain never ended the first 200 ms higher than it began. Two reductions went from 1.65× to 0.76× and 1.08× to 0.65×. These are gain settings. Speaker peaks were not measured. |
| Parked car | One 47 ms capture gap occurred near a handoff. The parked speaker reported no empty queues or short reads. |
| Back to normal | Scheduling resumed and selected a regular local report. One news search found no suitable bulletin, so we still need a full news-to-DJ listening check. |

The four-line drive used a dedicated test order. The release runs normal rotation. We checked both included Studio hosts with Nina in an offline mixer and verified all four edited takes frame by frame. We still want to hear the normal timing of saved-song replies and driving reactions on more PCs.

**Offline checks.** Seven plugin tests, 47 installer checks including rollback, and 126 Studio checks passed. Local writing, Windows speech and a separate GPU voice draft ran on the development PC. See [Studio recommendations](../Studio/README.md) and [voice credits](../src/Studio-CREDITS.txt).

## Favorites, playlists and shuffle

A heart in R5.4 saves a bookmark on this PC. Replay can seek a matching song already loaded in the player. You can keep three local mixes. [Current controls and limits](README.md#2--save-search-and-make-a-mix)

If reporting a problem, include the player, runner and VISE versions and what you heard. Leave out private paths, usernames and full logs.

## Multiplayer observation

One group of 6M passengers reported hearing the driver's music in the car. We have not confirmed how it reached them. The radio feeds local game audio. We found no dedicated 6M audio sender in this plugin. A controlled two-PC test with an original spoken clip, no voice chat or screen sharing, and a passenger without the clip is still needed.

[Earlier test reports](https://github.com/jon2281/Vice-Air-Radio/blob/r5.2.1/docs/ROADMAP.md) · [Companion testing](https://github.com/jon2281/Vodka-Presence/blob/main/docs/ROADMAP.md)

<details>
<summary>Earlier R5.3 listening results</summary>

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

</details>
