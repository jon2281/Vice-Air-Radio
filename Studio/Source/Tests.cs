using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Web.Script.Serialization;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;

internal static class Tests {
    private sealed class Probe:IAudio {
        internal int Plays,Stops;
        internal byte Last;
        public void Play(Wave wav){Plays++;Last=wav.Pcm[0];}
        public void Stop(){Stops++;}
    }
    private sealed class TestReader:IScriptReader {
        internal string Text;
        internal int Stops;
        internal Action<bool> Finish;
        public void Read(string text,Action<bool> completed){Text=text;Finish=completed;}
        public void Stop(){Stops++;}
    }
    private static int count;
    private static void Check(bool ok,string label){
        if(!ok)throw new Exception(label);
        count++;
    }
    private static void Reject(Action act,string label){
        try{act();}
        catch(InvalidDataException){count++;return;}
        throw new Exception("Failed to reject "+label);
    }
    private static byte[] Wav(int marker,int size=38400,int rate=48000,ushort bits=16,ushort channels=1,ushort type=1,bool metadata=false){
        using(var s=new MemoryStream())
        using(var w=new BinaryWriter(s)){
            w.Write(0x46464952);w.Write(size+36+(metadata?12:0));w.Write(0x45564157);
            w.Write(0x20746d66);w.Write(16);w.Write(type);w.Write(channels);
            w.Write(rate);w.Write(rate*2);w.Write((ushort)2);w.Write(bits);
            if(metadata){w.Write(0x4B4E554A);w.Write(3);w.Write(0);}
            w.Write(0x61746164);w.Write(size);w.Write((byte)marker);w.Write(new byte[size-1]);
            w.Flush();return s.ToArray();
        }
    }
    private static void Press(Button button){button.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));}
    private static Button Row(Window v,int number,bool choose){
        var panel=(StackPanel)v.FindName("Takes");
        return (Button)((DockPanel)((Border)panel.Children[number]).Child).Children[choose?0:1];
    }
    private static void Render(Window view,int width,int height,bool empty=false){
        var content=(FrameworkElement)view.Content;
        content.Measure(new Size(width,height));
        content.Arrange(new Rect(0,0,width,height));
        content.UpdateLayout();
        var bitmap=new RenderTargetBitmap(width,height,96,96,PixelFormats.Pbgra32);
        bitmap.Render(content);
        var enc=new PngBitmapEncoder();
        enc.Frames.Add(BitmapFrame.Create(bitmap));
        using(var file=File.Create(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,(empty?"scripts-":"recordings-")+width+".png")))enc.Save(file);
        Check(((Button)view.FindName("Export")).ActualWidth>80,"Save set visible");
        if(!empty)Check(Row(view,0,false).ActualWidth>70,"Listen button visible");
        Check(((Button)view.FindName("Read")).ActualWidth>80,"Read button visible");
        Check(((Button)view.FindName("Import")).ActualWidth>80,"Import button visible");
    }
    private static string Id(int i){
        return i<12?"general-"+(101+i):"news-0"+(41+i-12);
    }
    private static void Scripts(string root){
        Directory.CreateDirectory(root);
        var serializer=new JavaScriptSerializer();
        var data=new Lineup{clips=new List<Clip>()};
        string[] titles={"Night shift","Open windows","The last bus","Lost and found","Meet me at eight","An extra coffee","Weather on the hour","Late checkout","Clear skies","Another red light","Roadside flowers","A song for the crew","The headlines","After the bulletin","Back to the studio","Evening update"};
        for(int i=0;i<16;i++)data.clips.Add(new Clip{id=Id(i),name=titles[i],text=i==0?
            "The bakery across the street just switched its lights on. If you’re still on the road, you and I have made it to breakfast. This is Vice Air.":
            "You’re listening to Vice Air. Here’s another one for everyone working late.",takes=i==1?null:new List<Take>()});
        string json=Path.Combine(root,"studio.json");
        File.WriteAllText(json,serializer.Serialize(data));
        var session=new Session(root);
        var reader=new TestReader();var probe=new Probe();
        var ui=new Studio(session,probe,reader);var v=ui.View;
        var read=(Button)v.FindName("Read");var stop=(Button)v.FindName("Stop");
        var save=(Button)v.FindName("Export");var note=(TextBlock)v.FindName("Status");
        Check(!save.IsEnabled && !stop.IsEnabled && read.IsEnabled,"empty project controls");
        Check(session.Clips.All(c=>session.Selected(c)==null),"all scripts without recordings");
        Check(((Border)v.FindName("Empty")).Visibility==Visibility.Visible,"import guidance");
        Render(v,1064,731,true);Render(v,824,501,true);
        Reject(()=>session.Export(),"all-empty export");
        Check(!Directory.Exists(Path.Combine(root,"sets")),"no empty output");
        Press(read);var stale=reader.Finish;
        Check(reader.Text==data.clips[0].text && stop.IsEnabled,"read selected script");
        Press((Button)v.FindName("Next"));
        Check(reader.Stops==1&&!stop.IsEnabled,"switching stops script");
        Press(read);stale(false);
        Check(stop.IsEnabled,"old callback ignored");
        reader.Finish(false);
        Check(!stop.IsEnabled && note.Text.Contains("unavailable"),"missing Windows voice");
        Press(read);reader.Finish(true);
        Check(!stop.IsEnabled&&reader.Text==data.clips[1].text,"normal completion");
        Press(read);Press(stop);
        Check(reader.Stops==2&&!stop.IsEnabled,"manual stop");
        Check(Directory.GetFileSystemEntries(root).Length==1&&probe.Plays==0,"script preview writes nothing");
        string sample=Path.Combine(root,"My recording.wav");
        var list=(ListBox)v.FindName("Breaks");
        list.SelectedIndex=15;File.WriteAllBytes(sample,Wav(44));ui.Import(sample);
        Check(save.IsEnabled&&session.RecordedCount==1&&!session.HasGeneral,"one news recording");
        Press(save);
        string output=Directory.GetDirectories(Path.Combine(root,"sets")).Single();
        Check(note.Text.Contains("general break"),"news-only warning");
        Check(Directory.GetFiles(output).Length==1&&File.ReadAllBytes(Path.Combine(output,"news-041.pcm"))[0]==44,"news-only renumbered");
        Press(read);Press(Row(v,0,false));
        Check(reader.Stops==3 && probe.Plays==1,"WAV stops script");
        Press(read);Check(probe.Stops==1,"script stops WAV");
        Press(stop);
        list.SelectedIndex=11;File.WriteAllBytes(sample,Wav(12));ui.Import(sample);
        list.SelectedIndex=5;File.WriteAllBytes(sample,Wav(6));ui.Import(sample);
        list.SelectedIndex=13;File.WriteAllBytes(sample,Wav(42));ui.Import(sample);
        Press(Row(v,0,true));
        data.clips.Reverse();
        File.WriteAllText(json,serializer.Serialize(data));
        var reload=new Session(root);
        string set=reload.Export();
        Check(Directory.GetFiles(set).Length==4,"partial set size");
        Check(File.ReadAllBytes(Path.Combine(set,"general-101.pcm"))[0]==6 &&
              File.ReadAllBytes(Path.Combine(set,"general-102.pcm"))[0]==12,"general order from IDs");
        Check(File.ReadAllBytes(Path.Combine(set,"news-041.pcm"))[0]==42 &&
              File.ReadAllBytes(Path.Combine(set,"news-042.pcm"))[0]==44,"news order from IDs");
        string prefs=Path.Combine(root,"choices.json");
        var choices=serializer.Deserialize<Choices>(File.ReadAllText(prefs));
        choices.imports.Remove("news-042");
        File.WriteAllText(prefs,serializer.Serialize(choices));
        Reject(()=>new Session(root).Export(),"vanished pick in otherwise empty slot");
        data.clips[0].id="news-045";
        File.WriteAllText(json,serializer.Serialize(data));
        Reject(()=>new Session(root),"out-of-range ID");
        v.Close();
    }
    private static void Execute(string root){
        string folder=Path.Combine(root,"clips");
        Directory.CreateDirectory(folder);
        string json=Path.Combine(root,"studio.json");
        var data=new Lineup{clips=new List<Clip>()};
        var serializer=new JavaScriptSerializer();
        string[] labels={"Mum on line two","Traffic in the sunshine","Back after the weather","The lunch hour","Studio lights","Hot coffee","Late again","At the drive-through","Request line","Morning shift","Boardwalk traffic","Taking calls","Weekend forecast","Solar power","Changing lanes","One last record"};
        for(int i=0;i<16;i++){
            var c=new Clip{id=Id(i),name=labels[i],text="Mum’s calling on line two, and she has a request. Apparently I’m supposed to call her back.",takes=new List<Take>()};
            data.clips.Add(c);
            for(int t=0;t<(i==1?2:3);t++){
                var take=new Take{name=new[]{"First read","Directed","Late-night read"}[t],file="clips/"+c.id+"-"+t+".wav"};
                c.takes.Add(take);
                File.WriteAllBytes(Path.Combine(root,take.file),Wav(1+i*3+t,38400+2*t,metadata:true));
            }
        }
        File.WriteAllText(json,serializer.Serialize(data));
        var session=new Session(root);
        var first=session.Clips.First();
        Check(session.Clips.Count==16 && session.ExplicitCount==0,"16 untouched breaks");
        Check(session.Clips.All(c=>session.Selected(c)==c.takes[1]),"Directed default");
        Check(session.Audio(first.takes[0]).ToWav().SequenceEqual(Wav(1)),"strip extra RIFF chunk");
        string source=Path.Combine(root,"Outside take.wav");
        foreach(var sample in new[]{Wav(1,9600),Wav(1,1151042),Wav(1,rate:44100),Wav(1,channels:2),Wav(1,type:3),Wav(1,bits:24),Wav(1,9601),new byte[20480],Wav(1).Take(12000).ToArray()}){
            File.WriteAllBytes(source,sample);
            Reject(()=>session.Import(first,source),"bad format or duration");
        }
        Check(!Directory.Exists(Path.Combine(root,"imports")),"invalid imports leave nothing");
        foreach(int size in new[]{9602,1151040}){
            File.WriteAllBytes(source,Wav(52,size));
            Check(Wave.Read(source).Pcm.Length==size,"accept valid boundary");
        }
        File.WriteAllBytes(source,Wav(96,metadata:true));
        var probe=new Probe();
        var ui=new Studio(session,probe,new TestReader());
        var v=ui.View;
        var list=(ListBox)v.FindName("Breaks");
        Check(!v.IsVisible&&list.Items.Count==16,"offscreen list");
        Check(!((Button)v.FindName("Stop")).IsEnabled&&!((Button)v.FindName("Prev")).IsEnabled,"inactive controls");
        Check(((TextBlock)v.FindName("Script")).Text==first.text,"script preview");
        Render(v,1064,731);
        Render(v,824,501);
        Press(Row(v,0,false));Press(Row(v,2,false));
        Check(probe.Plays==2 && probe.Stops==1 && probe.Last==3 && session.ExplicitCount==0,"replace playback without changing choice");
        Press((Button)v.FindName("Stop"));
        Check(probe.Stops==2,"stop playback");
        Press(Row(v,2,true));Press((Button)v.FindName("Next"));
        Check(list.SelectedIndex==1&&((StackPanel)v.FindName("Takes")).Children.Count==2,"two takes");
        Press(Row(v,0,false));Press((Button)v.FindName("Prev"));
        Check(probe.Stops==3&&list.SelectedIndex==0,"switch break stops playback");
        ui.Import(source);
        Check(first.takes.Count==4&&session.Selected(first)==first.takes[2],"import does not overwrite choice");
        File.Delete(source);
        var reload=new Session(root);
        Check(reload.Clips[0].takes.Count==4 && reload.Selected(reload.Clips[0]).name=="Late-night read","picks and import persist");
        Press(Row(v,3,true));
        Press((Button)v.FindName("Export"));
        var sets=Path.Combine(root,"sets");
        var export=Directory.GetDirectories(sets).Single();
        Check(Directory.GetFiles(export).Length==16,"sixteen files");
        for(int i=0;i<16;i++){
            var raw=File.ReadAllBytes(Path.Combine(export,data.clips[i].id+".pcm"));
            Check(raw[0]==(i==0?96:i*3+2)&&raw.Length==(i==0?38400:38402),"raw signed PCM "+i);
        }
        reload=new Session(root);
        Check(reload.Selected(reload.Clips[0]).name.StartsWith("Import"),"imported pick persists");
        Check(export!=reload.Export() && Directory.GetDirectories(sets).Length==2,"new export path");
        File.Delete(Path.Combine(root,reload.Selected(reload.Clips[0]).file));
        Reject(()=>reload.Export(),"missing take");
        Check(Directory.GetDirectories(sets).Length==2,"no partial set");
        data.clips[0].takes[0].file="../escape.wav";
        File.WriteAllText(json,serializer.Serialize(data));
        Reject(()=>new Session(root),"traversal");
        data.clips[0].takes[0].file="clips/first.wav";
        data.clips[0].id=data.clips[1].id;
        File.WriteAllText(json,serializer.Serialize(data));
        Reject(()=>new Session(root),"duplicate ID");
        data.clips.RemoveAt(0);
        File.WriteAllText(json,serializer.Serialize(data));
        Reject(()=>new Session(root),"wrong count");
        v.Close();
    }
    private static void Extra(string root){
        Directory.CreateDirectory(root);
        var data=new Lineup{clips=new List<Clip>()};
        var serializer=new JavaScriptSerializer();
        string manifest=Path.Combine(root,"studio.json");
        for(int i=0;i<16;i++)data.clips.Add(new Clip{id=Id(i),name="Slot "+Id(i),text="This is Vice Air.",takes=new List<Take>()});
        data.clips.Insert(12,new Clip{id="general-113",name="Live on Vice Air",text="Live on Vice Air.",takes=new List<Take>()});
        foreach(int index in new[]{11,12,16}){
            var clip=data.clips[index];
            clip.takes.Add(new Take{name="Preview",file=clip.id+".wav"});
            File.WriteAllBytes(Path.Combine(root,clip.id+".wav"),Wav(index));
        }
        File.WriteAllText(manifest,serializer.Serialize(data));
        var session=new Session(root);
        var ui=new Studio(session,new Probe(),new TestReader());
        var view=ui.View;
        ((ListBox)view.FindName("Breaks")).SelectedIndex=12;
        Check(((TextBlock)view.FindName("Position")).Text.Contains("13 / 17"),"17-slot position");
        Check(((TextBlock)view.FindName("Count")).Text=="3 of 17 recorded","dynamic recorded count");
        Check(((TextBlock)view.FindName("Title")).Text=="Live on Vice Air","extra slot");
        var set=session.Export();
        Check(Directory.GetFiles(set).Length==3&&File.ReadAllBytes(Path.Combine(set,"general-101.pcm"))[0]==11
            &&File.ReadAllBytes(Path.Combine(set,"general-102.pcm"))[0]==12
            &&File.ReadAllBytes(Path.Combine(set,"news-041.pcm"))[0]==16,"partial 17 gap-free numbering");
        view.Close();
        data.clips[12].id="general-114";
        File.WriteAllText(manifest,serializer.Serialize(data));
        Reject(()=>new Session(root),"unknown extra ID");
        data.clips[12].id="general-113";
        data.clips.RemoveAt(0);
        File.WriteAllText(manifest,serializer.Serialize(data));
        Reject(()=>new Session(root),"extra cannot displace a base ID");
    }
    private static void RoundTrip(string path){
        var s=new Session(path);
        var probe=new Probe();
        var ui=new Studio(s,probe,new TestReader());
        var v=ui.View;
        var list=(ListBox)v.FindName("Breaks");
        var export=s.Export();
        Check(s.Clips.Count==28&&Directory.GetFiles(export,"*.pcm",SearchOption.AllDirectories).Length==28,"all recordings");
        for(int i=0;i<s.Clips.Count;i++){
            list.SelectedIndex=i;
            var clip=s.Clips[i];var take=s.Selected(clip);
            var data=s.Audio(take);
            Check(data.Pcm.SequenceEqual(File.ReadAllBytes(Path.Combine(export,take.file.Substring(6)))),clip.name);
            Press(Row(v,0,false));Press((Button)v.FindName("Stop"));
        }
        Check(probe.Plays==28&&probe.Stops==28,"all simulated playback");
        list.SelectedIndex=0;list.ScrollIntoView(list.SelectedItem);
        Render(v,1064,731);
        v.Close();
        var desk=new NinaDesk(path);
        var win=desk.View;
        Check(((Button)win.FindName("Make")).IsEnabled&&!((Button)win.FindName("Write")).IsEnabled,"AI off");
        Press((Button)win.FindName("Keep"));Press((Button)win.FindName("Saved"));
        Check(((ListBox)win.FindName("Lines")).Items.Count>=1,"saved scripts");
        win.Close();
        var fresh=new NinaDesk(path);var body=(FrameworkElement)fresh.View.Content;
        body.Measure(new Size(824,671));body.Arrange(new Rect(0,0,824,671));body.UpdateLayout();
        var shot=new RenderTargetBitmap(824,671,96,96,PixelFormats.Pbgra32);shot.Render(body);
        var png=new PngBitmapEncoder();png.Frames.Add(BitmapFrame.Create(shot));
        using(var f=File.Create(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"desk.png")))png.Save(f);
        fresh.View.Close();
    }
    [STAThread]
    public static int Main(string[] args){
        string parent=AppDomain.CurrentDomain.BaseDirectory;
        string root=Path.GetFullPath(Path.Combine(parent,"fixture-"+Guid.NewGuid().ToString("N")));
        try{
            Scripts(Path.Combine(root,"scripts"));
            Execute(Path.Combine(root,"recorded"));
            Extra(Path.Combine(root,"extra"));
            if(args.Length==2&&args[0]=="--fixture")RoundTrip(args[1]);
            if(args.Length==1&&args[0]=="--speech"){
                var file=Path.Combine(root,"sample.wav");
                NinaDesk.RenderWindows(file,"Let us take it from the top.");
                Check(Wave.Read(file).Seconds>0.1,"speech WAV");
            }
            if(args.Length==1&&args[0]=="--drafts"){
                var drafts=NinaDesk.WriteDrafts("night");
                Check(drafts.Length>0,"local drafts");
                Console.WriteLine("Accepted "+drafts.Length+" local drafts.");
            }
            Console.WriteLine("{0} offline checks passed. No visible windows or audio playback.",count);
            return 0;
        }catch(Exception ex){Console.Error.WriteLine(ex);return 1;}
        finally{if(root.StartsWith(parent,StringComparison.OrdinalIgnoreCase)&&Directory.Exists(root))Directory.Delete(root,true);}
    }
}
