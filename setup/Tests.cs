// Vice Air Radio R5.2.1 · GPL-3.0-or-later
using System;
using System.IO;
using System.Linq;

// No game process or binaries are loaded. All writes are private to this build's scratch folder.
static class TestSetup
{
    static int checks;
    static void Verify(bool ok, string name)
    {
        if (!ok) throw new Exception(name);
        ++checks;
    }

    static void Refused(Action operation, string reason)
    {
        try { operation(); }
        catch (IOException e) {
            Verify(e.Message.Contains(reason), "Unexpected refusal " + e.Message);
            return;
        }
        throw new Exception("Expected refusal " + reason);
    }

    static void Test(string payload, string scratch)
    {
        string root = Path.Combine(scratch, "fixture");
        string plugin = Path.Combine(root, @"plugins\gta6-custom-radio.asi");
        string path = Path.Combine(root, @"plugins\gta6-custom-radio");
        string ini = Path.Combine(path, "radio.ini");
        string hint = Path.Combine(path, @"music\put your music here.txt");
        string menu = Path.Combine(root, "vise.ini");
        string tile = Path.Combine(root, @"scripts\vice-air\vice-air.png");
        const string runner = "vodka-continued.exe";
        Directory.CreateDirectory(root);
        File.WriteAllText(Path.Combine(root,runner),"fixture");
        int count = 0;
        Func<string> apply = () => Installer.Apply(payload, root, (n,total) => count=n);
        Refused(() => apply(), "VISE");
        File.WriteAllText(Path.Combine(root, "vise_core.dll"), "fixture");
        File.WriteAllText(Path.Combine(root, "xinput1_4.dll"), "fixture");
        File.WriteAllText(menu, "[vise]\nplugins_dir=other");
        Refused(() => apply(), "custom plugins_dir");
        File.WriteAllText(menu, "[vise]\nscripts_dir=other");
        Refused(() => apply(), "custom scripts_dir");
        File.WriteAllText(menu, "[vise]\nplugins_dir=plugins\nscripts_dir=./scripts/");
        Directory.CreateDirectory(Path.GetDirectoryName(plugin));
        var legacy = Path.Combine(root, @"plugins\gta6-fm.asi");
        File.WriteAllText(legacy, "fixture");
        Refused(() => apply(), "disabled plugin");
        File.Move(legacy, plugin+".off");
        Refused(() => apply(), "disabled plugin");
        File.Delete(plugin+".off");
        string corrupt = Path.Combine(scratch, "bad");
        Directory.CreateDirectory(Path.Combine(corrupt,"plugins"));
        File.WriteAllText(Path.Combine(corrupt,@"plugins\gta6-custom-radio.asi"), "bad");
        Refused(() => Installer.Apply(corrupt, root, delegate{}), "missing or changed");
        Verify(!File.Exists(plugin), "tampered package blocked before writing");
        string clean = apply();
        Verify(count == 520 && File.ReadAllLines(Path.Combine(clean,"added.txt")).Length == count, "clean install");
        Verify(File.Exists(tile) && File.Exists(ini) && File.Exists(plugin), "installed contents");
        Verify(apply() == null, "idempotence");

        string[] keep = {ini, hint, Path.Combine(path,"vice-air-phone.ini"),
            Path.Combine(path,"vice-air-favorites.tsv"), Path.Combine(path,"vice-air-mix-1.tsv"),
            Path.Combine(path,"vice-air-mix-2.tsv"), Path.Combine(path,"vice-air-mix-3.tsv"),
            Path.Combine(path,@"dj-r4\vice-air-rotation-v1.bin"), Path.Combine(path,@"music\mine.txt")};
        foreach (var f in keep) File.WriteAllText(f, "keep "+f);
        File.WriteAllText(plugin, "old");
        File.Delete(tile);
        Refused(() => Installer.Apply(payload, root, (n,total) => {
            if (n==2) throw new IOException("Simulated interruption");
        }), "Changes rolled back");
        Verify(!File.Exists(tile) && File.ReadAllText(plugin)=="old", "rollback");
        string upgrade = apply();
        Verify(count == 2 && File.ReadAllText(Path.Combine(upgrade,@"previous\plugins\gta6-custom-radio.asi"))=="old", "upgrade backup");
        Verify(File.ReadAllLines(Path.Combine(upgrade,"added.txt")).Single() == @"scripts\vice-air\vice-air.png", "added files");
        foreach (string f in keep) Verify(File.ReadAllText(f)=="keep "+f, "preserve "+f);
        Verify(apply()==null, "repeat upgrade");
    }

    static int Main(string[] args)
    {
        try {
            Test(args[0], args[1]);
            Console.WriteLine("PASS {0} checks covering clean installation, upgrade, preservation, rollback and refusal cases", checks);
            return 0;
        } catch (Exception ex) {
            Console.Error.WriteLine(ex);
            return 1;
        }
    }
}
