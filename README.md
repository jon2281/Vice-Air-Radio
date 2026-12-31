![Vice Air Radio](docs/vice-air.svg)

Based on [Custom Radio](https://github.com/kunaiss/GTA-6-Custom-Radio-Station) by kunaiss and contributors and [GTA6-FM](https://github.com/mastersword64/GTA6-FM) by mastersword64. [Credits and license notices](CREDITS.md) · [Build from source](BUILD-VICE-AIR.md) · [Setup and recovery](setup/README.md) · [Studio](Studio/README.md)

# Vice Air Radio R5.5 Preview

[**Download Windows x64 ZIP**](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.5-preview/Vice-Air-Radio-5.5-Preview-Windows-x64.zip) · [SHA-256](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.5-preview/Vice-Air-Radio-5.5-Preview-SHA256SUMS.txt) · [Release page](https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.5-preview) · [Earlier R5.4](https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.4)

**One download for the radio, the phone player and all 96 DJ Nina recordings.** Leave Nina checked in Setup. The 28 original slots and 68 extra slots are together, with 11 refreshed performances. Studio, Ollama and Vice Rewind are optional.

**Start with this ZIP alone.** Keep the older 5.2 radio add-on out of R5.5. Close the game and launcher, extract everything and open **Vice Air Setup.exe**. Choose the folder for your VISE-enabled runner. Existing radio settings, favorites and mixes stay in place. See **First drive.html** for pictures and recovery steps.

1. Choose your music player under **Pause → Custom Radio Settings → Sources**. Sign in and queue a song. Tune to **Custom** in a car.
2. Under **Playback → DJ Nina & AI Desk**, turn on **DJ Nina (British)** for recorded breaks. The 96 lines work without an AI download. The 12 rewind reactions require the matching [Vice Rewind 5.3 Preview](https://github.com/jon2281/Vice-Rewind/releases/tag/v5.3-preview).
3. For optional writing, open **Studio → ViceAirStudio.exe → Nina’s desk → Set up AI writer**. Studio checks for compatible local Ollama models before offering a download. The new text stays in your Inbox for review.

<picture>
  <source media="(max-width: 680px)" srcset="docs/nina-drafts-mobile.svg">
  <img src="docs/nina-drafts.svg" alt="Three steps to your first drive with Vice Air Radio R5.5 Preview">
</picture>

## What changed

- The phone row under Reminders has Previous, Play/Pause and Next. The existing wallpaper stays in place.
- The wheel supports per-player artwork, controller prompts and keyboard keys. Add live stations from the menu or the Windows station editor.
- Switching from Spotify can start a queued YouTube Music song. We adjusted volume changes on song start and during skips.

## What we tested

On the development build, a queued YouTube Music song started automatically and five changes across both services sounded even. The phone refreshed and the left wheel card updated for both players in recent tests. The packaged installer passed 129 checks after extraction, including upgrades from R5.4 with and without the old Rewind add-on, opting out and recovery.

## Still in testing

A square station tile can keep the old cover. Reopen the wheel to refresh it. First-time browser playback can require one manual Play press. We still need a fresh Windows writer setup, a full Weazel News handoff and more checks after an interruption. New text does not automatically go on air.

[Picture guide and roadmap](https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/vice-air/NEXT.md) · [Hardware recommendations](https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/preview/vice-air-r5.5/Studio/README.md#hardware-recommendations) · [Credits and licenses](https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/preview/vice-air-r5.5/CREDITS.md)

Built on [Custom Radio](https://github.com/kunaiss/GTA-6-Custom-Radio-Station) by kunaiss and contributors and [GTA6-FM](https://github.com/mastersword64/GTA6-FM) by mastersword64.

**Preview build** · Tested in offline Story Mode on Vodka Continued 1.1.4 in Legacy mode with VISE 1.2.1. Back up your profile. The game, launcher and loader are separate. The final package still needs a clean-PC test. GitHub’s automatic source archives are for developers.

## In the installer

![Setup with 96 optional DJ Nina recordings](docs/setup.png)

**Want the radio only?** You can leave Studio closed. [Writer setup and hardware](Studio/README.md#hardware-recommendations) · [Voice inventory](Source/Voice-inventory.csv)

[Back to the main project](https://github.com/jon2281/GTA-6-Custom-Radio-Station) · [License](LICENSE)
