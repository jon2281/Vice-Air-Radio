// Vice Air Check. Read-only, no elevation and no plug-in loading.
using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;
[assembly:AssemblyTitle("Vice Air Check")]
[assembly:AssemblyDescription("Check the Vice Air pause menu before updating VISE")]
[assembly:AssemblyProduct("Vice Air Check")]
[assembly:AssemblyVersion("1.0.1.0")]
[assembly:AssemblyFileVersion("1.0.1.0")]

internal static class Check
{
    internal const string Notes = "https://github.com/letilav0/VISE/releases/latest";
    internal const string Guide = "https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/vice-air/docs/pause-row.md";
    const string Api = "https://api.github.com/repos/letilav0/VISE/releases/latest";
    internal const string Radio = "418b1459fec54529f68f4c25a6828d5e16cced237fff77b2faa0aa0723ec6a75";
    internal const string Rewind = "004b960e42886f8d95f2542f5705c98e43bd48dba7b2ac4e9d7bfb1c23c870a7";
    internal const string Radio551 = "b56dd50c13aba3a44093a1207c00dac0db4b981931dc1ea9743193a22fa7d8ba";
    internal const string Rewind531 = "cceae5ada0c42b0a8b1039929bb249869d1eaa83dea4e0d60a09e5c7553ffcd0";
    internal const string Rewind532 = "4ea54134d05f1660f3149ec61b24f5bfb07a53fa91465a31b955c118eb76f40c";
    internal const string Core125 = "ebc290b36971d0106639911d39044f9e478ddee5d05d3ff5a424353c084dd845";
    // The public R5.5 and R5.5.1 menu guard, src/vise_radio_order.hpp. These are exact
    // released core files. A version number alone is insufficient.
    internal static readonly Dictionary<string,string> Supported = new Dictionary<string,string> {
        { "1.1.0", "f4a7cef12fe1a80e9cb891ea060601c2d2c4e4107c10557b3222b7dc42fcf3bc" },
        { "1.2.0", "bbb8b306ed886cd30922f2fbd83bc285bdf7997b7f33a95a947345b541e2b18e" },
        { "1.2.1", "ef2056659feab5996bb1c9841cc847735baa4422e0e71f9a4d4e041b7d3df818" },
        { "1.2.2", "a6651556d28a47e885c646d39a0126f80bf26df468030cbd034b14ec56a455a9" },
    };
    internal sealed class Scan {
        internal string Version, Core, Audio, Replay;
        internal bool RadioRecognized {get {return Audio==Radio || Audio==Radio551;}}
        internal string ReleaseName {get {return Audio==Radio551 ? "R5.5.1" : "R5.5";}}
        internal bool Recognizes(string v){
            return RadioRecognized && v!=null && (Supported.ContainsKey(v) || (v=="1.2.5" && Audio==Radio551));
        }
        internal bool Matched {get {
            string expected;
            if(Version=="1.2.5") return Recognizes(Version) && Core==Core125;
            return RadioRecognized && !String.IsNullOrEmpty(Version) &&
                Supported.TryGetValue(Version,out expected) && Core==expected;
        }}
        internal bool Conflict {get {
            if (String.IsNullOrEmpty(Version) || String.IsNullOrEmpty(Core)) return false;
            string expected;
            if (Version=="1.2.5") return Core!=Core125;
            if (Supported.TryGetValue(Version,out expected)) return expected!=Core;
            return Supported.ContainsValue(Core) || Core==Core125;
        }}
        internal string LoaderText {get {
            if(String.IsNullOrEmpty(Core))return "Core missing";
            if(String.IsNullOrEmpty(Version))return "Check manifest";
            return Version + (Conflict ? "  /  check files" : "");
        }}
        internal string RadioText {get {return RadioRecognized ? ReleaseName+" release" : Audio==null?"Not detected":"Other build";}}
        internal string RewindText {get {return Replay==Rewind532 ? "5.3.2 release" : Replay==Rewind531 ? "5.3.1 release" : Replay==Rewind ? "5.3 release" : Replay==null?"Not detected":"Other build";}}
    }
    static Dictionary<string,object> Parse(string json){
        return new JavaScriptSerializer { MaxJsonLength=1500000,RecursionLimit=30 }
            .Deserialize<Dictionary<string,object>>(json);
    }
    internal static string VersionText(string s){
        return s!=null && Regex.IsMatch(s,@"\A(?:0|[1-9][0-9]{0,3})(?:\.(?:0|[1-9][0-9]{0,3})){2}\z") ? s : null;
    }
    internal static string Release(string json){
        var data=Parse(json);
        var tag=data["tag_name"] as string;
        if(tag==null||!tag.StartsWith("v",StringComparison.Ordinal)||
           !Object.Equals(data["draft"],false)||!Object.Equals(data["prerelease"],false)||
           !Object.Equals(data["html_url"],"https://github.com/letilav0/VISE/releases/tag/"+tag))
            throw new InvalidDataException();
        return VersionText(tag.Substring(1));
    }
    internal static string Latest(){
        try{
            // No account or local scan data is sent. Never use returned URLs for navigation.
            ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
            var req=(HttpWebRequest)WebRequest.Create(Api);
            req.Method="GET";
            req.UserAgent="ViceAirCheck/1.0.1";
            req.Accept="application/vnd.github+json";
            req.AllowAutoRedirect=false;
            req.UseDefaultCredentials=false;
            req.Timeout=req.ReadWriteTimeout=9000;
            using(var response=(HttpWebResponse)req.GetResponse()){
                if(response.StatusCode!=HttpStatusCode.OK||response.ContentLength>1500000)return null;
                using(var sr=new StreamReader(response.GetResponseStream(),Encoding.UTF8)){
                    char[] b=new char[1500001];
                    int n=sr.ReadBlock(b,0,b.Length);
                    return n==b.Length?null:Release(new string(b,0,n));
                }
            }
        }catch{return null;}
    }
    static void Local(string path) {
        if(String.IsNullOrWhiteSpace(path)||!Regex.IsMatch(path,@"^[a-zA-Z]:[\\/]")||
           path.IndexOf(':',2)>=0 || new DriveInfo(path.Substring(0,1)).DriveType==DriveType.Network)
            throw new IOException("Choose a folder on a local drive.");
        string current=Path.GetPathRoot(path);
        foreach(string item in path.Substring(current.Length).Split('\\','/')){
            if(item.Length==0)continue;
            if(item=="."||item=="..")throw new IOException("Choose the launcher folder directly.");
            current=Path.Combine(current,item);
            try{
                if((File.GetAttributes(current)&FileAttributes.ReparsePoint)!=0)
                    throw new IOException("Choose the actual folder instead of a link.");
            }catch(FileNotFoundException){return;}
             catch(DirectoryNotFoundException){return;}
        }
    }
    static string Fingerprint(string file){
        Local(file);
        if(!File.Exists(file))return null;
        using(var stream=new FileStream(file,FileMode.Open,FileAccess.Read,FileShare.Read|FileShare.Delete)){
            if(stream.Length>64*1024*1024)throw new InvalidDataException("Unexpected file size.");
            using(var digest=SHA256.Create())
                return BitConverter.ToString(digest.ComputeHash(stream)).Replace("-","").ToLowerInvariant();
        }
    }
    static string Manifest(string path){
        Local(path);
        if(!File.Exists(path))return null;
        try{
            using(var f=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.Read|FileShare.Delete))
            using(var r=new StreamReader(f)){
                if(f.Length>262144)return null;
                var obj=Parse(r.ReadToEnd());
                if(!Object.Equals(obj["platform"],"windows-x64"))return null;
                return VersionText(obj["version"] as string);
            }
        }catch{return null;}
    }
    internal static Scan Inspect(string path){
        Local(path);
        string root=Path.GetFullPath(path).TrimEnd('\\','/');
        if(root.Length<3 || !Directory.Exists(root))throw new IOException("Choose a launcher folder.");
        if(String.Equals(Path.GetFileName(root),"plugins",StringComparison.OrdinalIgnoreCase))
            root=Path.GetDirectoryName(root);
        var scan=new Scan();
        scan.Version=Manifest(Path.Combine(root,"vise-bundle.json"));
        scan.Core=Fingerprint(Path.Combine(root,"vise_core.dll"));
        scan.Audio=Fingerprint(Path.Combine(root,@"plugins\gta6-custom-radio.asi"));
        scan.Replay=Fingerprint(Path.Combine(root,@"plugins\Rewind.asi"));
        if(scan.Version==null && scan.Core==null && scan.Audio==null && scan.Replay==null)
            throw new IOException("Select the folder that contains VISE and plugins.");
        return scan;
    }
    internal static string Advice(Scan s,string latest) {
        if(s==null)return "Choose the folder containing vise_core.dll and plugins. You can also drop that folder here.";
        if(s.Conflict)return "The VISE core and its version record disagree. Check the launcher folder and use the official Manager to review the installation.";
        if(s.Core==null || String.IsNullOrEmpty(s.Version))return "The core or the Windows version record is missing or unreadable. Check this copy in VISE Manager.";
        if(s.Audio==null)return "Vice Air is optional. The checker found no active radio file in plugins. Check your selected mod profile if you expected one.";
        if(!s.RadioRecognized)return "This radio differs from the known public files. Check its own release notes for menu support. A custom build can work.";
        if(!s.Matched)return s.ReleaseName+" does not recognize this core for the pause menu. Try F7 for radio settings. Check the guide before changing VISE.";
        if(String.IsNullOrEmpty(latest))return "The installed core matches the "+s.ReleaseName+" pause menu list. GitHub is unavailable. Check again before updating.";
        if(new Version(latest)>new Version(s.Version) && !s.Recognizes(latest))
            return s.ReleaseName+" may lose the pause menu on VISE "+latest+". Check the guide before updating. You can try F7 if the menu disappears.";
        if(new Version(latest)>new Version(s.Version))
            return "Your current files match. The "+s.ReleaseName+" menu list includes VISE "+latest+". Back up your profile and recheck the files after updating.";
        if(new Version(latest)<new Version(s.Version))
            return "Your files match. The installed version is newer than the version GitHub reports. Check the official release page.";
        return "Your core matches the "+s.ReleaseName+" pause menu list and the latest VISE version. Confirm Custom Radio Settings under Pause in game.";
    }
}
