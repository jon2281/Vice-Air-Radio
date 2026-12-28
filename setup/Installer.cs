// Vice Air Radio R5.4 · GPL-3.0-or-later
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
    static readonly string[] GuestBanks = { @"FennecLocal\", @"NinaEvents\", @"NinaFavorites\" };
    static readonly string[] Runners = { "vodka-continued", "vodka", "victory" };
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

    static void Stopped()
    {
        foreach (string name in Runners)
            foreach (var process in Process.GetProcessesByName(name))
                using (process)
                    throw new IOException("Save and exit the game before installing. Close " + name + ".exe.");
    }

    static void CheckRunner(string root)
    {
        Require(Runners.Any(name => File.Exists(Path.Combine(root, name + ".exe"))),
            "Select the folder containing vodka-continued.exe, vodka.exe or victory.exe.");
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
                if (IsGuest(name)) {
                    if (!installGuest) {
                        // Only park our own recordings. A user edit or custom take
                        // in this slot always stays in place, even on opt-out.
                        if (before == row[1])
                            yield return new Change { Name = name, Destination = to, Before = before };
                        continue;
                    }
                    Require(before == null || before == row[1],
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
        string source = Folder(sourcePath), root = Folder(runnerPath);
        Require(!(root + "\\").StartsWith(source + "\\", IgnoreCase) &&
                !(source + "\\").StartsWith(root + "\\", IgnoreCase),
            "Extract the ZIP to a separate folder outside the runner.");
        Stopped();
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
        Stopped();
        var written = new Stack<Change>();
        try {
            foreach (var item in changes) {
                if (written.Count % 25 == 0 || item.Name == Radio) Stopped();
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
