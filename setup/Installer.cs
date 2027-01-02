// Vice Air Radio R5.5.1 · GPL-3.0-or-later
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;

internal static class Installer
{
    const string Radio = @"plugins\gta6-custom-radio.asi";
    const string Bank = @"plugins\gta6-custom-radio\dj-r4\";
    static readonly string[] GuestBanks = { @"FennecLocal\", @"NinaEvents\", @"NinaFavorites\", @"NinaRewind\", @"NinaBonus\", @"NinaEncore\" };
    // A byte-for-byte original is ours only in its own slot. A recording
    // copied from elsewhere, renamed or edited by the player is protected.
    static readonly Dictionary<string,string> PreviousGuest =
        new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase) {
            { @"plugins\gta6-custom-radio\dj-r4\FennecLocal\news-042.pcm", "029EE6C81CB80419BDAA35FC8B6552C9CEBEEF01861C59CD725A3EAE23DC7C70" },
            { @"plugins\gta6-custom-radio\dj-r4\FennecLocal\news-044.pcm", "3A840323CC2263E3BEB797C56B4015FE1AE096886988A068D9F851CB722F43EF" },
            { @"plugins\gta6-custom-radio\dj-r4\NinaEvents\general-027.pcm", "DC1403FA76B2F3AEF0340EC55CCB3E98435DCB4FE4D96F057E5002789CB63AFE" },
            { @"plugins\gta6-custom-radio\dj-r4\NinaFavorites\general-001.pcm", "15C55466DD77F87CD52DBBE0A78BEB21DEE6ACBFB871B40B4009D403E224CFE2" },
            { @"plugins\gta6-custom-radio\dj-r4\NinaBonus\general-106.pcm", "4D9EAB537BD6C27F572F96321F7BD84E900736BDB6E5118A12E9862384A356B2" },
            { @"plugins\gta6-custom-radio\dj-r4\NinaBonus\general-108.pcm", "C56F95CF178317B0935CA7428F793541A4150BEB662B6A9490E08C47263EDB59" },
            { @"plugins\gta6-custom-radio\dj-r4\NinaBonus\general-111.pcm", "DAB770DCB13EAADF6EABAB0556FB833DACE220E9C58FAC7BBD0E267B84E21F74" },
            { @"plugins\gta6-custom-radio\dj-r4\NinaBonus\heart-004.pcm", "E29F522F7467DCD8270401B428E3A72F73880366D7F5405B46BB3D67EBCCA7BE" },
            { @"plugins\gta6-custom-radio\dj-r4\NinaBonus\rewind-001.pcm", "D37B2C299D1E069A5CC545E1FD0D349B84F5870BB6B441A77FCB4391E4C7B9EF" },
            { @"plugins\gta6-custom-radio\dj-r4\NinaEncore\event-001.pcm", "CD43B7AD67D003B91EEEF3B630CF58FC868DDD29E28010F66959A5A9B55798D3" },
            { @"plugins\gta6-custom-radio\dj-r4\NinaEncore\general-107.pcm", "9AC0E1065D0D2EF65313CD5C5C1B3F4090D69F3644DDF5A182C76148954A2EC9" },
        };
    static bool KnownGuest(string name, string existing, string current)
    {
        string previous;
        return existing != null && (existing == current ||
            (PreviousGuest.TryGetValue(name, out previous) && previous == existing));
    }
    static readonly string[] Runners = { "vodka-continued", "vodka", "victory", "tequila" };
    static readonly StringComparison IgnoreCase = StringComparison.OrdinalIgnoreCase;

    sealed class Change
    {
        internal string Name, Source, Destination, Before, After, Stage, Backup;
        internal bool Added { get { return Before == null; } }
        internal bool Park { get { return After == null; } }
    }

    static void Require(bool ok, string error)
    {
        if (!ok) throw new IOException(error);
    }

    static string Digest(string file)
    {
        using (var sha = SHA256.Create())
        using (var input = File.OpenRead(file))
            return BitConverter.ToString(sha.ComputeHash(input)).Replace("-", "");
    }

