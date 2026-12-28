// Vice Air Radio R5.4 · GPL-3.0-or-later
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Linq;
using System.Windows.Forms;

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
        Func<string> without = () => Installer.Apply(payload, root, (n,total) => count=n, false);
        int all = Directory.GetFiles(payload, "*", SearchOption.AllDirectories).Length;
        var guests = new[] {"FennecLocal", "NinaEvents", "NinaFavorites"}
            .SelectMany(dir => Directory.GetFiles(Path.Combine(payload, @"plugins\gta6-custom-radio\dj-r4", dir), "*.pcm"))
            .Select(f => f.Substring(payload.Length+1)).ToArray();
        Verify(guests.Length == 28, "complete guest inventory");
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
        string clean = without();
        Verify(count == all-28 && File.ReadAllLines(Path.Combine(clean,"added.txt")).Length == count, "clean without guest");
        Verify(guests.All(f => !File.Exists(Path.Combine(root,f))), "no guest recordings when unchecked");
        Verify(without() == null, "repeated opt-out");
        Verify(File.Exists(tile) && File.Exists(ini) && File.Exists(plugin), "installed contents");
        Refused(() => Installer.Apply(payload, root, (n,total) => {
            if (n==16) throw new IOException("Simulated interrupted opt-in");
        }), "Changes rolled back");
        Verify(guests.All(f => !File.Exists(Path.Combine(root,f))), "rollback interrupted opt-in");
        string added = apply();
        Verify(count == 28 && File.ReadAllLines(Path.Combine(added,"added.txt")).Length == 28, "opt-in");
        Verify(guests.All(f => File.Exists(Path.Combine(root,f))), "28 guest recordings installed");
        Verify(apply() == null, "idempotence");

        string[] keep = {ini, hint, Path.Combine(path,"vice-air-phone.ini"),
            Path.Combine(path,"vice-air-favorites.tsv"), Path.Combine(path,"vice-air-mix-1.tsv"),
            Path.Combine(path,"vice-air-mix-2.tsv"), Path.Combine(path,"vice-air-mix-3.tsv"),
            Path.Combine(path,@"dj-r4\vice-air-rotation-v1.bin"), Path.Combine(path,@"music\mine.txt")};
        foreach (var f in keep) File.WriteAllText(f, "keep "+f);
        string testGuest = Path.Combine(root, guests[0]);
        string userGuest = Path.Combine(Path.GetDirectoryName(testGuest), "general-150.pcm");
        File.WriteAllText(userGuest, "my extra guest clip");
        File.WriteAllText(testGuest, "my take");
        Refused(() => apply(), "different recording");
        Verify(File.ReadAllText(testGuest)=="my take", "protected existing recording");
        string parked = without();
        Verify(count == 27 && File.ReadAllLines(Path.Combine(parked,"parked.txt")).Length == 27, "only matching files parked");
        Verify(File.ReadAllText(testGuest)=="my take" && File.ReadAllText(userGuest)=="my extra guest clip", "preserve edited clips");
        Verify(guests.Skip(1).All(f => File.Exists(Path.Combine(parked,"previous",f))), "backup of parked recordings");
        File.Move(testGuest, Path.Combine(scratch,"custom-take"));
        Verify(apply()!=null && count==28, "reinstall guest");
        Refused(() => Installer.Apply(payload, root, (n,total) => {
            if (n==12) throw new IOException("Simulated interrupted opt-out");
        }, false), "Changes rolled back");
        Verify(apply()==null, "interrupted opt-out restored all guest hashes");
        Verify(without()!=null && count==28 && without()==null, "park all then repeat");
        Verify(apply()!=null && count==28 && apply()==null, "opt back in");
        Verify(File.ReadAllText(userGuest)=="my extra guest clip", "unrelated audio unchanged");
        Verify(!File.Exists(Path.Combine(path,@"dj-r4\NinaAfterDark.once")), "no preview queue");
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
        // Fresh default install, including the guest pack.
        string standard = Path.Combine(scratch,"default");
        Directory.CreateDirectory(standard);
        foreach (var f in new[] {runner,"vise_core.dll","xinput1_4.dll"}) File.WriteAllText(Path.Combine(standard,f),"fixture");
        Verify(Installer.Apply(payload, standard, (n,total) => count=n)!=null && count==all, "fresh full install");
        Verify(Installer.Apply(payload, standard, delegate{})==null, "fresh full hashes");
    }

    static void CreateHandles(Control control)
    {
        // Create the native controls without opening an installer window.
        var handle = control.Handle;
        foreach (Control child in control.Controls) CreateHandles(child);
    }

    [STAThread]
    static int Main(string[] args)
    {
        try {
            Test(args[0], args[1]);
            if (args.Length > 2) {
                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                using (var view = new SetupWindow()) {
                    view.Controls.OfType<TextBox>().Single().Text = @"D:\Games\Vodka Continued";
                    var box = view.Controls.OfType<Panel>().Single().Controls.OfType<CheckBox>().Single();
                    Verify(box.Checked && box.Enabled, "guest option defaults on");
                    box.Checked = false;
                    Verify(box.Parent.Controls.OfType<Label>().Single().Text.Contains("backup"), "explains opt-out");
                    box.Checked = true;
                    CreateHandles(view);
                    view.PerformLayout();
                    using (var bitmap = new Bitmap(view.Width, view.Height)) {
                        view.DrawToBitmap(bitmap, new Rectangle(Point.Empty, view.Size));
                        var origin = view.PointToScreen(Point.Empty);
                        var client = new Rectangle(origin.X - view.Left, origin.Y - view.Top,
                            view.ClientSize.Width, view.ClientSize.Height);
                        using (var image = bitmap.Clone(client, PixelFormat.Format32bppArgb))
                            image.Save(args[2], ImageFormat.Png);
                    }
                }
            }
            Console.WriteLine("PASS {0} checks covering clean installation, upgrade, preservation, rollback and refusal cases", checks);
            return 0;
        } catch (Exception ex) {
            Console.Error.WriteLine(ex);
            return 1;
        }
    }
}
