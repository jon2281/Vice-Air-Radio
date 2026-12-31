using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Threading;

// This observer belongs to Studio, so the desk can be closed during play.
// Only named themes cross the boundary to the writer. No log lines are kept.
internal sealed class SessionIdeas : IDisposable {
    internal sealed class Game {
        internal int Id;
        internal DateTime Start;
        internal string File;
    }
    static Game Running(){
        var live=Process.GetProcessesByName("vodka-continued");
        try{
            if(live.Length==0)return null;
            if(live.Length!=1)throw new InvalidOperationException();
            var p=live[0];
            string exe=p.MainModule.FileName;
            if(!String.Equals(Path.GetFileName(exe),"vodka-continued.exe",StringComparison.OrdinalIgnoreCase))
                throw new InvalidOperationException();
            string log=Path.Combine(Path.GetDirectoryName(exe),@"plugins\gta6-custom-radio\radio.log");
            Session.CheckLocal(log);
            return new Game{Id=p.Id,Start=p.StartTime.ToUniversalTime(),File=log};
        }finally{foreach(var p in live)p.Dispose();}
    }
    static readonly Regex take=new Regex(@"^vice-air: Nina ([a-z]+-\d{3}) (?:Encore|Bonus|Original) started$");
    static readonly Regex report=new Regex(@"^vice-air: (?:Custom|station|Spotify|YouTube Music) local report ([1-9]|[12]\d|30), voice [0123]$");
    internal static string Theme(string line){
        if(line.Length>550 || !Regex.IsMatch(line,@"^\[\d\d:\d\d:\d\d\] "))return null;
        string s=line.Substring(11);
        var m=take.Match(s);
        if(m.Success){
            string cue=m.Groups[1].Value;
            switch(cue){
                case "event-001":return "weather";
                case "night-027":case "event-027":return "night";
                case "event-036":return "speed";
                case "event-070":return "engine";
                case "event-098":return "stars";
            }
            if(Regex.IsMatch(cue,@"^news-04[1-4]$"))return "news";
            if(Regex.IsMatch(cue,@"^rewind-00[1-4]$"))return "rewind";
            if(Regex.IsMatch(cue,@"^heart-00[1-4]$"))return "heart";
            if(Regex.IsMatch(cue,@"^general-1(0[1-9]|1[0-4])$"))return "general";
        }
        // A phone Next press is a theme for later writing only. It
        // never asserts that the player successfully changed the track.
        if(s=="vice-phone: next track" || s=="custom-radio: next track" ||
           Regex.IsMatch(s,@"^custom-radio: next track \(your station [^()\r\n]{1,120}\)$"))return "skip";
        // The home row logs a request and then an accepted vice-phone event.
        // Count the latter only. Never send a station name to the writer.
        m=report.Match(s);
        if(m.Success){
            switch(m.Groups[1].Value){
                case "4":case "18":return "night";
                case "5":case "6":case "7":case "19":case "20":case "21":return "weather";
                case "13":case "24":return "stars";
                default:return "general";
            }
        }
        if(Regex.IsMatch(s,@"^tenet: #\d+ start, "))return "rewind";
        if(Regex.IsMatch(s,@"^break: the news [0-9a-f]{8}, "))return "news";
        if(Regex.IsMatch(s,@"^vice-air: DJ Nina After dark started [1-4]/4 - "))return "general";
        return null;
    }
    // Read only newly appended complete lines. Never open a rotated log.
    internal sealed class Watch {
        readonly DateTime since;
        readonly Dictionary<string,int> counts=new Dictionary<string,int>();
        readonly Dictionary<string,int> fallback=new Dictionary<string,int>();
        Game game;
        long offset;
        int missing;
        int newsPhase;
        // A search can end in a missed report or an advert. A candidate alone
        // isn't evidence of a complete break and handoff to the music mixer.
        string Observe(string line){
            if(!Regex.IsMatch(line,@"^\[\d\d:\d\d:\d\d\] break: "))return Theme(line);
            string s=line.Substring(11);
            if(Regex.IsMatch(s,@"^break: news candidate [0-9a-f]{8}, [0-9]+ s, after ")){newsPhase=1;return null;}
            if(newsPhase==1 && Regex.IsMatch(s,@"^break: over after [0-9]+\.[0-9] s$")){newsPhase=2;return null;}
            bool complete=newsPhase==2 && Regex.IsMatch(s,@"^break: back to your music after [0-9]+\.[0-9] s \(mixer confirmed\)$");
            newsPhase=0;
            return complete?"news":Theme(line);
        }
        internal Watch(DateTime start){since=start;}
        void Read(){
            Session.CheckLocal(game.File);
            if(!File.Exists(game.File))return;
            using(var f=new FileStream(game.File,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
                long end=f.Length;
                if(File.GetLastWriteTimeUtc(game.File)<game.Start){offset=0;return;}
                if(offset>end){offset=0;counts.Clear();fallback.Clear();newsPhase=0;}
                // Limit work on malformed or unusually busy logs to 64 KiB per tick.
                bool skip=end-offset>65536;
                if(skip){offset=end-65536;newsPhase=0;}
                f.Position=offset;
                byte[] bytes=new byte[(int)(end-offset)];
                int n=f.Read(bytes,0,bytes.Length),begin=0;
                for(int i=0;i<n;i++){
                    if(bytes[i]!=10)continue;
                    if(!skip && i-begin<=550){
                        string line=Encoding.ASCII.GetString(bytes,begin,i-begin).TrimEnd('\r');
                        string topic=Observe(line);
                        if(topic!=null){
                            // The player can also log a game event before the same Nina break.
                            string marker=line.Substring(11);
                            var tally=marker.StartsWith("tenet: #")||marker.StartsWith("break: ") ? fallback:counts;
                            int old;tally.TryGetValue(topic,out old);tally[topic]=old+1;
                        }
                    }
                    begin=i+1;skip=false;
                }
                offset+=begin;
            }
        }
        internal string Poll(Game current,bool defer){
            if(current!=null){
                missing=0;
                if(game==null || current.Id!=game.Id || current.Start!=game.Start){
                    game=current;counts.Clear();fallback.Clear();newsPhase=0;offset=0;
                    Session.CheckLocal(game.File);
                    // If joining a running game, ignore the whole existing log.
                    if(game.Start<since && File.Exists(game.File))offset=new FileInfo(game.File).Length;
                }
                Read();return null;
            }
            if(game==null || ++missing<2 || defer)return null;
            try{
                Read();
                foreach(var kv in fallback){
                    int old;counts.TryGetValue(kv.Key,out old);counts[kv.Key]=Math.Max(old,kv.Value);
                }
                return counts.OrderByDescending(k=>k.Value).ThenBy(k=>k.Key=="general"?2:k.Key=="rewind"?0:1)
                    .ThenBy(k=>k.Key,StringComparer.Ordinal).Select(k=>k.Key).FirstOrDefault();
            }finally{game=null;counts.Clear();fallback.Clear();newsPhase=0;offset=0;missing=0;}
        }
    }
    readonly string dir,pref,ai,inbox;
    readonly Func<Game> probe;
    readonly Func<string,string[]> writer;
    readonly HashSet<string> known;
    readonly List<string> recorded;
    readonly DispatcherTimer timer=new DispatcherTimer{Interval=TimeSpan.FromSeconds(5)};
    Watch watch;
    bool polling,started;
    int lastOptions=-1;
    internal bool ManualBusy;
    internal bool Writing {get;private set;}
    internal bool Enabled {get{return watch!=null;}}
    internal string Note {get;private set;}
    internal event Action Changed;
    void Say(string s){Note=s;if(Changed!=null)Changed();}
    static string Key(string s){return Regex.Replace(s.ToLowerInvariant(),"[^a-z0-9]","");}
    static bool Valid(string s){
        if(string.IsNullOrWhiteSpace(s)||s.Length>185||Regex.IsMatch(s,@"[\[\]<>\p{C}]")||Key(s).Length<5)return false;
        int words=Regex.Matches(s,@"\S+").Count;
        return words>=4&&words<=24;
    }
    internal SessionIdeas(string root,IEnumerable<string> scripts,Func<Game> source=null,Func<string,string[]> write=null){
        dir=Path.Combine(root,"drafts");ai=Path.Combine(dir,"enabled.txt");
        pref=Path.Combine(dir,"after-play.txt");inbox=Path.Combine(dir,"inbox.json");
        probe=source??Running;writer=write;
        recorded=scripts.Where(s=>!string.IsNullOrWhiteSpace(s)).ToList();
        known=new HashSet<string>(recorded.Select(Key));
        timer.Tick+=(s,e)=>Tick();
    }
    bool On(string path){Session.CheckLocal(path);return File.Exists(path)&&new FileInfo(path).Length<16&&File.ReadAllText(path).Trim()=="on";}
    // Three local flags are the whole settings bridge. Opening the Desk
    // never starts a model. With drafting off there is no game/log probe.
    internal void SyncPreferences(){
        if(!started)return;
        try{
            bool local=On(ai),after=local&&On(pref);
            int bits=(local?1:0)|(after?2:0)|(On(Path.Combine(dir,"large.txt"))?4:0);
            if(bits==lastOptions)return;
            int before=lastOptions;
            lastOptions=bits;
            if(!after)watch=null;
            else if(watch==null)watch=new Watch(DateTime.UtcNow);
            if(after)Say("After play is on. Leave Studio open through game exit.");
            else if(before!=-1)Say(local?"After play is off. Your inbox stays available.":"Local AI is off. Recorded breaks still play.");
        }catch{
            watch=null;
            if(lastOptions!=-2){lastOptions=-2;Say("Check the AI Desk settings. Drafting is paused.");}
        }
    }
    internal void Start(){
        started=true;
        SyncPreferences();
        timer.Start();
    }
    internal void Toggle(bool enabled){
        Session.CheckLocal(pref);
        if(enabled&&!On(ai))throw new InvalidOperationException("Enable local AI first.");
        Directory.CreateDirectory(dir);
        File.WriteAllText(pref,enabled?"on":"off");
        lastOptions=-1;
        Start();
        if(!enabled)Say("After play is off. Your inbox stays available.");
    }
    public void Dispose(){started=false;timer.Stop();watch=null;lastOptions=-1;}
    List<string> Load(string path){
        Session.CheckLocal(path);
        if(!File.Exists(path))return new List<string>();
        if(new FileInfo(path).Length>1048576)throw new InvalidDataException();
        return new JavaScriptSerializer().Deserialize<List<string>>(File.ReadAllText(path))??new List<string>();
    }
    internal List<string> Inbox(){return Load(inbox).Where(Valid).Take(24).ToList();}
    internal int Save(IEnumerable<string> batch){
        var old=Inbox();
        var seen=new HashSet<string>(known);
        var earlier=recorded.Concat(old).Concat(Load(Path.Combine(dir,"scripts.json")).Where(Valid)).ToList();
        foreach(string s in earlier)seen.Add(Key(s));
        var fresh=new List<string>();
        foreach(var s in batch.Where(Valid).Select(s=>s.Trim())){
            if(!seen.Add(Key(s))||earlier.Any(p=>JokeWriter.SameDraft(s,p)))continue;
            fresh.Add(s);earlier.Add(s);
            if(fresh.Count==3)break;
        }
        if(fresh.Count==0)return 0;
        string temp=inbox+"."+Guid.NewGuid().ToString("N");
        try{
            File.WriteAllText(temp,new JavaScriptSerializer().Serialize(fresh.Concat(old).Take(24).ToArray()),new UTF8Encoding(false));
            if(File.Exists(inbox))File.Replace(temp,inbox,null);else File.Move(temp,inbox);
        }finally{if(File.Exists(temp))File.Delete(temp);}
        return fresh.Count;
    }
    internal int Generate(string theme){
        if(!Enabled || !JokeWriter.Theme(theme) ||
           !On(ai) || !On(pref) || probe()!=null)return -1;
        var chosen=writer!=null?writer(theme):JokeWriter.Generate(theme,
            recorded.Concat(Inbox()).Concat(Load(Path.Combine(dir,"scripts.json")).Where(Valid)));
        if(!Enabled || !On(ai) || !On(pref) || probe()!=null)return -1;
        return Save(chosen);
    }
    async void Tick(){await CheckOnce();}
    internal async Task CheckOnce(){
        if(polling||!started)return;
        SyncPreferences();
        if(watch==null)return;
        polling=true;
        var active=watch;
        try{
            bool wait=ManualBusy;
            string theme=await Task.Run(()=>active.Poll(probe(),wait));
            if(active!=watch || theme==null)return;
            if(ManualBusy){Say("Skipped after-play drafts while another job was running.");return;}
            Writing=true;Say("Writing after-play ideas locally · "+theme);
            int n=await Task.Run(()=>Generate(theme));
            if(active!=watch)return;
            Writing=false;
            Say(n<0?"Skipped after-play writing. Check local AI or wait for game exit.":n==0?
                "No new suggestions this time. Your inbox is unchanged.":
                n+(n==1?" new idea":" new ideas")+" in Inbox · "+theme+" · review before use.");
        }catch{
            if(active==watch){
                // Ambiguous processes or an unreadable file must not look like an exit.
                if(!Writing)watch=new Watch(DateTime.UtcNow);
                Writing=false;
                Say("Could not finish after-play checks. Check the radio log and local Ollama. Saved scripts are unchanged.");
            }
        }finally{Writing=false;polling=false;}
    }
}
