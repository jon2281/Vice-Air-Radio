using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;

internal sealed class Lineup { public List<Clip> clips {get; set;} }
internal sealed class Clip {
    public string id {get;set;}
    public string name {get;set;}
    public string text {get;set;}
    public List<Take> takes {get;set;}
    public override string ToString(){return name;}
}
internal sealed class Take {
    public string name {get;set;}
    public string file {get;set;}
    public string text {get;set;}
}
internal sealed class Choices {
    public Dictionary<string,string> picks {get;set;}
    public Dictionary<string,List<Take>> imports {get;set;}
    public Choices(){
        picks=new Dictionary<string,string>();
        imports=new Dictionary<string,List<Take>>();
    }
}

// Rebuild a minimal WAV before playback or import. Export only the PCM chunk.
internal sealed class Wave {
    internal readonly byte[] Pcm;
    internal double Seconds {get{return Pcm.Length/96000.0;}}
    internal Wave(byte[] data){Pcm=data;}
    internal static Wave ReadPcm(string path){
        var info=new FileInfo(path);
        if(!info.Exists)throw new InvalidDataException("Keep Studio beside the full payload folder.");
        Require(info.Length>9600 && info.Length<=1151040 && info.Length%2==0);
        return new Wave(File.ReadAllBytes(path));
    }
    internal const string Requirements="Use a mono 48 kHz, 16-bit PCM WAV longer than 0.10 s and at most 11.99 s.";
    private static void Require(bool condition){
        if(!condition)throw new InvalidDataException(Requirements);
    }
    internal static Wave Read(string path){
        if(!string.Equals(Path.GetExtension(path),".wav",StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException(Requirements);
        var info=new FileInfo(path);
        if(!info.Exists)throw new FileNotFoundException("WAV missing. Choose another take or import a replacement.");
        Require(info.Length>=44 && info.Length<=8*1024*1024);
        using(var r=new BinaryReader(File.OpenRead(path))){
            var s=r.BaseStream;
            Require(r.ReadUInt32()==0x46464952 && r.ReadUInt32()==s.Length-8 && r.ReadUInt32()==0x45564157);
            bool fmt=false;
            byte[] pcm=null;
            while(s.Position<s.Length){
                Require(s.Length-s.Position>=8);
                var id=r.ReadUInt32();
                var len=r.ReadUInt32();
                long end=s.Position+len+(len&1);
                Require(end<=s.Length);
                if(id==0x20746d66){
                    Require(!fmt && len>=16);
                    ushort code=r.ReadUInt16();
                    Require((code==1||code==65534) && r.ReadUInt16()==1 && r.ReadUInt32()==48000 &&
                        r.ReadUInt32()==96000 && r.ReadUInt16()==2 && r.ReadUInt16()==16);
                    if(code==65534){
                        Require(len>=40 && r.ReadUInt16()==22 && r.ReadUInt16()==16);
                        r.ReadUInt32(); // channel mask
                        Require(new Guid(r.ReadBytes(16))==new Guid("00000001-0000-0010-8000-00aa00389b71"));
                    }
                    fmt=true;
                } else if(id==0x61746164){
                    Require(fmt && pcm==null && len>9600 && len<=1151040 && (len&1)==0);
                    pcm=r.ReadBytes((int)len);
                    Require(pcm.Length==len);
                }
                s.Position=end;
            }
            Require(pcm!=null);
            return new Wave(pcm);
        }
    }
    internal byte[] ToWav(){
        using(var s=new MemoryStream())
        using(var w=new BinaryWriter(s)){
            w.Write(0x46464952); w.Write(Pcm.Length+36); w.Write(0x45564157);
            w.Write(0x20746d66); w.Write(16); w.Write((ushort)1); w.Write((ushort)1);
            w.Write(48000); w.Write(96000); w.Write((ushort)2); w.Write((ushort)16);
            w.Write(0x61746164); w.Write(Pcm.Length); w.Write(Pcm);
            w.Flush();
            return s.ToArray();
        }
    }
}

internal sealed class Session {
    private readonly string root;
    private readonly JavaScriptSerializer json=new JavaScriptSerializer();
    private readonly Choices choices;
    internal readonly List<Clip> Clips;
    internal int ExplicitCount {get{return Clips.Count(HasPick);}}
    internal bool HasRadioBank {get{return Clips.Count==28||Clips.Count==32||HasEncore;}}
    internal bool HasEncore {get{return Clips.Count==64||Clips.Count==96;}}
    internal static string Bank(string id){
        if(id.StartsWith("encore-",StringComparison.Ordinal))return "Encore";
        if(id.StartsWith("bonus-",StringComparison.Ordinal))return "Bonus";
        return "Original";
    }
    internal static string Cue(string id){
        return Bank(id)=="Original"?id:id.Substring(id.IndexOf('-')+1);
    }
    internal static string Category(string id){
        var cue=Cue(id);
        if(cue.StartsWith("rewind-"))return "Rewinds";
        if(cue.StartsWith("news-"))return "After the news";
        if(cue.StartsWith("heart-"))return "Saved songs";
        if(cue.StartsWith("general-"))return "Studio breaks";
        return "Driving & night";
    }
    private bool ValidId(string id){
        if(string.IsNullOrEmpty(id))return false;
        var bank=Bank(id);
        if((bank=="Encore"&&!HasEncore)||(bank=="Bonus"&&Clips.Count!=96))return false;
        var cue=Cue(id);
        return Regex.IsMatch(cue,@"\A(?:general-1(?:0[1-9]|1[0-2])|news-04[1-4])\z")
            ||(Clips.Count==17&&cue=="general-113")
            ||(Clips.Count>=32&&Regex.IsMatch(cue,@"\Arewind-00[1-4]\z"))
            ||(HasRadioBank&&Regex.IsMatch(cue,@"\A(?:general-11[34]|event-(?:001|027|036|070|098)|heart-00[1-4]|night-027)\z"));
    }
    internal int RecordedCount {get{return Clips.Count(c=>c.takes.Count!=0);}}
    internal bool HasGeneral {get{return Clips.Any(c=>c.takes.Count!=0&&c.id.StartsWith("general-",StringComparison.Ordinal));}}
    internal bool HasPick(Clip c){return choices.picks.ContainsKey(c.id);}
    internal static void CheckLocal(string path){
        if(string.IsNullOrEmpty(path) || !Regex.IsMatch(path,@"^[A-Za-z]:[\\/]") ||
            path.IndexOf(':',2)>=0 || new DriveInfo(path[0].ToString()).DriveType==DriveType.Network)
            throw new InvalidDataException("Choose a file on a local drive.");
        string current=Path.GetPathRoot(path);
        foreach(string segment in path.Substring(current.Length).Split('\\','/')){
            if(segment.Length==0)continue;
            current=Path.Combine(current,segment);
            try{
                if((File.GetAttributes(current)&FileAttributes.ReparsePoint)!=0)
                    throw new InvalidDataException("Use local folders without links or cloud placeholders.");
            }catch(FileNotFoundException){break;}
             catch(DirectoryNotFoundException){break;}
        }
    }
    private string Local(string relative){
        if(string.IsNullOrWhiteSpace(relative)||Path.IsPathRooted(relative) || relative.Contains(":") ||
            relative.Split('\\','/').Any(x=>x.Length==0 || x.EndsWith(".") || x.EndsWith(" ") ||
                 x.IndexOfAny(Path.GetInvalidFileNameChars())>=0 || Regex.IsMatch(x,@"^(?:con|prn|aux|nul|com[1-9]|lpt[1-9])(?:\.|$)",RegexOptions.IgnoreCase)))
            throw new InvalidDataException("Studio paths must be relative and stay in this folder.");
        string full=Path.GetFullPath(Path.Combine(root,relative));
        if(!full.StartsWith(root,StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Invalid studio path.");
        CheckLocal(full);
        return full;
    }
    private T Read<T>(string file){
        if(new FileInfo(file).Length>2097152)throw new InvalidDataException("Studio JSON is too large.");
        return json.Deserialize<T>(File.ReadAllText(file,Encoding.UTF8));
    }
    internal Session(string folder){
        root=Path.GetFullPath(folder).TrimEnd('\\')+"\\";
        CheckLocal(root);
        string manifest=Local("studio.json");
        if(!File.Exists(manifest))throw new InvalidDataException("Keep studio.json next to ViceAirStudio.exe in the same local folder.");
        var project=Read<Lineup>(manifest);
        if(project==null||project.clips==null||(project.clips.Count!=16&&project.clips.Count!=17&&project.clips.Count!=28&&project.clips.Count!=32&&project.clips.Count!=64&&project.clips.Count!=96))
            throw new InvalidDataException("Keep the original studio.json beside ViceAirStudio.exe.");
        Clips=project.clips;
        string settings=Local("choices.json");
        choices=File.Exists(settings)?Read<Choices>(settings):new Choices();
        if(choices==null || choices.picks==null || choices.imports==null)
            throw new InvalidDataException("Check choices.json. Your file was left intact.");
        var ids=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach(var c in Clips){
            if(c==null || !ValidId(c.id) ||
                !ids.Add(c.id)||string.IsNullOrWhiteSpace(c.name)||string.IsNullOrWhiteSpace(c.text))
                throw new InvalidDataException("The lineup contains an unexpected slot. Restore studio.json from your ZIP.");
            if(c.takes==null)c.takes=new List<Take>();
            if(HasEncore&&!c.takes.Any(t=>t!=null&&t.file=="radio/"+Slot(c.id)+".pcm"))
                throw new InvalidDataException("Missing the original recording for "+c.name+".");
            List<Take> imports;
            if(choices.imports.TryGetValue(c.id,out imports)){
                if(imports==null || imports.Any(x=>x==null || x.file==null || !x.file.StartsWith("imports/",StringComparison.Ordinal)))
                    throw new InvalidDataException("Check the import paths in choices.json.");
                c.takes.AddRange(imports);
            }
            var paths=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach(var t in c.takes){
                if(HasRadioBank && t!=null && t.file=="radio/"+Slot(c.id)+".pcm" &&
                   !string.IsNullOrWhiteSpace(t.name) && paths.Add(t.file))continue;
                if(t==null || string.IsNullOrWhiteSpace(t.name) || !paths.Add(Local(t.file)) ||
                    !".wav".Equals(Path.GetExtension(t.file),StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Check the take names and WAV paths for "+c.name+".");
            }
        }
    }
    private static string Key(Take t){return t.file.Replace('\\','/');}
    internal Take Selected(Clip c){
        string file;
        // A vanished explicit pick must be corrected, never silently substituted.
        if(choices.picks.TryGetValue(c.id,out file))
            return c.takes.FirstOrDefault(t=>string.Equals(Key(t),file,StringComparison.OrdinalIgnoreCase));
        // User imports never change an existing default just because of the filename.
        return c.takes.FirstOrDefault(t=>!t.file.StartsWith("imports/",StringComparison.OrdinalIgnoreCase)
            && Regex.IsMatch(t.name,@"\bdirected\b",RegexOptions.IgnoreCase))??c.takes.FirstOrDefault();
    }
    private static string Slot(string id){
        if(Bank(id)=="Encore")return "NinaEncore/"+Cue(id);
        if(Bank(id)=="Bonus")return "NinaBonus/"+Cue(id);
        if(id.StartsWith("rewind-",StringComparison.Ordinal))return "NinaRewind/general-"+id.Substring(7);
        if(id.StartsWith("event-"))return "NinaEvents/general-"+id.Substring(6);
        if(id.StartsWith("heart-"))return "NinaFavorites/general-"+id.Substring(6);
        if(id=="night-027")return "NinaEvents/night-027";
        return "FennecLocal/"+id;
    }
    internal Wave Audio(Take t){
        if(t.file.StartsWith("radio/",StringComparison.Ordinal) && t.file.EndsWith(".pcm",StringComparison.Ordinal)){
            if(!Clips.Any(c=>t.file=="radio/"+Slot(c.id)+".pcm"))throw new InvalidDataException("Unknown recording.");
            var path=Path.GetFullPath(Path.Combine(root,@"..\payload\plugins\gta6-custom-radio\dj-r4",t.file.Substring(6)));
            CheckLocal(path);
            return Wave.ReadPcm(path);
        }
        return Wave.Read(Local(t.file));
    }
    private void Save(){
        var path=Local("choices.json");
        var temp=Local("choices-"+Guid.NewGuid().ToString("N")+".tmp");
        try{
            var bytes=Encoding.UTF8.GetBytes(json.Serialize(choices));
            if(bytes.Length>2097152)throw new InvalidDataException("This session has too many imports.");
            using(var stream=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                stream.Write(bytes,0,bytes.Length);
                stream.Flush(true);
            }
            if(File.Exists(path))File.Replace(temp,path,null);
            else File.Move(temp,path);
        }finally{if(File.Exists(temp))File.Delete(temp);}
    }
    internal void Pick(Clip c,Take t){
        if(!Clips.Contains(c)||!c.takes.Contains(t))throw new ArgumentException("Select a take from this break.");
        Audio(t);
        string old;
        bool existed=choices.picks.TryGetValue(c.id,out old);
        choices.picks[c.id]=Key(t);
        try{Save();}
        catch{if(existed)choices.picks[c.id]=old;else choices.picks.Remove(c.id);throw;}
    }
    internal Take Import(Clip c,string source){
        if(!Clips.Contains(c))throw new ArgumentException("Select a break.");
        CheckLocal(source);
        var wav=Wave.Read(source);
        var t=new Take{name="Import · "+Path.GetFileNameWithoutExtension(source),file="imports/"+c.id+"-"+Guid.NewGuid().ToString("N")+".wav"};
        Directory.CreateDirectory(Local("imports"));
        var path=Local(t.file);
        var bytes=wav.ToWav();
        using(var file=new FileStream(path,FileMode.CreateNew,FileAccess.Write,FileShare.None))file.Write(bytes,0,bytes.Length);
        List<Take> list;
        if(!choices.imports.TryGetValue(c.id,out list))choices.imports[c.id]=list=new List<Take>();
        list.Add(t);
        try{Save();}catch{list.Remove(t);File.Delete(path);throw;}
        c.takes.Add(t);
        return t;
    }
    internal string Export(){
        // Skip unrecorded scripts, but never silently drop a user's chosen take.
        var bytes=new Dictionary<string,byte[]>();
        int general=101, news=41;
        foreach(var c in Clips.OrderBy(clip=>clip.id,StringComparer.Ordinal)){
            if(c.takes.Count==0&&!HasPick(c))continue;
            var t=Selected(c);
            if(t==null)throw new InvalidDataException(c.name+" needs a new choice. The previous take is unavailable.");
            // New packs preserve trigger IDs. Earlier projects compact regular and news takes.
            string exportId=HasRadioBank?Slot(c.id):c.id.StartsWith("general-",StringComparison.Ordinal)
                ?"general-"+(general++).ToString("000",System.Globalization.CultureInfo.InvariantCulture)
                :"news-"+(news++).ToString("000",System.Globalization.CultureInfo.InvariantCulture);
            try{bytes.Add(exportId,Audio(t).Pcm);}
            catch(Exception e){throw new InvalidDataException(c.name+" • "+e.Message,e);}
        }
        if(bytes.Count==0)throw new InvalidDataException("Import a WAV for at least one break before saving a set.");
        Directory.CreateDirectory(Local("sets"));
        string nonce=Guid.NewGuid().ToString("N");
        string partial=Local("sets/.saving-"+nonce);
        string target=Local("sets/"+DateTime.Now.ToString("yyyy-MM-dd HHmmss",System.Globalization.CultureInfo.InvariantCulture)+"-"+nonce.Substring(0,6));
        Directory.CreateDirectory(partial);
        var created=new List<string>();
        try{
            foreach(var pair in bytes){
                string path=Local("sets/.saving-"+nonce+"/"+pair.Key+".pcm");
                Directory.CreateDirectory(Path.GetDirectoryName(path));
                using(var file=new FileStream(path,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                    created.Add(path);
                    file.Write(pair.Value,0,pair.Value.Length);
                }
            }
            Directory.Move(partial,target);
            return target;
        }catch{
            foreach(var path in created)if(File.Exists(path))File.Delete(path);
            if(Directory.Exists(partial)){
                foreach(var d in Directory.GetDirectories(partial))if(Directory.GetFileSystemEntries(d).Length==0)Directory.Delete(d);
                if(Directory.GetFileSystemEntries(partial).Length==0)Directory.Delete(partial);
            }
            throw;
        }
    }
}

