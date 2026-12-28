using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;

// Private, read-only R5.3 bookmark reader. Nothing here can start playback.
internal static class Picks {
    const int FileLimit=4194304, MaxRows=10000, MaxField=4096;
    const string Header="source\ttitle\tartist\n";
    static readonly UTF8Encoding Utf8=new UTF8Encoding(false,true);
    static readonly Regex Space=new Regex(@"[\s\p{Cc}\p{Zl}\p{Zp}]+");
    static readonly Regex Invisible=new Regex(@"[\p{Cf}-[\u200C\u200D]]");

    sealed class Track {
        internal string Source,Title,Artist;
    }

    static void Require(bool ok){
        if(!ok)throw new InvalidDataException();
    }

    static string Local(string directory,bool existing){
        Require(!String.IsNullOrWhiteSpace(directory) &&
            Regex.IsMatch(directory,@"^[A-Za-z]:[\\/]") && directory.IndexOf(':',2)<0);
        string path=Path.GetFullPath(directory);
        string root=Path.GetPathRoot(path);
        DriveType drive=new DriveInfo(root).DriveType;
        Require(drive==DriveType.Fixed || drive==DriveType.Removable);
        string dir=root;
        foreach(string component in path.Substring(root.Length).Split('\\')){
            if(component.Length==0)continue;
            Require(component.TrimEnd(' ','.')==component);
            dir=Path.Combine(dir,component);
            try{
                var flags=File.GetAttributes(dir);
                Require((flags&(FileAttributes.ReparsePoint|FileAttributes.Directory))==FileAttributes.Directory);
            }catch(FileNotFoundException){if(existing)throw;break;}
             catch(DirectoryNotFoundException){if(existing)throw;break;}
        }
        return path.TrimEnd('\\')+"\\";
    }

    static string Decode(string field){
        var b=new StringBuilder();
        for(int i=0;i<field.Length;i++){
            char c=field[i];
            Require(c>=32 && c!=127);
            if(c=='\\'){
                Require(++i<field.Length);
                switch(field[i]){
                    case 'n': c='\n'; break;
                    case 'r': c='\r'; break;
                    case 't': c='\t'; break;
                    case '\\':break;
                    case '+':case '-':case '@':case '=':
                        Require(b.Length==0); c=field[i]; break;
                    default:throw new InvalidDataException();
                }
            }
            b.Append(c);
        }
        string value=b.ToString();
        Require(Utf8.GetByteCount(value)<=MaxField);
        return value;
    }

    static string Clean(string value){
        return Space.Replace(Invisible.Replace(value,"")," ").Trim().Normalize(NormalizationForm.FormC);
    }

    // Keep the first (most recently saved) source if a song was saved twice.
    static List<List<Track>> Read(string root){
        string path=Path.Combine(root,"vice-air-favorites.tsv");
        var artists=new List<List<Track>>();
        string text;
        try{
            Require((File.GetAttributes(path)&(FileAttributes.Directory|FileAttributes.ReparsePoint))==0);
            using(var f=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.Read|FileShare.Delete)){
                long n=f.Length;
                Require(n>0 && n<=FileLimit);
                var bytes=new byte[(int)n];
                for(int i=0;i<bytes.Length;){
                    int read=f.Read(bytes,i,bytes.Length-i);
                    Require(read>0); i+=read;
                }
                text=Utf8.GetString(bytes);
            }
        }catch(FileNotFoundException){return artists;}
        Require(text.StartsWith(Header,StringComparison.Ordinal));
        var seen=new HashSet<Tuple<string,string,string>>();
        var unique=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var groups=new Dictionary<string,List<Track>>(StringComparer.OrdinalIgnoreCase);
        for(int pos=Header.Length;pos<text.Length;){
            int end=text.IndexOf('\n',pos);
            Require(end>=pos && end-pos<=MaxField*4+32 && seen.Count<MaxRows);
            string line=text.Substring(pos,end-pos);
            pos=end+1;
            Require(Utf8.GetByteCount(line)<=MaxField*4+32);
            string[] fields=line.Split('\t');
            Require(fields.Length==3 && (fields[0]=="Spotify" || fields[0]=="YouTube Music"));
            string title=Decode(fields[1]),artist=Decode(fields[2]);
            Require(title.Trim(' ','\r','\n','\t').Length>0 && seen.Add(Tuple.Create(fields[0],title,artist)));
            title=Clean(title);artist=Clean(artist);
            if(title.Length==0 || !unique.Add(artist+"\0"+title))continue;
            List<Track> group;
            if(!groups.TryGetValue(artist,out group)){
                group=new List<Track>();
                groups.Add(artist,group);
                artists.Add(group);
            }
            group.Add(new Track{Source=fields[0],Title=title,Artist=artist});
        }
        return artists;
    }

    static List<Track> Order(List<List<Track>> artists){
        int n=Math.Min(8,artists.Count);
        var remaining=new int[n];
        var used=new int[n];
        var selected=new List<Track>();
        int count=0;
        // Round-robin selection, then spread larger groups to avoid adjacent repeats.
        for(int round=0;round<8 && count<8;round++){
            for(int i=0;i<n && count<8;i++){
                if(artists[i].Count>round){remaining[i]++;count++;}
            }
        }
        int prior=-1;
        while(selected.Count<count){
            int next=-1;
            for(int i=0;i<n;i++){
                if(i!=prior && remaining[i]>0 && (next<0 || remaining[i]>remaining[next]))next=i;
            }
            if(next<0)next=prior;
            selected.Add(artists[next][used[next]++]);
            remaining[next]--;
            prior=next;
        }
        return selected;
    }

    internal static string Create(string radioRoot,string draftsFolder){
        try{
            string root=Local(radioRoot,true),folder=Local(draftsFolder,false);
            Require(!folder.StartsWith(root,StringComparison.OrdinalIgnoreCase));
            var tracks=Order(Read(root));
            if(tracks.Count==0)return "Heart a song in Vice Air first, then try again.";
            var body=new StringBuilder("Vice Air  /  Hearted songs\r\nPrivate playlist draft\r\n\r\n");
            for(int i=0;i<tracks.Count;i++){
                Track t=tracks[i];
                body.Append(i+1).Append(". ").Append(t.Title);
                if(t.Artist.Length!=0)body.Append(" — ").Append(t.Artist);
                body.Append("  ·  ").Append(t.Source).Append("\r\n");
            }
            string name="Vice Air Picks "+DateTime.Now.ToString("yyyy-MM-dd HHmmss",CultureInfo.InvariantCulture)
                +"-"+Guid.NewGuid().ToString("N").Substring(0,6)+".txt";
            Directory.CreateDirectory(folder);
            string output=Path.Combine(Local(folder,true),name);
            byte[] data=Utf8.GetBytes(body.ToString());
            using(var f=new FileStream(output,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                f.Write(data,0,data.Length);
                f.Flush(true);
            }
            return "Saved "+tracks.Count+(tracks.Count==1?" hearted song":" hearted songs")+" in "+name;
        }catch(Exception){
            return "Couldn't make a draft. Check the Vice Air and drafts folders, then try again.";
        }
    }
}