    static void Plain(string path)
    {
        // Check every existing ancestor, including the selected folder itself.
        for (string p = path; p != null; p = Path.GetDirectoryName(p)) {
            FileAttributes attrs;
            try { attrs = File.GetAttributes(p); }
            catch (FileNotFoundException) { continue; }
            catch (DirectoryNotFoundException) { continue; }
            Require((attrs & FileAttributes.ReparsePoint) == 0,
                "Select a local installation without links or junctions.\n" + p);
        }
    }

    static string Folder(string input)
    {
        string raw = input.Trim().Trim('"');
        Require(raw.Length > 3 && Char.IsLetter(raw[0]) && raw[1] == ':' &&
            (raw[2] == '\\' || raw[2] == '/') && raw.IndexOf(':', 2) < 0,
            "Choose a local runner folder.");
        string root = Path.GetFullPath(raw).TrimEnd('\\');
        Require(root.Length > 3 && Directory.Exists(root), "Choose an existing runner folder.");
        Plain(root);
        return root;
    }

    // A launcher may include a separate Native runtime. Only the VISE root owns the plug-ins.
    internal static string RunnerRoot(string selected)
    {
        string folder = Folder(selected);
        if (!Path.GetFileName(folder).Equals("native", IgnoreCase)) return folder;
        string parent = Path.GetDirectoryName(folder);
        if (File.Exists(Path.Combine(folder,"tequila.exe")) || File.Exists(Path.Combine(folder,"tequila-native.exe"))) {
            Require(parent != null && File.Exists(Path.Combine(parent,"tequila-launcher.exe")) &&
                File.Exists(Path.Combine(parent,"tequila.exe")), "Choose the Tequila launcher folder above native.");
            return Folder(parent);
        }
        return folder;
    }

    internal static bool InUse(string root, string executable)
    {
        if (String.IsNullOrEmpty(executable)) return true;
        string directory = Path.GetDirectoryName(Path.GetFullPath(executable));
        return root.Equals(directory,IgnoreCase) || Path.Combine(root,"native").Equals(directory,IgnoreCase) ||
            Path.Combine(root,"plugins").Equals(directory,IgnoreCase);
    }

    static void Stopped(string root)
    {
        foreach (string name in Runners.Concat(new[]{"tequila-native", "vodka-native", "hustler", "ViceReport"}))
            foreach (var process in Process.GetProcessesByName(name))
                using (process) {
                    string exe;
                    try {
                        if (process.HasExited) continue;
                        var module = process.MainModule;
                        exe = module == null ? null : module.FileName;
                    } catch (InvalidOperationException) {
                        if (process.HasExited) continue;
                        throw new IOException("Could not check " + name + ". Close it before starting Setup.");
                    } catch (System.ComponentModel.Win32Exception) { exe = null; }
                    if (InUse(root,exe)) throw new IOException("Save your work and close " + name + ".exe before installing.");
                }
    }

