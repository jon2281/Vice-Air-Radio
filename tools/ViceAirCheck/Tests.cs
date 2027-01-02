using System;
using System.Linq;
using System.IO;
using System.Drawing;
using System.Windows.Forms;
using System.Drawing.Imaging;

internal static class Tests {
    static int n;
    static void Expect(bool pass,string what){if(!pass)throw new Exception(what);n++;}
    static bool Reject(string path){try{Check.Inspect(path);return false;}catch(IOException){return true;}}
    static void Unit(){
        foreach(var pair in Check.Supported) {
            var good=new Check.Scan{Version=pair.Key,Audio=Check.Radio,Replay=Check.Rewind,Core=pair.Value};
            Expect(good.Matched&&!good.Conflict,"Known core");
            Expect(Check.Advice(good,"1.2.5").Contains("may lose"),"Pending update");
            good.Core="altered";
            Expect(!good.Matched&&good.Conflict,"Different core");
        }
        var s=new Check.Scan{Version="1.2.5",Core=Check.Core125,Audio=Check.Radio};
        Expect(!s.Matched&&!s.Conflict&&Check.Advice(s,null).Contains("F7"),"Menu fallback");
        s.Audio=Check.Radio551;
        s.Replay=Check.Rewind532;
        Expect(s.Matched&&!s.Conflict && s.RadioText=="R5.5.1 release","R5.5.1 and 1.2.5");
        Expect(s.RewindText=="5.3.2 release","Rewind 5.3.2");
        s.Replay=Check.Rewind531;
        Expect(s.RewindText=="5.3.1 release","Rewind 5.3.1");
        Expect(Check.Advice(s,"1.2.5").Contains("latest"),"Current combination");
        Expect(Check.Advice(s,"1.2.6").Contains("may lose"),"Future release");
        s.Core="other";
        Expect(!s.Matched&&s.Conflict,"Reject wrong core");
        s.Core=Check.Core125;
        foreach(var pair in Check.Supported) {
            var other=new Check.Scan{Version=pair.Key,Audio=Check.Radio551,Core=pair.Value};
            Expect(other.Matched&&!other.Conflict,"R5.5.1 on earlier supported VISE");
            Expect(Check.Advice(other,"1.2.5").Contains("includes"),"Allowed update");
        }
        s.Audio=null;
        Expect(!s.RadioRecognized&&s.RadioText=="Not detected","No radio");
        s.Audio="different";
        Expect(!s.RadioRecognized&&Check.Advice(s,null).Contains("own release"),"Custom radio");
        s.Version=null;Expect(!s.Matched,"Missing version");
        s.Version="2.0.0";Expect(s.Conflict,"Core mismatch");
        foreach(var bad in new[]{"v1.2.5","1.02.3","1.2.","1.2.5-beta","1.2.50000","1.2.5\n",null})
            Expect(Check.VersionText(bad)==null,"Version filter");
        Expect(Reject(@"\\server\share"),"Network path");
        Expect(Reject("relative"),"Relative path");
        var json="{\"tag_name\":\"v1.2.5\",\"html_url\":\"https://github.com/letilav0/VISE/releases/tag/v1.2.5\",\"draft\":false,\"prerelease\":false}";
        Expect(Check.Release(json)=="1.2.5","Stable");
        foreach(string error in new[]{json.Replace("false","true"),json.Replace("github.com","example.org"),"{}"}){
            bool ok=false;
            try{ok=Check.Release(error)==null;}catch{ok=true;}
            Expect(ok,"Reject untrusted metadata");
        }
        var older=new Check.Scan{Version="1.2.2",Core=Check.Supported["1.2.2"],Audio=Check.Radio};
        Expect(Check.Advice(older,null).Contains("unavailable"),"Offline");
        Expect(Check.Advice(older,"1.2.2").Contains("latest"),"Up to date");
        Expect(Check.Advice(older,"1.2.1").Contains("newer"),"Newer installed");
        Expect(Reject(Path.GetTempPath()+"No-VISE-"+Guid.NewGuid().ToString("N")),"Missing folder");
    }
    [STAThread]
    public static void Main(string[] a) {
        Unit();
        // With five arguments, check two unpacked ZIPs, local VISE files,
        // and a previous release. Render a deterministic example offline.
        if(a.Length==5) {
            var r=Check.Inspect(a[2]);
            Expect(r.Version=="1.2.5" && r.Core==Check.Core125 && !r.Conflict,"Known VISE");
            r.Audio=Check.Inspect(a[0]).Audio;
            r.Replay=Check.Inspect(a[1]).Replay;
            Expect(r.Audio==Check.Radio551 && r.Matched,"Shipped radio");
            Expect(r.Replay==Check.Rewind532,"Shipped Rewind");
            Expect(Check.Inspect(Path.Combine(a[0],"plugins")).Audio==r.Audio,"Select plugins");
            Expect(Check.Inspect(a[3]).Audio==Check.Radio,"Older ZIP");
            string ver="1.2.5";
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            using(var form=new Window()) {
                form.ShowInTaskbar=false;
                form.Opacity=0;
                form.StartPosition=FormStartPosition.Manual;
                form.Location=new Point(-28000,-28000);
                form.Show();
                form.ShowResult(@"Example launcher\plugins",r,ver);
                form.CreateControl();
                form.PerformLayout();
                using(var shot=new Bitmap(form.ClientSize.Width,form.ClientSize.Height)) {
                    using(var full=new Bitmap(form.Width,form.Height)){
                        form.DrawToBitmap(full,form.BoundsAtOrigin());
                        var point=form.PointToScreen(Point.Empty);
                        using(var g=Graphics.FromImage(shot))g.DrawImageUnscaled(full,form.Left-point.X,form.Top-point.Y);
                    }
                    shot.Save(Path.Combine(a[4],"example.png"),ImageFormat.Png);
                }
                Expect(form.Controls.OfType<Label>().Any(l=>l.Text.Contains("Current menu files match")),"Current");
                form.ShowResult("Example",r,"1.2.6");
                Expect(form.Controls.OfType<Label>().Any(l=>l.Text.Contains("Review the update first")),"Warning in UI");
                form.ShowResult("Example",null,null);
                Expect(form.Controls.OfType<Label>().Any(l=>l.Text=="Check the folder"),"Reset after bad choice");
            }
        }
        Console.WriteLine(n+" checks passed.");
    }
    static Rectangle BoundsAtOrigin(this Form f){return new Rectangle(Point.Empty,f.Size);}
}
