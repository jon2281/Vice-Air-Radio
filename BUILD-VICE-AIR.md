# Building Vice Air Radio R5.5.1

This repository contains the complete radio source, the installer, the scripts for the earlier Studio voices and the RadioWeb launcher source. Studio has its own source in `Studio/Source`. The code builds on [GTA6-FM](https://github.com/mastersword64/GTA6-FM) and [Custom Radio](https://github.com/kunaiss/GTA-6-Custom-Radio-Station). Read [credits and notices](CREDITS.md).

## Radio and editor

Use 64-bit Windows, Visual Studio 2022 with C++ desktop tools, Windows SDK, CMake 3.24+, Rust and Cargo for x86_64-pc-windows-msvc, and the [VISE SDK](https://github.com/letilav0/VISE) with the 1.2.5 headers. Set VISE_SDK to the installed SDK folder. Set `VICE_AIR_ZIP` to the extracted R5.5.1 Windows ZIP for the recording and helper tests. In PowerShell from the root of the repository, run

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DVISE_DIR=$env:VISE_SDK\lib\cmake\VISE"
cmake --build build --config Release --target vice_checks vice_clean_hud vice_sources gta6cr_vise_compat gta6cr_menu_integration gta6cr_playback_tests --parallel 3
ctest --test-dir build -C Release --output-on-failure
& ".\build\Release\vice_web_open_test.exe" "$env:VICE_AIR_ZIP\payload\plugins\gta6-custom-radio\dj-r4\RadioWeb.exe"
& ".\build\Release\nina_rotation_test.exe" "$env:VICE_AIR_ZIP\payload\plugins\gta6-custom-radio\dj-r4"
```

The module is `build/modules/Release/gta6-custom-radio.asi`. The optional editor is `build/Release/Vice Air Sources.exe`. The Rust settings component uses the checked-in Cargo lockfile. The optional existing-theme test expects a custom theme with separate fonts and prompts. The clean HUD test instead uses the supplied Barlow fonts and a new scratch path for generated assets.

## Local helper verification

Studio uses .NET Framework 4.8. See [Studio](Studio/README.md). The desktop link is specific to this release. The radio checks the SHA-256 of the Studio program and the RadioWeb helper. Recompiling either can change its hash. Review any replacement, rebuild Studio first, then refresh the corresponding expected bytes in `src/nina_desk_build.hpp` or `src/web_player.cpp` before compiling the radio. The web helper check also includes the byte length. Leave verification enabled. Build the optional RadioWeb helper with the .NET Framework 4.8 C# compiler using /target:winexe, /optimize+, /r:System.Windows.Forms.dll and Source/RadioWeb.cs.

## Report an issue and compatibility checker

If building your own reporter, follow the [ViceReport build steps](Source/ViceReport/README.md) first. Install the generated header in `src/support_hash.hpp` before building the radio. The public header pairs with the released ViceReport.exe. [Vice Air Check](tools/ViceAirCheck) is a separate, read-only app.

## Installer

Build from a clean working copy. The [installer guide](setup/README.md) explains how to inventory the payload, check its approved digest and run the tests. Setup does not install a game, VISE or an AI model. Keep the two archives independent. The radio backup mechanism covers radio changes only.

## Release scope

The radio has an optional local integration with [Vice Rewind](https://github.com/jon2281/Vice-Rewind-Source) and an existing [Vodka Presence](https://github.com/jon2281/Vodka-Presence) companion. The plug-in reads up to three text drafts for browsing. The private next-drive recording worker and user-specific configuration are excluded. Build tests exercise recording state changes with stand-ins. The public build hides those controls.

## Windows package

The [Windows ZIP](https://github.com/jon2281/Vice-Air-Radio/releases/download/r5.5.1/Vice-Air-Radio-5.5.1-Windows-x64.zip) includes the recordings and the installer. Keep its payload intact for the installer tests. The ZIP has this radio code under `Source/Radio`, the installer under `Source/setup` and the illustrated guide in `First drive.html`.
