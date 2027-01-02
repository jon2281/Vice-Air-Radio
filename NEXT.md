# Vice Air Radio R5.5.1 · Testing and roadmap

[Setup](README.md) · [Windows download](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.5.1/Vice-Air-Radio-5.5.1-Windows-x64.zip) · [Release notes](https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.5.1) · [Credits](CREDITS.md)

## In R5.5.1

**Install on Tequila or Vodka and report a problem from Pause.** Setup installs the reporter with the radio and keeps your settings, favorites and mixes. The 96 DJ Nina recordings remain included.

- Tequila’s main launcher now appears in Setup. Selecting the Native runtime in a standard layout leads to the main VISE folder.
- The pause menu recognizes the supported VISE 1.2.5 core. Vice Air checks whether the host already provides Quit Game before adding its own exit action.
- New DJ breaks wait 1.2 seconds after detected dialogue or menu activity. If an eligible rewind seek is skipped, the reporter can distinguish a playback change from too little continuous music.
- Vice Air Check 1.0.1 in **Tools** recognizes both new releases and earlier supported versions. It is read-only. VISE Manager handles VISE updates.

![First steps](docs/radio-setup.svg)

## What we checked

**How we checked it.** In a Tequila 1.1.0 Native test session with VISE 1.2.5, we opened the pause action and verified a local report from both mods. The public app uses Save ZIP and Copy ZIP for manual sharing. We ran 167 setup checks, 36 radio tests, five menu and compatibility tests and 251 reporter checks. We still welcome fresh-PC feedback.

The local trial used a private inbox to confirm both timelines. The public ZIP includes local save and copy options. Publishing to GitHub requires your choice. We checked the final ZIP in separate installer fixtures, including interrupted installs.

## Known issues and next tests

| Area | What to do today | What we’ll test next |
| --- | --- | --- |
| Station artwork | Reopen the wheel if a tile lags behind. | Repeated skips while the wheel stays open. |
| Browser playback | Sign in and press Play once if prompted. | Cold starts, manual pause, radio-off and source switching. |
| Weazel News | Leave the station active through a bulletin. | A full return to music without a skip or interruption. |
| AI writer | Use the included recordings or review drafts in Studio. | A fresh Windows install, CPU-only writing and additional GPUs. |

**Later ideas** · Saved playlists, player-specific likes and opt-in recording for a later drive. These are being explored. New writing stays in the Inbox.

## Next on the radio

- Try cold starts on a clean PC, including Tequila and Vodka in separate folders.
- Check the in-car volume through the end of a full Weazel News bulletin and a music restart.
- Try an after-play writing helper that respects the writer switch and keeps new drafts off air until reviewed.

[Check the VISE menu](docs/pause-row.md) · [How reporting works](docs/reporting.md)
