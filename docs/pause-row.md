# Check the Vice Air pause menu

**Start in the extracted [radio ZIP](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.5.1/Vice-Air-Radio-5.5.1-Windows-x64.zip).** Open `Tools\ViceAirCheck.exe`. You can also get [just the checker](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.5.1/ViceAirCheck-1.0.1-portable.zip) and [its checksum](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.5.1/ViceAirCheck-1.0.1-SHA256SUMS.txt).

1. Choose the main Tequila or Vodka folder containing `vise_core.dll` and `plugins`. Check each installation separately.
2. Check the radio and loader cards. A match describes your installed files. The example below uses the 1.2.5 test setup.
3. Back up the profile and close the game and launcher before changing VISE. Use [VISE Manager](https://github.com/letilav0/VISE/releases/latest) to update. Run the checker again, then verify the menu in the game.

![Example of Vice Air R5.5.1 and Vice Rewind 5.3.2 on VISE 1.2.5](../tools/ViceAirCheck/example.png)

| Radio | Recognized Windows VISE cores |
| --- | --- |
| R5.5.1 | 1.1.0, 1.2.0, 1.2.1, 1.2.2, 1.2.5 |
| R5.5 | 1.1.0, 1.2.0, 1.2.1, 1.2.2 |

The radio checks the exact core and menu interface. A custom build may display **Other build**. If a menu row is missing, try **F7** for radio settings and **`plugins\ViceReport.exe`** for support. Enable just one radio plug-in in the active profile. On Tequila, keep its own Quit Game.

**Vice Air Check 1.0.1** runs outside the game. It reads file hashes and the local VISE manifest. It can request the latest VISE version from GitHub. File contents and paths stay local. It never installs an update. The unsigned app uses .NET Framework 4.8 on Windows x64.

[Setup](../README.md) · [Source](../tools/ViceAirCheck) · [Report an issue](reporting.md)
