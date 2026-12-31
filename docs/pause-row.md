# Check the Vice Air pause menu

[**Vice Air Check 1.0 for Windows x64**](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.5/ViceAirCheck-1.0.0-portable.zip) · [SHA-256](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.5/ViceAirCheck-1.0.0-SHA256SUMS.txt) · [Source and tests](https://github.com/jon2281/GTA-6-Custom-Radio-Station/tree/vice-air/tools/ViceAirCheck) · [Official VISE Manager](https://github.com/letilav0/VISE/releases/latest)

**To install the radio**, use [Vice Air Radio R5.5](https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.5). This optional checker helps you decide when to update VISE.

## Before you update

1. Extract **ViceAirCheck-1.0.0-portable.zip** outside the game. Open **ViceAirCheck.exe** on Windows x64 with .NET Framework 4.8. The utility is unsigned.
2. Choose the launcher folder with `vise_core.dll` and `plugins`. To check another copy, choose its folder next.
3. Read the line below the three cards. A match describes your current radio and VISE core. A newer VISE release may still need a radio update.

![Example showing a matching radio and a later VISE release to review](https://raw.githubusercontent.com/jon2281/GTA-6-Custom-Radio-Station/vice-air/tools/ViceAirCheck/example.png)

## If the menu is missing

The public **R5.5** file recognizes the official Windows VISE cores for **1.1.0, 1.2.0, 1.2.1 and 1.2.2**. The check uses the file itself. On a newer or different build, try **F7** for radio settings. A missing row alone does not mean the plug-in failed to load.

We’re checking **VISE 1.2.5** with a separate build. The public R5.5 ZIP has stayed the same. Check [testing and plans](../NEXT.md) for progress. The checker reports custom versions as **Other build**.

## Installing VISE updates

Back up the profile and close the game and launcher. Use [VISE Manager](https://github.com/letilav0/VISE/releases/latest) to update one copy. Check **Pause → Custom Radio Settings** and, if installed, **Rewind Settings** before updating other copies. Keep the backup until both menus work.

The checker reads four local files and checks GitHub for the latest VISE version when opened or refreshed. It leaves your installation alone. No saves, file hashes or folder names are sent to GitHub. An offline check can still identify the installed files.
