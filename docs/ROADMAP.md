# Development and testing

[Radio guide](../README.md) · [Phone walkthrough](README.md) · [Development thread](https://github.com/jon2281/Vice-Air-Radio/issues/1)

## R5.2.1 · Complete Windows setup

The full installer supports first installs and upgrades. All 24 offline setup checks passed on Windows, including a 520-file clean install, repeat installs, upgrades with existing settings and mixes, rollback and a damaged package. The radio plugin is the same binary used in the R5.2 listening test. The full setup still needs an in-game pass on a fresh PC.

[Install, restore and build](../setup/README.md)

## R5.2 · Radio and cutscene behavior

[Cutscene update and rollback](../R5.2.md) · [Source and build checks](../src/R5.2-BUILD.txt) · [Vodka Presence](https://github.com/jon2281/Vodka-Presence)

**What we tested on Vodka Continued 1.1.2**
VISE 0.9.10 loaded the radio and menu plugins with zero failures. In a live mission with YouTube Music playing, the radio logged a cutscene hold and playback stopped. When the hold cleared, playback restarted and track metadata returned while the mission remained active. A listener confirmed silence during the scene and a single clean return. We also observed manual pause, call and window-focus holds separately.

**What we tested with the companion**
Spotify and YouTube Music both supplied song, artist and station fields. Discord desktop accepted a live update after reconnecting, including music, session time, artwork and an FPS tooltip. The companion uses generic activity labels. It is optional.

**Offline checks**
The plugin passed the VISE interface check, menu integration and all 17 offline playback tests. Simulations covered short scene gaps, missing signals, 64 combinations of playback conditions, and the local character, duo and music bridge. These checks complement listening tests.

### Next listening pass

- Compare natural and skipped endings, especially when a DJ line is playing. Listen for any burst between camera cuts or repeated audio on return.
- Check that manual pause survives a scene and that changing station or taking a call does not restart the wrong source.
- Repeat on an extra station, Spotify and YouTube Music. Check phone controls and saved mixes after restarting.
- Revisit host and news timing and volume across the After Hours voices. Use reports from the [development thread](https://github.com/jon2281/Vice-Air-Radio/issues/1) to prioritize follow-up fixes.

Keep reports spoiler-free. Include your build, player, whether the scene was skipped, and what you heard. Omit full logs, personal paths and track history.

### 6M passenger audio

**Reported during one multiplayer session.** Passengers in the same car said they heard the driver's Vice Air music coming from the vehicle radio. The mod sends audio to the local game's native radio buffer. We found no 6M audio sender in the radio plugin. We still need to learn whether another component relayed audio, synchronized a station or used a different route.

To reproduce with consenting testers, use a short, original spoken test clip available only on the driver's PC. Disable voice chat, screen sharing, microphone monitoring and loopback on both sides. Use a second PC with no copy of the clip and record whether the passenger has Vice Air installed.

1. Have the passenger identify the words without being told them in advance.
2. Toggle the radio, change cars and compare listening inside and outside the car. Check whether the passenger's radio volume affects the sound.
3. Repeat with the passenger plugin disabled if the server allows it. Report whether the clip was audible and whether it followed the vehicle.

Include the client and server versions, plugin versions and the results. Leave out player names, private server addresses, recordings and account details. Support for music sharing across clients remains unconfirmed.

## Next priorities

- Verify playback and phone controls on a fresh VISE 1.1.0 installation. The plugin passed the offline SDK compatibility check. The listening test above used VISE 0.9.10.
- Check audio transitions on longer drives and after calls. Compare player switching and saved mixes across restarts.
- Check the timing of the DJ and news after skipped scenes and track changes.

[Earlier test reports](https://github.com/jon2281/Vice-Air-Radio/blob/r5.2/docs/ROADMAP.md) · [Report a problem](https://github.com/jon2281/Vice-Air-Radio/issues/new)