    static void CheckRunner(string root)
    {
        Require(Runners.Any(name => File.Exists(Path.Combine(root, name + ".exe"))),
            "Select the main Tequila, Vodka Continued, Vodka or Victory folder with VISE.");
        foreach (string dll in new[] { "vise_core.dll", "xinput1_4.dll" }) {
            string file = Path.Combine(root, dll);
            Plain(file);
            Require(File.Exists(file), "Install or enable VISE in this runner first. Missing " + dll + ".");
        }
        string ini = Path.Combine(root, "vise.ini");
        Plain(ini);
        if (File.Exists(ini)) {
            foreach (var line in File.ReadLines(ini)) {
                var parts = line.Split(';', '#')[0].Split(new[] { '=' }, 2);
                if (parts.Length != 2) continue;
                string key = parts[0].Trim().ToLowerInvariant();
                if (key != "plugins_dir" && key != "scripts_dir") continue;
                string name = key.Split('_')[0];
                string value = parts[1].Trim().Trim('"', '\'').Replace('/', '\\').TrimEnd('\\');
                Require(value.Equals(name, IgnoreCase) || value.Equals(@".\" + name, IgnoreCase),
                    "This runner uses a custom " + key + ". Install manually into the active VISE folders.");
            }
        }
        foreach (string relative in new[] { "plugins", @"plugins\.disabled", @"plugins\disabled" }) {
            string dir = Path.Combine(root, relative);
            Plain(dir);
            if (!Directory.Exists(dir)) continue;
            foreach (string file in Directory.EnumerateFiles(dir)) {
                var name = Path.GetFileName(file);
                if (file.Equals(Path.Combine(root, Radio), IgnoreCase)) continue;
                if (name.Equals("gta6-fm.asi", IgnoreCase) || name.StartsWith("gta6-custom-radio.asi.", IgnoreCase)
                    || (name.StartsWith("gta6-custom-radio", IgnoreCase) && name.EndsWith(".asi", IgnoreCase)))
                    throw new IOException("Found an older, duplicate or disabled plugin. Move it outside the plugins folder, or re-enable your existing copy, then retry.\n" + file);
            }
        }
    }

    static bool IsGuest(string name)
    {
        return name.EndsWith(".pcm", IgnoreCase) &&
            GuestBanks.Any(folder => name.StartsWith(Bank + folder, IgnoreCase));
    }

    static IEnumerable<Change> Inventory(string source, string root, bool installGuest)
    {
        using (var data = Assembly.GetExecutingAssembly().GetManifestResourceStream("inventory.txt"))
        using (var reader = new StreamReader(data, Encoding.UTF8)) {
            string line;
            while ((line = reader.ReadLine()) != null) {
                var row = line.Split('|');
                var name = row[0].Replace('/', '\\');
                string file = Path.Combine(source, name);
                string to = Path.Combine(root, name);
                Plain(file);
                Plain(to);
                Require(!Directory.Exists(to), "A folder is in the way.\n" + to);
                Require(File.Exists(file) && Digest(file) == row[1],
                    "A file is missing or changed. Extract the complete ZIP again.\n" + name);
                string before = File.Exists(to) ? Digest(to) : null;
                if (name.Equals(@"plugins\ViceReport.exe", IgnoreCase))
                    Require(before == null || before == row[1],
                        "A different ViceReport.exe is installed. Keep a backup and move that file outside plugins before updating.");
                if (IsGuest(name)) {
                    if (!installGuest) {
                        // Only park our own recordings. A user edit or custom take
                        // in this slot always stays in place, even on opt-out.
                        if (KnownGuest(name, before, row[1]))
                            yield return new Change { Name = name, Destination = to, Before = before };
                        continue;
                    }
                    Require(before == null || KnownGuest(name, before, row[1]),
                        "A different recording is already in this slot. Keep it by clearing the DJ Nina box, " +
                        "or back up and move the file first.\n" + to);
                }
                if (before != null && (name == @"plugins\gta6-custom-radio\radio.ini" ||
                        name == @"plugins\gta6-custom-radio\music\put your music here.txt")) continue;
                if (before == row[1]) continue;
                yield return new Change { Name = name, Source = file, Destination = to, Before = before, After = row[1] };
            }
        }
    }

    static void Prepare(Change item, string session)
    {
        item.Stage = Path.Combine(session, "pending", item.Name);
        item.Backup = Path.Combine(session, "previous", item.Name);
        if (item.Park) {
            Directory.CreateDirectory(Path.GetDirectoryName(item.Backup));
            return;
        }
        Directory.CreateDirectory(Path.GetDirectoryName(item.Stage));
        File.Copy(item.Source, item.Stage);
        Require(Digest(item.Stage) == item.After, "Staging failed for " + item.Name);
        if (item.Added) return;
        Directory.CreateDirectory(Path.GetDirectoryName(item.Backup));
        File.Copy(item.Destination, item.Backup);
        Require(Digest(item.Backup) == item.Before, "Backup failed for " + item.Name);
    }

    static void Undo(Change item)
    {
        Plain(item.Destination);
        if (item.Park) {
            Plain(item.Backup);
            Require(!File.Exists(item.Destination) && Digest(item.Backup) == item.Before,
                "Guest recording changed after backup.");
            File.Move(item.Backup, item.Destination);
            Require(Digest(item.Destination) == item.Before, "Could not restore " + item.Name);
            return;
        }
        Require(Digest(item.Destination) == item.After, "File changed after installation.");
        if (!item.Added) {
            Plain(item.Backup);
            Require(Digest(item.Backup) == item.Before, "Backup changed.");
            File.Copy(item.Backup, item.Stage);
            File.Replace(item.Stage, item.Destination, null);
            Require(Digest(item.Destination) == item.Before, "Could not restore " + item.Name);
        } else File.Move(item.Destination, item.Stage);
    }

    internal static string Apply(string sourcePath, string runnerPath, Action<int,int> progress, bool installGuest = true)
    {
        string source = Folder(sourcePath), root = RunnerRoot(runnerPath);
        Require(!(root + "\\").StartsWith(source + "\\", IgnoreCase) &&
                !(source + "\\").StartsWith(root + "\\", IgnoreCase),
            "Extract the ZIP to a separate folder outside the runner.");
        Stopped(root);
        CheckRunner(root);
        // Write the executable plugin last, after its content is in place.
        var changes = Inventory(source, root, installGuest).OrderBy(c => c.Name == Radio).ToList();
        if (changes.Count == 0) return null;
        string session = Path.Combine(root, "Vice Air Backups",
            DateTime.Now.ToString("yyyyMMdd-HHmmss") + "-" + Guid.NewGuid().ToString("N").Substring(0, 8));
        Plain(session);
        Require(!Directory.Exists(session), "Backup path already exists. Please retry.");
        foreach (var change in changes) Prepare(change, session);
        File.WriteAllLines(Path.Combine(session, "added.txt"), changes.Where(c => c.Added).Select(c => c.Name));
        File.WriteAllLines(Path.Combine(session, "parked.txt"), changes.Where(c => c.Park).Select(c => c.Name));
        File.WriteAllText(Path.Combine(session, "RESTORE.txt"),
            "Close the game. Move the files named in added.txt out of the runner if unchanged. " +
            "Keep any settings and music you want to save. Copy the contents of previous, if present, " +
            "into the runner folder. The previous folder also contains any guest recordings listed in parked.txt. " +
            "Leave pending files alone. They are temporary staging copies.");
        Stopped(root);
        var written = new Stack<Change>();
        try {
            foreach (var item in changes) {
                if (written.Count % 25 == 0 || item.Name == Radio) Stopped(root);
                Plain(item.Destination);
                if (item.Park) {
                    Plain(item.Backup);
                    Require(Digest(item.Destination) == item.Before, "A guest recording changed. Please retry.");
                    File.Move(item.Destination, item.Backup);
                } else if (item.Added) {
                    Directory.CreateDirectory(Path.GetDirectoryName(item.Destination));
                    File.Move(item.Stage, item.Destination);
                } else {
                    Require(Digest(item.Destination) == item.Before, "A file changed. Close the game and retry.");
                    File.Replace(item.Stage, item.Destination, null);
                }
                written.Push(item);
                if (item.Park)
                    Require(!File.Exists(item.Destination) && Digest(item.Backup) == item.Before,
                        "Backup failed for " + item.Name);
                else Require(Digest(item.Destination) == item.After, "Verification failed for " + item.Name);
                progress(written.Count, changes.Count);
            }
            return session;
        } catch (Exception problem) {
            bool restored = true;
            foreach (var item in written) {
                try { Undo(item); } catch { restored = false; }
            }
            throw new IOException(problem.Message + (restored ? "\nChanges rolled back." :
                "\nRecovery requires attention. See RESTORE.txt in\n" + session), problem);
        }
    }
}
