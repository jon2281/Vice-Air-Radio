# Vice Air Setup · R5.5.1 for Windows x64

Use this R5.5.1 ZIP for a fresh install or an upgrade. You need a runner with VISE enabled and `tequila.exe`, `vodka-continued.exe`, `vodka.exe` or `victory.exe` in its folder.

1. Close the game. Extract the whole ZIP to a folder outside your runner.
2. Open **Vice Air Setup.exe**. Keep the extracted `payload` folder beside it.
3. Click **Browse…** and pick your runner or launcher. On Tequila, choose **tequila-launcher.exe** at the top level. You can also paste the folder path.
4. Choose whether to include **DJ Nina**, then click **Install or update**.
5. Start the game as usual. Choose a player in **Custom Radio** and tune to **Custom** in a car.

**Reports are included.** Setup places `ViceReport.exe` beside the radio. The Rewind 5.3.2 copy is identical. If Setup reports a different helper, close it and keep a backup outside `plugins` before updating. Keep only one matching file per launcher.

## Choosing DJ Nina

The checkbox starts selected each time you open Setup. Her 96 recordings play from disk. You can leave the optional creation tools closed. Setup downloads no models and never starts a generator.

| Your choice | What happens |
| --- | --- |
| Leave the box checked | Setup adds all 96 recordings. You can re-enable Nina this way later. |
| Clear the box | Setup skips the recordings and moves any matching R5.4 or R5.5 clips already installed to a dated backup. |

If a different recording occupies a Nina slot, Setup stops before changing files. Clear the box to keep your custom take, or move it somewhere safe before trying again. Extra recordings and edited clips stay in place.

## What changes

Setup checks both VISE folders and verifies the package against an embedded list of filenames and hashes. Identical files are skipped. Existing `radio.ini` and `music\put your music here.txt` files are kept. Favorites, mixes, phone options, listening history and your own music stay in place. Setup does not install VISE, start the game or contact a server.

If Setup reports a disabled or duplicate radio plugin, keep one active copy and move older copies outside the plugins directory. If you use custom VISE folders, follow the manual steps below.

## Recovery

Before replacing files, Setup creates a dated folder under **Vice Air Backups** inside the runner folder. On failure it tries to restore the previous files automatically. Keep that folder until you have tested playback.

To roll back manually, close the game and open the dated backup. Review `added.txt` and move only the listed files that are still unchanged outside the runner. Preserve any files you edited. Copy the contents of `previous` into the runner folder if present. That folder also contains any Nina clips listed in `parked.txt`. Leave the `pending` directory alone. It holds staging copies.

## Manual installation

Back up the radio plugin, its data folder and the phone tile. Copy the contents of `payload\plugins` and `payload\scripts` into the corresponding active VISE folders. On an upgrade, keep your existing radio configuration and library files. For a manual installation, check the release ZIP against its published checksum before copying anything.

The guest pack lives under `plugins\gta6-custom-radio\dj-r4` in the `FennecLocal`, `NinaEvents`, `NinaFavorites`, `NinaRewind`, `NinaBonus` and `NinaEncore` folders. Skip these six folders if you only want the base radio. Keep any custom recordings safe before a manual update.

## Build and test

Use Windows x64 and .NET Framework 4.8. In PowerShell from the `Source` directory in a working copy, set `$folder` to the extracted release folder that contains `payload`, then run the following command. It replaces the setup executable in that folder.

```powershell
.\setup\Build.ps1 -PackageRoot $folder -Test
```

The build checks a fixed SHA-256 digest of the sorted relative names and per-file hashes. Developers changing the payload can use `-InventoryOnly` to print the candidate digest. Review the changed files before updating the approved digest in the build script.

Tests use temporary runner files and need the game closed. They exercise fresh installation with and without Nina, repeated installs, guest conflicts, upgrades, damaged packages and interrupted writes. The tests never execute the game or plugin. Add `-PreviewPath "$folder\Setup.png"` to render the installer with an example folder.

The installer source uses the repository's GPL-3.0-or-later license.

## Checking upgrades

For the R5.4 upgrade test, use the extracted earlier release as the source for a disposable fixture. Pass the path to its payload folder with the PreviousPayload option. The setup copies do not contain game files. Existing clips are recognized only by a matching relative filename and file hash.

Pass PreviousBridge with PreviousPayload to test the optional 5.2 audio bridge too. Use the NinaRewind, NinaEncore and NinaBonus folders under plugins/gta6-custom-radio/dj-r4 in the 5.2 add-on along with both plug-ins under plugins. The test only changes a temporary copy.

Add -Earlier55 with the payload folder of the R5.5 prerelease to test the upgrade to R5.5. Supply PreviousPayload and PreviousBridge alongside it. This extra test compares the recordings and preserves the radio settings, favorites and existing Rewind files.

Run the setup tests with `-Test -Stable55` followed by the original R5.5 payload directory to test the Tequila upgrade from the last public version. A fixture covers the Native folder, interrupted writes, shared reporter, repeat installation and personal file preservation.
