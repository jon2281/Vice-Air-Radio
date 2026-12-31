// Optional desktop-only setup for the local writer. No installer or model
// starts from the game, opening Studio or opening the settings panel.
using System;
using System.IO;
using System.Net;
using System.Text;
using System.Linq;
using System.Diagnostics;
using System.Threading;
using System.Collections.Generic;
using System.Web.Script.Serialization;

internal static class WriterSetup {
    internal const string Small="qwen3.5:4b", Large="qwen3.8:27b";
    internal const string Site="https://ollama.com/download/windows";
    internal const string InstallArgs="install --exact --id Ollama.Ollama --source winget --scope user --no-upgrade --interactive --disable-interactivity";
    internal static string Winget {get{return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),@"Microsoft\WindowsApps\winget.exe");}}
    internal static string Name(bool large){return large?Large:Small;}
    internal static string Size(bool large){return large?"about 19 GB":"about 4 GB";}
    internal enum Mode { Install, Start, Offline, Download, Ready }
    internal sealed class State {
        internal Mode Mode;
        internal bool Four, Big, Selected;
        internal bool Has(bool large){return large?Big:Four;}
        internal bool Local {get{return Mode==Mode.Download || Mode==Mode.Ready;}}
        internal State Choose(bool large,bool preferExisting){
            Selected=preferExisting&&!Has(large)&&Has(!large)?!large:large;
            if(Local)Mode=Has(Selected)?Mode.Ready:Mode.Download;
            return this;
        }
    }
    // Even an unrelated Ollama installation counts. Offer Start or Check again
    // when a local installation exists but its API is unavailable.
    internal static bool Installed(){
        try{
            foreach(var root in new[]{Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                    Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles)}){
                if(String.IsNullOrWhiteSpace(root))continue;
                foreach(var part in new[]{@"Programs\Ollama\ollama.exe",@"Ollama\ollama.exe"})
                    if(File.Exists(Path.Combine(root,part)))return true;
            }
            foreach(var where in new[]{EnvironmentVariableTarget.Process,EnvironmentVariableTarget.User,EnvironmentVariableTarget.Machine}){
                var configured=Environment.GetEnvironmentVariable("OLLAMA_MODELS",where);
                if(!String.IsNullOrWhiteSpace(configured))return true;
            }
            var home=Environment.GetFolderPath(Environment.SpecialFolder.UserProfile);
            if(!String.IsNullOrEmpty(home)&&Directory.Exists(Path.Combine(home,@".ollama\models\manifests")))return true;
            foreach(string name in new[]{"ollama","ollama app"}){
                var live=Process.GetProcessesByName(name);
                foreach(var p in live)p.Dispose();
                if(live.Length>0)return true;
            }
            string path=Environment.GetEnvironmentVariable("PATH")??"";
            foreach(var p in path.Split(';')){
                var dir=p.Trim().Trim('"');
                if(dir.Length>3 && dir[1]==':' && dir[2]=='\\' &&
                    new DriveInfo(dir[0].ToString()).DriveType==DriveType.Fixed &&
                    File.Exists(Path.Combine(dir,"ollama.exe")))return true;
            }
        }catch{return true;}
        return false;
    }
    static Dictionary<string,object> Parse(string s){
        if(String.IsNullOrWhiteSpace(s)||s.Length>2097152)throw new InvalidDataException();
        var map=new JavaScriptSerializer{MaxJsonLength=2097152, RecursionLimit=16}.DeserializeObject(s) as Dictionary<string,object>;
        if(map==null || map.ContainsKey("error"))throw new InvalidDataException();
        return map;
    }
    static string Field(Dictionary<string,object> map,string key){
        object item;
        return map.TryGetValue(key,out item) && item is string?(string)item:"";
    }
    internal static State Tags(string text,bool preferLarge,bool preferExisting){
        var map=Parse(text);object items;
        if(!map.TryGetValue("models",out items)||!(items is object[]))throw new InvalidDataException();
        var state=new State{Mode=Mode.Download};
        int count=0;
        foreach(var item in (object[])items){
            var m=item as Dictionary<string,object>;
            if(m==null || ++count>4096)throw new InvalidDataException();
            if(!String.IsNullOrEmpty(Field(m,"remote_host")) || !String.IsNullOrEmpty(Field(m,"remote_model")))continue;
            var name=Field(m,"name");
            if(String.IsNullOrEmpty(name))name=Field(m,"model");
            if(name=="")throw new InvalidDataException();
            if(String.Equals(name,Small,StringComparison.OrdinalIgnoreCase))state.Four=true;
            if(String.Equals(name,Large,StringComparison.OrdinalIgnoreCase))state.Big=true;
        }
        return state.Choose(preferLarge,preferExisting);
    }
    internal static HttpWebRequest Request(bool pull){
        var r=(HttpWebRequest)WebRequest.Create(pull?"http://127.0.0.1:11434/api/pull":"http://127.0.0.1:11434/api/tags");
        r.Method=pull?"POST":"GET";r.Proxy=null;r.AllowAutoRedirect=false;r.UseDefaultCredentials=false;
        r.KeepAlive=false;r.Timeout=pull?30000:2300;r.ReadWriteTimeout=pull?90000:2300;
        if(pull)r.ContentType="application/json";
        return r;
    }
    internal static State Unavailable(bool installed,bool conflict,bool large){
        return new State{Mode=conflict?Mode.Offline:(installed?Mode.Start:Mode.Install),Selected=large};
    }
    internal static State Detect(bool large,bool preferExisting){
        try{
            var request=Request(false);
            using(var response=(HttpWebResponse)request.GetResponse()){
                if(response.StatusCode!=HttpStatusCode.OK || response.ContentLength>2097152)throw new InvalidDataException();
                using(var body=response.GetResponseStream())using(var memory=new MemoryStream()){
                    var buf=new byte[8192];int n;
                    var watch=Stopwatch.StartNew();
                    while((n=body.Read(buf,0,buf.Length))!=0){
                        if(memory.Length+n>2097152 || watch.ElapsedMilliseconds>4500)throw new InvalidDataException();
                        memory.Write(buf,0,n);
                    }
                    return Tags(new UTF8Encoding(false,true).GetString(memory.ToArray()),large,preferExisting);
                }
            }
        }catch(WebException w){
            if(w.Response!=null)w.Response.Close();
            bool conflict=w.Status!=WebExceptionStatus.ConnectFailure;
            return Unavailable(Installed(),conflict,large);
        }catch{return Unavailable(true,true,large);}
    }
    internal static byte[] Body(bool large){
        return Encoding.UTF8.GetBytes(new JavaScriptSerializer().Serialize(new{model=Name(large),stream=true}));
    }
    internal static string Progress(string json,out bool success){
        var obj=Parse(json);string stage=Field(obj,"status");
        if(stage=="")throw new InvalidDataException();
        success=stage=="success";
        if(success)return "Checking your new writer…";
        if(stage.StartsWith("verifying",StringComparison.OrdinalIgnoreCase))return "Verifying model files…";
        object a,b;long total,done;
        if(obj.TryGetValue("total",out a)&&obj.TryGetValue("completed",out b)&&
            Int64.TryParse(Convert.ToString(a),out total)&&Int64.TryParse(Convert.ToString(b),out done)&&total>0&&done>=0&&done<=total)
            return String.Format("Downloading a model file  ·  {0:0}%  ·  {1:0.00} of {2:0.00} GB",100.0*done/total,done/1e9,total/1e9);
        return "Ollama is preparing model files…";
    }
    internal static void Monitor(Stream stream,Action<string> show,CancellationToken cancel){
        var buf=new byte[8192];var line=new byte[65536];int used=0;
        var watch=Stopwatch.StartNew();var report=Stopwatch.StartNew();
        var utf8=new UTF8Encoding(false,true);
        while(true){
            cancel.ThrowIfCancellationRequested();
            int n=stream.Read(buf,0,buf.Length);
            if(watch.Elapsed.TotalHours>=3)throw new IOException();
            for(int i=0;i<(n==0?1:n);++i){
                if(n==0||buf[i]==10){
                    if(used==0)continue;
                    bool success;string msg=Progress(utf8.GetString(line,0,used),out success);used=0;
                    if(success||report.ElapsedMilliseconds>250){show(msg);report.Restart();}
                    if(success)return;
                }else if(buf[i]!=13){
                    if(used>=line.Length)throw new InvalidDataException();
                    line[used++]=buf[i];
                }
            }
            if(n==0)throw new EndOfStreamException();
        }
    }
    internal static void Pull(bool large,Action<string> show,CancellationToken cancel){
        cancel.ThrowIfCancellationRequested();
        var s=Detect(large,false);
        if(s.Mode==Mode.Ready)return;
        if(s.Mode!=Mode.Download||JokeWriter.GameRunning())throw new InvalidOperationException();
        var req=Request(true);var data=Body(large);
        req.ContentLength=data.Length;
        using(cancel.Register(req.Abort)){
            cancel.ThrowIfCancellationRequested();
            using(var b=req.GetRequestStream())b.Write(data,0,data.Length);
            using(var response=(HttpWebResponse)req.GetResponse()){
                if(response.StatusCode!=HttpStatusCode.OK)throw new InvalidDataException();
                using(var pipe=response.GetResponseStream())Monitor(pipe,show,cancel);
            }
        }
    }
    internal static bool Install(){
        if(!File.Exists(Winget)||JokeWriter.GameRunning()||Detect(false,true).Mode!=Mode.Install)return false;
        var info=new ProcessStartInfo(Winget,InstallArgs){UseShellExecute=false,CreateNoWindow=true,WorkingDirectory=Environment.GetFolderPath(Environment.SpecialFolder.System)};
        using(var p=Process.Start(info)){
            if(p==null||!p.WaitForExit(20*60*1000))return false;
            return p.ExitCode==0;
        }
    }
    // Register only this copy of Studio with the matching release.
    internal static void Link(string program,string appData){
        string root=Path.GetFullPath(program).TrimEnd(Path.DirectorySeparatorChar);
        string drafts=Path.Combine(root,"drafts");
        string folder=Path.Combine(appData,"ViceAirStudio","R55");
        string file=Path.Combine(folder,"desk.path");
        if(String.IsNullOrWhiteSpace(appData)||!String.Equals(Path.GetFileName(root),"Studio",StringComparison.Ordinal)||
           Path.Combine(drafts,"after-play.txt.0000000000.tmp").Length>=260 ||
           !File.Exists(Path.Combine(root,"studio.json")) || !File.Exists(Path.Combine(root,"ViceAirStudio.exe")))
            throw new InvalidDataException("Keep the extracted Studio folder and its name.");
        Session.CheckLocal(drafts);Session.CheckLocal(file);
        Directory.CreateDirectory(drafts);Directory.CreateDirectory(folder);
        Session.CheckLocal(drafts);Session.CheckLocal(file);
        if(File.Exists(file)){
            if(new FileInfo(file).Length>1040)throw new InvalidDataException();
            if(File.ReadAllBytes(file).SequenceEqual(Encoding.UTF8.GetBytes(root)))return;
        }
        var temp=Path.Combine(folder,Guid.NewGuid().ToString("N")+".tmp");
        using(var stream=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
            var data=Encoding.UTF8.GetBytes(root);stream.Write(data,0,data.Length);stream.Flush(true);
        }
        try{
            if(File.Exists(file))File.Replace(temp,file,null);
            else File.Move(temp,file);
        }finally{if(File.Exists(temp))File.Delete(temp);}
    }
    // Opting in does not enable Draft after play.
    internal static void Enable(string drafts,bool large){
        Session.CheckLocal(drafts);
        var model=Path.Combine(drafts,"large.txt");var flag=Path.Combine(drafts,"enabled.txt");
        Session.CheckLocal(model);Session.CheckLocal(flag);
        if(!Directory.Exists(drafts))throw new DirectoryNotFoundException();
        foreach(var f in new[]{model,flag}){
            if(Directory.Exists(f) || (File.Exists(f) && new FileInfo(f).Length>32))throw new InvalidDataException();
        }
        byte[] saved=File.Exists(model)?File.ReadAllBytes(model):null;
        File.WriteAllText(model,large?"on":"off");
        try{File.WriteAllText(flag,"on");}
        catch{if(saved!=null)File.WriteAllBytes(model,saved);else File.WriteAllText(model,"off");throw;}
    }
}
