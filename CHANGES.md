# Vice Air Radio R5.5.1

**Install on Tequila or Vodka and report a problem from Pause.** Setup installs the reporter with the radio and keeps your settings, favorites and mixes. The 96 DJ Nina recordings remain included.

- Tequila’s main launcher now appears in Setup. Selecting the Native runtime in a standard layout leads to the main VISE folder.
- The pause menu recognizes the supported VISE 1.2.5 core. Vice Air checks whether the host already provides Quit Game before adding its own exit action.
- New DJ breaks wait 1.2 seconds after detected dialogue or menu activity. If an eligible rewind seek is skipped, the reporter can distinguish a playback change from too little continuous music.
- Vice Air Check 1.0.1 in **Tools** recognizes both new releases and earlier supported versions. It is read-only. VISE Manager handles VISE updates.

## Reporting

**Pause → Report an issue** opens the included Windows reporter. If your pause menu is missing, run `plugins\ViceReport.exe` from the launcher folder.

Choose your mod, describe what happened and review the report. You can include up to 60 seconds of mod events and choose an existing screenshot. **Copy ZIP** lets you paste the file into a chat without a GitHub account. You decide when to send it. [See the form and privacy details](https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/vice-air/docs/reporting.md).

**How we checked it.** In a Tequila 1.1.0 Native test session with VISE 1.2.5, we opened the pause action and verified a local report from both mods. The public app uses Save ZIP and Copy ZIP for manual sharing. We ran 167 setup checks, 36 radio tests, five menu and compatibility tests and 251 reporter checks. We still welcome fresh-PC feedback.

**Known limits** · A station tile may keep the previous cover until you reopen the wheel. YouTube Music may need one Play press after signing in. The news-to-music transition still needs a full uninterrupted test.

[Release files](https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.5.1) · [Matching source](https://github.com/jon2281/GTA-6-Custom-Radio-Station/tree/r5.5.1) · [Earlier releases](https://github.com/jon2281/Vice-Air-Radio/releases)
