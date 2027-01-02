// Vice Air Radio R5.5.1 · GPL-3.0-or-later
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
        var guests = new[] {"FennecLocal", "NinaEvents", "NinaFavorites", "NinaRewind", "NinaBonus", "NinaEncore"}
            .SelectMany(dir => Directory.GetFiles(Path.Combine(payload, @"plugins\gta6-custom-radio\dj-r4", dir), "*.pcm"))
            .Select(f => f.Substring(payload.Length+1)).ToArray();
        Verify(guests.Length == 96, "complete guest inventory");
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
        Verify(count == all-96 && File.ReadAllLines(Path.Combine(clean,"added.txt")).Length == count, "clean without guest");
        Verify(guests.All(f => !File.Exists(Path.Combine(root,f))), "no guest recordings when unchecked");
        Verify(without() == null, "repeated opt-out");
        Verify(File.Exists(tile) && File.Exists(ini) && File.Exists(plugin), "installed contents");
        Refused(() => Installer.Apply(payload, root, (n,total) => {
            if (n==16) throw new IOException("Simulated interrupted opt-in");
        }), "Changes rolled back");
        Verify(guests.All(f => !File.Exists(Path.Combine(root,f))), "rollback interrupted opt-in");
        string added = apply();
        Verify(count == 96 && File.ReadAllLines(Path.Combine(added,"added.txt")).Length == 96, "opt-in");
        Verify(guests.All(f => File.Exists(Path.Combine(root,f))), "96 guest recordings installed");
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
        Verify(count == 95 && File.ReadAllLines(Path.Combine(parked,"parked.txt")).Length == 95, "only matching files parked");
        Verify(File.ReadAllText(testGuest)=="my take" && File.ReadAllText(userGuest)=="my extra guest clip", "preserve edited clips");
        Verify(guests.Skip(1).All(f => File.Exists(Path.Combine(parked,"previous",f))), "backup of parked recordings");
        File.Move(testGuest, Path.Combine(scratch,"custom-take"));
        Verify(apply()!=null && count==96, "reinstall guest");
        Refused(() => Installer.Apply(payload, root, (n,total) => {
            if (n==12) throw new IOException("Simulated interrupted opt-out");
        }, false), "Changes rolled back");
        Verify(apply()==null, "interrupted opt-out restored all guest hashes");
        Verify(without()!=null && count==96 && without()==null, "park all then repeat");
        Verify(apply()!=null && count==96 && apply()==null, "opt back in");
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

    // Use only an extracted copy of the published R5.4 inventory as input.
    // Runner and VISE in this test are text fixtures, never executable files.
    static void UpgradeFrom54(string payload, string scratch, string previous)
    {
        string dir = Path.Combine(scratch, "upgrade from R5.4");
        Directory.CreateDirectory(dir);
        foreach (var f in new[] {"vodka-continued.exe", "vise_core.dll", "xinput1_4.dll"})
            File.WriteAllText(Path.Combine(dir,f),"fixture");
        var baseline = Directory.GetFiles(previous,"*", SearchOption.AllDirectories);
        Verify(baseline.Length == 548,"prior payload");
        foreach (var f in baseline) {
            string dst = Path.Combine(dir,f.Substring(previous.Length+1));
            Directory.CreateDirectory(Path.GetDirectoryName(dst));
            File.Copy(f,dst);
        }
        string bank = @"plugins\gta6-custom-radio\dj-r4\";
        string[] replaced = {@"FennecLocal\news-042.pcm", @"FennecLocal\news-044.pcm",
            @"NinaEvents\general-027.pcm", @"NinaFavorites\general-001.pcm"};
        string[] stay = {@"plugins\gta6-custom-radio\radio.ini", @"plugins\gta6-custom-radio\vice-air-favorites.tsv",
            @"plugins\gta6-custom-radio\streams.txt", @"plugins\gta6-custom-radio\vice-air-mix-2.tsv",
            @"plugins\gta6-custom-radio\vice-air-mix-1.tsv", @"plugins\Rewind.asi", @"plugins\Rewind-settings.ini"};
        foreach (var f in stay) File.WriteAllText(Path.Combine(dir,f), "player fixture " + f);
        var slot = Path.Combine(dir,bank,replaced[0]);
        var first = File.ReadAllBytes(slot);
        var second = File.ReadAllBytes(Path.Combine(dir,bank,replaced[1]));
        Verify(!first.SequenceEqual(second), "different previous recordings");
        File.WriteAllBytes(slot, second);
        Refused(() => Installer.Apply(payload, dir, delegate{}), "different recording");
        Verify(File.ReadAllBytes(slot).SequenceEqual(second), "old hash in wrong slot stays");
        File.WriteAllText(slot, "private edit");
        Refused(() => Installer.Apply(payload, dir, delegate{}), "different recording");
        Verify(File.ReadAllText(slot)=="private edit", "edited old recording stays");
        File.WriteAllBytes(slot, first);
        string plug = @"plugins\gta6-custom-radio.asi";
        var oldPlugin = File.ReadAllBytes(Path.Combine(dir,plug));
        Refused(() => Installer.Apply(payload,dir,(n,total) => {
            if(n==total) throw new IOException("interrupt after last file");
        }), "Changes rolled back");
        Verify(oldPlugin.SequenceEqual(File.ReadAllBytes(Path.Combine(dir,plug))), "radio plugin rolls back");
        Verify(File.ReadAllBytes(Path.Combine(previous,bank,"CREDITS.txt")).SequenceEqual(File.ReadAllBytes(Path.Combine(dir,bank,"CREDITS.txt"))), "prior credits restored");
        foreach (var name in replaced) {
            string f=Path.Combine(bank,name);
            Verify(File.ReadAllBytes(Path.Combine(previous,f)).SequenceEqual(File.ReadAllBytes(Path.Combine(dir,f))),"restore "+name);
        }
        Verify(!Directory.GetFiles(dir,"*.pcm",SearchOption.AllDirectories).Any(f => f.StartsWith(Path.Combine(dir,bank,"NinaEncore"),StringComparison.OrdinalIgnoreCase)), "no new takes left behind");
        int count=0;
        string backup=Installer.Apply(payload,dir,(n,total)=>count=n);
        Verify(!String.IsNullOrEmpty(backup) && count==76,"R5.4 upgrade delta");
        var addedFiles=File.ReadAllLines(Path.Combine(backup,"added.txt"));
        Verify(addedFiles.Length==70 && addedFiles.Count(n=>n.EndsWith(".pcm"))==68,"68 new recordings");
        Verify(addedFiles.Count(n=>n==@"plugins\gta6-custom-radio\tools\Vice Air Sources.exe")==1,"new station editor");
        Verify(File.ReadAllText(Path.Combine(dir,bank,"CREDITS.txt")).Contains("All 96 recordings"),"updated voice credits");
        Verify(File.ReadAllBytes(Path.Combine(previous,bank,"CREDITS.txt")).SequenceEqual(File.ReadAllBytes(Path.Combine(backup,"previous",bank,"CREDITS.txt"))),"original voice credits backed up");
        foreach (var name in replaced) {
            string f=Path.Combine(bank,name);
            Verify(File.ReadAllBytes(Path.Combine(previous,f)).SequenceEqual(File.ReadAllBytes(Path.Combine(backup,"previous",f))),"backup "+name);
            Verify(File.ReadAllBytes(Path.Combine(payload,f)).SequenceEqual(File.ReadAllBytes(Path.Combine(dir,f))),"replace "+name);
        }
        foreach(var f in stay) Verify(File.ReadAllText(Path.Combine(dir,f))=="player fixture "+f,"keep "+f);
        Verify(Installer.Apply(payload,dir,delegate{})==null, "repeat from R5.4");
        foreach (var name in replaced) {
            var f=Path.Combine(bank,name);
            File.Copy(Path.Combine(previous,f),Path.Combine(dir,f),true);
        }
        File.WriteAllText(slot, "private edit");
        string parked=Installer.Apply(payload,dir,delegate{},false);
        Verify(File.ReadAllLines(Path.Combine(parked,"parked.txt")).Length==95, "opt-out handles old and new takes");
        Verify(File.ReadAllText(slot)=="private edit","opt-out keeps player's voice");
        Verify(File.ReadAllBytes(Path.Combine(parked,"previous",bank,replaced[1])).SequenceEqual(second),"opt-out backed up original");
        Verify(Installer.Apply(payload,dir,delegate{},false)==null, "repeat mixed opt-out");
        Console.WriteLine("PASS real R5.4 payload, 68 added, 4 older takes, credits and one ASI upgraded, late rollback, mixed opt-out, private edits preserved");
    }

    static void UpgradeBridge(string payload, string scratch, string previous, string bridge)
    {
        string dir=Path.Combine(scratch,"optional bridge");
        Directory.CreateDirectory(dir);
        foreach (var f in new[] {"vodka-continued.exe", "vise_core.dll", "xinput1_4.dll"})
            File.WriteAllText(Path.Combine(dir,f),"fixture");
        foreach(var folder in new[]{previous,bridge}) {
            foreach(var origin in Directory.GetFiles(folder,"*",SearchOption.AllDirectories)) {
                string name=origin.Substring(folder.Length+1);
                var to=Path.Combine(dir,name);
                Directory.CreateDirectory(Path.GetDirectoryName(to));
                File.Copy(origin,to,true);
            }
        }
        string rev=@"plugins\Rewind.asi";
        var replacements=Directory.GetFiles(bridge,"*.pcm",SearchOption.AllDirectories)
            .Select(f=>f.Substring(bridge.Length+1)).Where(f=>!File.ReadAllBytes(Path.Combine(bridge,f)).SequenceEqual(File.ReadAllBytes(Path.Combine(payload,f)))).ToArray();
        Verify(replacements.Length==7,"all seven optional replacements");
        foreach(var name in replacements) {
            string slot=Path.Combine(dir,name);
            File.WriteAllText(slot,"player recording");
            Refused(()=>Installer.Apply(payload,dir,delegate{}),"different recording");
            Verify(File.ReadAllText(slot)=="player recording","preserve "+name);
            File.Copy(Path.Combine(bridge,name),slot,true);
        }
        Refused(()=>Installer.Apply(payload,dir,(n,total)=>{
            if(n==total)throw new IOException("late bridge interruption");
        }),"Changes rolled back");
        foreach(var name in replacements)
            Verify(File.ReadAllBytes(Path.Combine(bridge,name)).SequenceEqual(File.ReadAllBytes(Path.Combine(dir,name))),"restore "+name);
        int changed=0;
        string backup=Installer.Apply(payload,dir,(n,total)=>changed=n);
        Verify(changed==15 && !String.IsNullOrEmpty(backup),"11 replacements plus current radio ASI, credits, editor and reporter");
        Verify(File.ReadAllLines(Path.Combine(backup,"added.txt")).OrderBy(s=>s,StringComparer.OrdinalIgnoreCase)
            .SequenceEqual(new[]{@"plugins\gta6-custom-radio\tools\Vice Air Sources.exe",@"plugins\ViceReport.exe"}),
            "only editor and reporter, no duplicate audio");
        Verify(File.ReadAllBytes(Path.Combine(dir,rev)).SequenceEqual(File.ReadAllBytes(Path.Combine(bridge,rev))),"Rewind untouched");
        foreach(var name in replacements) {
            Verify(File.ReadAllBytes(Path.Combine(backup,"previous",name)).SequenceEqual(File.ReadAllBytes(Path.Combine(bridge,name))),"backup "+name);
            Verify(File.ReadAllBytes(Path.Combine(payload,name)).SequenceEqual(File.ReadAllBytes(Path.Combine(dir,name))),"replace "+name);
        }
        Verify(Installer.Apply(payload,dir,delegate{})==null,"upgrade from bridge is repeatable");
        foreach(var name in replacements)File.Copy(Path.Combine(bridge,name),Path.Combine(dir,name),true);
        string opt=Installer.Apply(payload,dir,delegate{},false);
        Verify(File.ReadAllLines(Path.Combine(opt,"parked.txt")).Length==96,"mixed version opt-out");
        Verify(Installer.Apply(payload,dir,delegate{},false)==null,"optional bridge opt-out repeated");
        Console.WriteLine("PASS R5.4 with Vice Rewind 5.2 bridge, 11 slot-safe replacements, player edits preserved, Rewind unchanged");
    }

    static void CreateHandles(Control control)
    {
        // Create the native controls without opening an installer window.
        var handle = control.Handle;
        foreach (Control child in control.Controls) CreateHandles(child);
    }

    static void UpgradeEarly55(string payload, string scratch, string prior)
    {
        var root=Path.Combine(scratch, "upgrade from early R5.5");
        Directory.CreateDirectory(root);
        foreach(var f in new[] {"vodka-continued.exe", "vise_core.dll", "xinput1_4.dll"})
            File.WriteAllText(Path.Combine(root,f),"fixture");
        var files=Directory.GetFiles(prior,"*",SearchOption.AllDirectories);
        Verify(files.Length==617,"earlier R5.5 coverage");
        foreach(var origin in files){
            var target=Path.Combine(root,origin.Substring(prior.Length+1));
            Directory.CreateDirectory(Path.GetDirectoryName(target));
            File.Copy(origin,target);
        }
        var personal=new[]{@"plugins\gta6-custom-radio\vice-air-favorites.tsv",
            @"plugins\gta6-custom-radio\radio.ini", @"plugins\Rewind.asi", @"plugins\Rewind-settings.ini"};
        foreach(var file in personal)File.WriteAllText(Path.Combine(root,file),"custom "+file);
        var changes=new[]{@"plugins\gta6-custom-radio.asi", @"plugins\gta6-custom-radio\tools\Vice Air Sources.exe",
                          @"plugins\gta6-custom-radio\dj-r4\CREDITS.txt"};
        int delta=0;
        var backup=Installer.Apply(payload,root,(n,total)=>delta=n);
        Verify(delta==changes.Length+1 && !String.IsNullOrEmpty(backup),"early release delta");
        foreach(var file in changes){
            Verify(File.ReadAllBytes(Path.Combine(payload,file)).SequenceEqual(File.ReadAllBytes(Path.Combine(root,file))),"new "+file);
            Verify(File.ReadAllBytes(Path.Combine(prior,file)).SequenceEqual(File.ReadAllBytes(Path.Combine(backup,"previous",file))),"old "+file);
        }
        Verify(Directory.GetFiles(prior,"*.pcm",SearchOption.AllDirectories).All(f =>
            File.ReadAllBytes(f).SequenceEqual(File.ReadAllBytes(Path.Combine(root,f.Substring(prior.Length+1))))),"all recordings unchanged");
        foreach(var file in personal)Verify(File.ReadAllText(Path.Combine(root,file))=="custom "+file, "keep "+file);
        Verify(Installer.Apply(payload,root,delegate{})==null,"repeat from early release");
        Console.WriteLine("PASS earlier R5.5 to final, all recordings, user data and Rewind preserved");
    }

    static void TestTequila(string payload, string scratch, string previous)
    {
        var root=Path.Combine(scratch, "Tequila test");
        var native=Path.Combine(root,"native");
        var plug=Path.Combine(root,"plugins");
        Directory.CreateDirectory(native);
        Directory.CreateDirectory(plug);
        const string report=@"plugins\ViceReport.exe";
        const string radio=@"plugins\gta6-custom-radio.asi";
        File.WriteAllText(Path.Combine(native,"tequila.exe"),"fixture");
        Refused(()=>Installer.Apply(payload,native,delegate{}),"above native");
        foreach(var name in new[]{"tequila-launcher.exe","tequila.exe","vise_core.dll","xinput1_4.dll"})
            File.WriteAllText(Path.Combine(root,name),"fixture");
        Verify(Installer.RunnerRoot(native)==root && Installer.RunnerRoot(root)==root,"select VISE root");
        foreach(var file in new[]{"tequila.exe",@"native\tequila.exe",@"native\tequila-native.exe",report})
            Verify(Installer.InUse(root,Path.Combine(root,file)),"busy "+file);
        Verify(!Installer.InUse(root,Path.Combine(root+" other","tequila.exe")) && Installer.InUse(root,null),
            "separate runner and unresolved process");
        File.WriteAllText(Path.Combine(root,report),"different helper");
        Refused(()=>Installer.Apply(payload,root,delegate{}),"different ViceReport.exe");
        Verify(!File.Exists(Path.Combine(root,radio))&&File.ReadAllText(Path.Combine(root,report))=="different helper","keep unknown reporter");
        File.Move(Path.Combine(root,report),Path.Combine(root,"other-helper"));
        int count=0;
        if (!String.IsNullOrEmpty(previous)) {
            var files=Directory.GetFiles(previous,"*",SearchOption.AllDirectories);
            Verify(files.Length==617,"stable R5.5 inventory");
            foreach(var f in files){
                var target=Path.Combine(root,f.Substring(previous.Length+1));
                Directory.CreateDirectory(Path.GetDirectoryName(target));
                File.Copy(f,target);
            }
        }
        var personal=new[]{@"plugins\gta6-custom-radio\radio.ini",@"plugins\gta6-custom-radio\vice-air-favorites.tsv",
            @"plugins\Rewind.asi",@"plugins\Rewind-settings.ini",@"data\player\save.dat"};
        foreach(var n in personal){
            Directory.CreateDirectory(Path.GetDirectoryName(Path.Combine(root,n)));
            File.WriteAllText(Path.Combine(root,n),"my "+n);
        }
        Refused(()=>Installer.Apply(payload,native,(n,total)=>{if(n==total)throw new IOException("simulated interruption");}),"Changes rolled back");
        Verify(!File.Exists(Path.Combine(root,report)),"rollback also removes new reporter");
        string backup=Installer.Apply(payload,native,(n,total)=>count=n);
        Verify(!String.IsNullOrEmpty(backup)&&!Directory.Exists(Path.Combine(native,"plugins")),"no nested plugins");
        Verify(File.ReadAllBytes(Path.Combine(root,report)).SequenceEqual(File.ReadAllBytes(Path.Combine(payload,report))),"paired helper");
        if (!String.IsNullOrEmpty(previous)) {
            Verify(count==2 && File.ReadAllLines(Path.Combine(backup,"added.txt")).Single()==report,"stable R5.5 delta");
            Verify(File.ReadAllBytes(Path.Combine(backup,"previous",radio)).SequenceEqual(File.ReadAllBytes(Path.Combine(previous,radio))),"R5.5 backup");
            Verify(Directory.GetFiles(previous,"*.pcm",SearchOption.AllDirectories).All(f =>
                File.ReadAllBytes(f).SequenceEqual(File.ReadAllBytes(Path.Combine(root,f.Substring(previous.Length+1))))),"same audio");
        }
        foreach(var n in personal)Verify(File.ReadAllText(Path.Combine(root,n))=="my "+n,"preserve "+n);
        Verify(Installer.Apply(payload,root,delegate{})==null,"repeat is a no-op");
        File.Move(Path.Combine(root,radio),Path.Combine(root,"saved-radio"));
        count=0;
        Verify(Installer.Apply(payload,root,(n,total)=>count=n)!=null && count==1,"pre-existing Rewind reporter can stay");
        Console.WriteLine("PASS Tequila root, Native selection, shared reporter, settings, rollback, repeat. Previous R5.5 fixture: "+(!String.IsNullOrEmpty(previous)));
    }

    [STAThread]
    static int Main(string[] args)
    {
        try {
            Test(args[0], args[1]);
            TestTequila(args[0],args[1],Environment.GetEnvironmentVariable("VICE_SETUP_TEST_R55"));
            if (args.Length>3) UpgradeFrom54(args[0], args[1], args[3]);
            if (args.Length>4) UpgradeBridge(args[0], args[1], args[3], args[4]);
            if (args.Length>5) UpgradeEarly55(args[0],args[1],args[5]);
            if (args.Length > 2) {
                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                using (var view = new SetupWindow()) {
                    view.Controls.OfType<TextBox>().Single().Text = @"D:\Games\Tequila";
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
