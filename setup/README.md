# Vice Air Setup · Windows x64

Extract the whole release ZIP to a temporary folder outside your runner. Close the game and open **Vice Air Setup.exe**. Select **Browse…** and choose your runner or launcher, or paste its folder. Confirm **Install or update**.

Setup requires an existing VISE installation alongside `vodka-continued.exe`, `vodka.exe` or `victory.exe`. It checks the default plugin and script paths, then verifies each file against an inventory embedded in Setup. Keep the extracted `payload` folder beside the executable.

## What changes

Setup copies only the 520 files in the reviewed inventory. Identical files are skipped. Existing `radio.ini` and `music\put your music here.txt` files are kept. Favorites, mixes, phone options, listening history and your own music stay in place. Setup does not install VISE, start the game or contact a server.

If Setup reports a disabled or duplicate radio plugin, keep one active copy and move older copies outside the plugins directory. If you use custom VISE folders, follow the manual steps below.

## Recovery

Before replacing files, Setup creates a dated folder under **Vice Air Backups** inside the runner folder. On failure it tries to restore the previous files automatically. Keep that folder until you have tested playback.

To roll back manually, close the game and open the dated backup. Review `added.txt` and move only the listed files that are still unchanged outside the runner. Preserve any files you edited. Copy the contents of `previous` into the runner folder if present. Leave the pending directory alone. It holds staging copies.

## Manual installation

Back up the radio plugin, its data folder and the phone tile. Copy the contents of `payload\plugins` and `payload\scripts` into the corresponding active VISE folders. On an upgrade, keep your existing radio configuration and library files. For a manual installation, check the release ZIP against its published checksum before copying anything.

## Build and test

Use Windows x64 and .NET Framework 4.8. In PowerShell from the repository root, set `$folder` to the extracted release folder that contains `payload`, then run the following command. It replaces the setup executable in that folder.

```powershell
.\setup\Build.ps1 -PackageRoot $folder -Test
```

The build reads the inventory from the payload and checks a fixed SHA-256 digest of the sorted relative names and per-file hashes. Developers changing the payload must review it and update the digest. The tests use temporary runner files under a new scratch directory and need the game closed. They exercise fresh installation, repeat installation, upgrades, conflicts, a damaged payload and interrupted writes. No game or plugin code is executed.

The installer source uses the repository's GPL-3.0-or-later license.
