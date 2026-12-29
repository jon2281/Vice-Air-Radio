![Vice Air Radio • In-car audio and phone player](docs/vice-air.svg)

<p align="center"><strong>Windows downloads</strong> · <a href="https://github.com/jon2281/GTA-6-Custom-Radio-Station">Main project and source code</a> · <a href="https://github.com/jon2281/Vice-Air-Radio/releases">All releases</a></p>

<p align="center">
  Built on <a href="https://github.com/kunaiss/GTA-6-Custom-Radio-Station/tree/v2.0.0"><strong>Custom Radio</strong></a> by <a href="https://github.com/kunaiss"><strong>kunaiss</strong></a> and contributors, based on <a href="https://github.com/mastersword64/GTA6-FM"><strong>GTA6-FM</strong></a> by mastersword64<br>
  <sub>VISE · ViceHook · phone-kit · MinHook · <a href="CREDITS.md">All credits and licenses</a></sub>
</p>

<p align="center">Listen to Spotify, YouTube Music or your own music in the car. Control playback from the in-game phone.</p>

<p align="center">
  <a href="https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.4/Vice-Air-Radio-5.4-Windows-x64.zip"><strong>Download Vice Air Radio R5.4 · Windows x64</strong></a>
  &nbsp; <a href="https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.4/Vice-Air-Radio-5.4-Windows-x64.zip"><img align="absmiddle" alt="Latest Windows ZIP downloads" src="https://raw.githubusercontent.com/jon2281/Vice-Air-Radio/download-counts/windows.svg"></a>
</p>
<p align="center">One ZIP for first installs and updates · <a href="https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.4">Release notes and checksum</a></p>

<p align="center"><a href="https://github.com/jon2281/Vice-Rewind-Source">Vice Rewind</a> · <a href="https://github.com/jon2281/Vodka-Presence">Vodka Presence</a> · <a href="https://github.com/jon2281">All projects</a></p>

## First drive

You need a working Windows runner with [VISE](https://github.com/letilav0/VISE/releases) enabled and .NET Framework 4.8. The phone player, After Hours, two hosts and optional DJ Nina are included.

**Pause menu** · R5.4 recognizes VISE 1.1.0 for menu ordering. Support for the VISE 1.2.0 layout is in testing.

1. **Extract** the entire ZIP outside the runner folder. Close the game and runner.
2. Open **Vice Air Setup.exe**. Select **Browse…**, choose your runner or launcher, and click **Install or update**. Keep **DJ Nina** checked to hear her. Setup preserves settings, favorites and mixes.
3. Start a song in your player, then pause it. In **Pause → Custom Radio**, select the same source, **Wheel** and **Use game audio**. Tune to **Custom** in a car.

<p align="center"><a href="docs/setup.png"><img src="docs/setup.png" width="470" alt="Setup showing Browse, the DJ Nina checkbox and Install or update"></a></p>

[Player setup](docs/README.md#choose-a-source) · [Installation and rollback](setup/README.md) · [Optional Discord activity](https://github.com/jon2281/Vodka-Presence)

### Want the music to rewind with your drive?

[**Vice Rewind 5.2 Preview**](https://github.com/jon2281/Vice-Rewind-Source#install) is a separate, optional mod for offline Story Mode. Its ZIP includes an R5.4 add-on for same-song sync, a Rewind Settings menu and 68 optional DJ Nina recordings. Install R5.4 first, then follow the two-folder guide. Keep your original radio plug-in as a backup. You can use the standard radio on its own.

## New in R5.4

**DJ Nina** joins the regular presenters with 28 recorded lines, including reactions to the drive and your saved songs. Hear a sample right away by opening **Studio → ViceAirStudio.exe** from the extracted ZIP and pressing **Listen**. You can leave Studio closed while driving.

**Smoother song changes.** Brief reconnect messages no longer take the DJ’s turn. A new check reduces leftover boost when a louder song follows a quiet one. The reporter and Studio hosts also have 28 updated readings of *Leonida*.

[When Nina speaks](docs/dj-nina.md) · [What we tested and what’s next](docs/ROADMAP.md)

## Create your own breaks

![Vice Air Studio showing the script for The high note, Listen and Import WAV](docs/studio.png)

**Optional for creators.** Preview recordings, compare WAVs and save a separate set. Local AI starts off. Normal playback needs no model download. For generated drafts, plan for extra memory, disk space and GPU use. We recommend closing the game before generating speech.

[Studio guide and hardware notes](Studio/README.md) · [Meet Nina’s desk](docs/dj-nina.md#ninas-desk)

## Phone & controls


<p align="center">
  <a href="docs/local.png"><img src="docs/local.png" alt="Play and pause on the phone" width="23%"></a>
  &nbsp;&nbsp;
  <a href="docs/saved.png"><img src="docs/saved.png" alt="Browse saved tracks and mixes" width="23%"></a>
  &nbsp;&nbsp;
  <a href="docs/search.png"><img src="docs/search.png" alt="Search your local lists" width="23%"></a>
</p>

| On the phone | Xbox | PlayStation | Keyboard |
| --- | --- | --- | --- |
| Play or pause | A | Cross | K or Enter |
| Previous / next | LB / RB | L1 / R1 | J / L |
| Switch player | X | Square | I |
| Save on this PC | D-pad Right | D-pad Right | Right or H |

[Phone guide and mixes](docs/README.md) · [Likes, playlists and shuffle](docs/ROADMAP.md#favorites-playlists-and-shuffle) · [Optional stations and voices](docs/README.md#optional-audio) · [Report a problem](https://github.com/jon2281/Vice-Air-Radio/issues/new)

---

[Source and credits](src/README.md) · [Testing and roadmap](docs/ROADMAP.md) · [Previous releases](https://github.com/jon2281/Vice-Air-Radio/releases) · [GPL-3.0-or-later](LICENSE)

[Experimental source and open tests](https://github.com/jon2281/GTA-6-Custom-Radio-Station/tree/preview/vice-air-5.3.8) · [Credits and licenses](CREDITS.md)
