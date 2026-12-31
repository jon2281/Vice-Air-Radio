# DJ Nina · A guest on Vice Air

[Install Vice Air](../README.md) · [Studio guide](../Studio/README.md) · [Testing and plans](ROADMAP.md)

Nina is an original British presenter with a weakness for the high note. Her 28 R5.4 recordings play from disk. The two included Studio hosts can introduce her, and she also works with an existing Fennec installation. You can leave the AI tools closed.

> “Ooh, you saved this one! Can I do the high bit? Oh, he’s actually unplugged my microphone.”

## Which ZIP do I need?

- **R5.4 alone** gives you 28 Nina recordings. Keep the DJ Nina box checked when you install.
- **Staying on R5.4?** Add the 68 recordings in the [Vice Rewind 5.2 optional radio pack](https://github.com/jon2281/Vice-Rewind-Source#music-and-dj-nina) to R5.4. Rewind reactions need a successful music rewind.
- **[R5.5 Preview](https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.5-preview) includes all 96 in one installer.** Pair with Rewind 5.3 for the 12 rewind reactions. Leave the older 5.2 add-on out. [Picture guide](https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/vice-air/NEXT.md) · [AI writer setup](https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/preview/vice-air-r5.5/Studio/README.md).

## Hear her in R5.4

- **In Studio** open **Studio → ViceAirStudio.exe** from the full extracted ZIP. Pick **The high note** and press **Listen**. The first four entries are the After dark set.
- **In the car** keep the DJ enabled and play a station through game audio. Leave time between song changes. The default minimum gap is 30 seconds. A break can wait for a call, news, dialogue or a cutscene to end.
- **For saved tracks** open the music phone once after starting the game. Play a track saved on the same player. Vice Air checks the player, title and artist. Keep local updates enabled. The ten-minute cooldown and recent-song history limit repeats.

| In the rotation | When to listen |
| --- | --- |
| 14 radio breaks | Between songs, including *White convertible* |
| 4 news returns | After a bulletin when timed news is enabled |
| 6 driving reactions | Speed, engine trouble, wanted level, rain or fog, and late-night driving |
| 4 saved-song replies | When the current song matches a local heart |

**Change your mind?** Close the game, reopen Setup, clear **DJ Nina**, and apply the update. Setup moves matching packaged takes to a backup. Your own edits stay in place.

## Nina’s desk

![Nina’s desk showing the local AI switch off, writing samples and Windows WAV](desk.png)

Start with a short line and choose **Keep script**. **Windows WAV** reads it in your installed system voice. **Make a playlist** produces a local text list from songs you choose to share with Studio. **Track facts** looks up an artist and title on MusicBrainz when you ask.

**Enable local AI** is optional. [Compare CPU and GPU options](../Studio/README.md#hardware-recommendations). Ollama can suggest scripts. The separate Qwen3-TTS VoiceDesign helper renders an original voice from a description. The public pack includes Nina’s finished performances. Her private voice reference and the model weights stay out of the download.

[Recording credits](../src/Studio-CREDITS.txt) · [All 28 Nina lines and 28 updated readings](../src/Voice-inventory.csv)