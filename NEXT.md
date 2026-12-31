# Vice Air Radio R5.5 · Testing and roadmap

[Setup](README.md) · [Windows download](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.5/Vice-Air-Radio-5.5-Windows-x64.zip) · [Release notes](https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.5) · [Credits](CREDITS.md)

## In R5.5

One installer includes all 96 DJ Nina recordings, the phone player and the Windows station editor. Nina has three takes for each of 32 cues. The in-car mix is softer outside the vehicle. Player switching, YouTube Music startup and skip volume have been revised.

![Set up DJ Nina in three steps](docs/nina-drafts.svg)

## What we checked

- **In game** · Both music players showed a refreshed left-hand card. The phone title and artwork updated under Reminders. YouTube Music started from a queued song after a Spotify switch. Five changes across both players sounded even.
- **In the ZIP** · 143 setup checks covered new installs, R5.4, the older radio add-on, upgrading from the R5.5 prerelease, keeping personal changes and recovering from interruptions. We replayed 141 of those checks through the extracted installer. All 96 recordings were unchanged from the prerelease.
- **Offline** · 36 radio tests and 14 compatibility and playback checks. Studio’s writer is optional and can reuse local models. The private experiment that makes new recordings for the next session stays out of this release.

## Known issues and next tests

| Area | What to do today | What we’ll test next |
| --- | --- | --- |
| Station artwork | Reopen the wheel if a tile lags behind. | Repeated skips while the wheel stays open. |
| Browser playback | Sign in and press Play once if prompted. | Cold starts, manual pause, radio-off and source switching. |
| Weazel News | Leave the station active through a bulletin. | A full return to music without a skip or interruption. |
| AI writer | Use the included recordings or review drafts in Studio. | A fresh Windows install, CPU-only writing and additional GPUs. |

**Later ideas** · Saved playlists, player-specific likes and opt-in recording for a later drive. These are being explored. New writing stays in the Inbox.

## Test setup

We drove in offline Story Mode with Vodka Continued 1.1.4 Legacy and VISE 1.2.1. The release passed offline checks with VISE 1.2.2. A clean Windows install and more in-game checks are still open.

**VISE 1.2.5** · The R5.5 download checks the exact loader file before adding pause menu entries. A separate build recognizes 1.2.5 and passed offline menu checks. We still need to try both menus in game. [Check your files](https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/vice-air/docs/pause-row.md).

**Optional AI Desk** · We’re trying a lightweight helper to collect a theme while you play and write drafts after exit. We’ll check that it respects the writer switches, leaves manually opened apps alone and keeps new drafts out of rotation until reviewed. The R5.5 writer still needs Studio open.
