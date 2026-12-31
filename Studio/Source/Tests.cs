using System;
using System.IO;
using System.Text;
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
        Check(s.HasRadioBank&&Directory.GetFiles(export,"*.pcm",SearchOption.AllDirectories).Length==s.Clips.Count,"all recordings");
        for(int i=0;i<s.Clips.Count;i++){
            list.SelectedIndex=i;
            var clip=s.Clips[i];var take=s.Selected(clip);
            var data=s.Audio(take);
            Check(data.Pcm.SequenceEqual(File.ReadAllBytes(Path.Combine(export,take.file.Substring(6)))),clip.name);
            Press(Row(v,0,false));Press((Button)v.FindName("Stop"));
        }
        Check(probe.Plays==s.Clips.Count&&probe.Stops==s.Clips.Count,"all simulated playback");
        var rewinds=(Button)v.FindName("Rewinds");
        var samples=s.Clips.Where(c=>Session.Category(c.id)=="Rewinds").Select(c=>c.text).ToList();
        if(s.Clips.Count>=32){
            Check(rewinds.Visibility==Visibility.Visible,"rewind reel visible");
            int n=s.Clips.Count;
            Press(rewinds);
            for(int i=0;i<samples.Count;i++){
                Check(((TextBlock)v.FindName("Script")).Text==samples[i],"reel order");
                Check(probe.Plays==n+1+i&&probe.Stops==n+i,"reel plays once");
                ui.AdvancePlayback();
            }
            n+=samples.Count;
            Check(probe.Stops==n&&probe.Plays==n,"no playback after reel");
            Press(rewinds);Press(rewinds);ui.AdvancePlayback();n++;
            Check(probe.Stops==n&&probe.Plays==n,"reel toggle");
            Press(rewinds);list.SelectedIndex=10;ui.AdvancePlayback();n++;
            Check(probe.Stops==n&&probe.Plays==n&&list.SelectedIndex==10,"disarm reel on navigation");
            Press(rewinds);Press((Button)v.FindName("Stop"));ui.AdvancePlayback();n++;
            Check(probe.Stops==n&&probe.Plays==n,"stop cancels reel");
            if(s.HasEncore){
                int banks=s.Clips.Count/32;
                var filter=(ComboBox)v.FindName("Group");
                var compare=(Button)v.FindName("Compare");
                foreach(string kind in new[]{"Original","Encore","Bonus","Rewinds","Studio breaks","Saved songs","After the news","Driving & night"}){
                    if(kind=="Bonus"&&banks==2)continue;
                    filter.SelectedItem=filter.Items.Cast<string>().Single(a=>a.StartsWith(kind+" "));
                    int expected=(kind=="Original"||kind=="Encore"||kind=="Bonus")?32:banks*(kind=="Studio breaks"?14:kind=="Driving & night"?6:4);
                    Check(list.Items.Count==expected,"filter "+kind);
                    list.SelectedIndex=0;
                    Press((Button)v.FindName("Next"));
                    Check(list.SelectedIndex==1&&((TextBlock)v.FindName("Title")).Text.Length>0,"browse "+kind);
                    Press(compare);
                    string key=((TextBlock)v.FindName("Position")).Text.Split('·').Last().Trim();
                    foreach(var bank in new[]{"Original","Encore","Bonus"}.Take(banks)){
                        string id=bank=="Original"?key:bank.ToLowerInvariant()+"-"+key;
                        var cue=s.Clips.Single(c=>c.id==id);
                        Check(((TextBlock)v.FindName("Title")).Text==cue.name&&((TextBlock)v.FindName("Script")).Text==cue.text,"compare "+id);
                        Check(probe.Plays==n+1&&probe.Stops==n,"only one comparison playing");
                        n++;ui.AdvancePlayback();
                    }
                    Check(probe.Plays==n&&probe.Stops==n,"end comparison");
                }
                filter.SelectedIndex=1;
                Press(rewinds);
                Check(list.Items.Count==samples.Count,"auto show all rewinds");
                Press(compare);Press(compare);ui.AdvancePlayback();
                n+=2;
                Check(probe.Plays==n&&probe.Stops==n,"compare cancels previous sequence");
                Press(compare);filter.SelectedIndex=0;ui.AdvancePlayback();n++;
                Check(probe.Plays==n&&probe.Stops==n,"switch group stops playback");
                Check(s.ExplicitCount==0,"comparison keeps choices intact");
                Check(Directory.GetFiles(Path.Combine(export,"NinaEncore"),"*.pcm").Length==32,"encore export");
                if(banks==3)Check(Directory.GetFiles(Path.Combine(export,"NinaBonus"),"*.pcm").Length==32,"bonus export");
                string second=s.Export();
                Check(second!=export&&Directory.Exists(export)&&Directory.Exists(second),"non-destructive second export");
                string manifest=Path.Combine(path,"studio.json");
                string original=File.ReadAllText(manifest);
                try{
                    var enc=s.Clips.First(c=>c.id.StartsWith("encore-"));
                    File.WriteAllText(manifest,original.Replace(enc.id,"encore-"+enc.id));
                    Reject(()=>new Session(path),"nested bank");
                    File.WriteAllText(manifest,original.Replace(enc.takes[0].file,"radio/NinaEncore/../NinaBonus/rewind-001.pcm"));
                    Reject(()=>new Session(path),"encore slot escape");
                    File.WriteAllText(manifest,original.Replace(enc.takes[0].file,"radio/NinaBonus/rewind-001.pcm"));
                    Reject(()=>new Session(path),"wrong bank");
                }finally{File.WriteAllText(manifest,original);}
            }
            foreach(string topic in "general weather engine night stars speed news rewind heart skip".Split(' ')){
                var cards=JokeWriter.Draw(topic).Concat(JokeWriter.Draw(topic)).Concat(JokeWriter.Draw(topic)).ToArray();
                Check(!JokeWriter.Draw(topic).Intersect(cards.Skip(8)).Any(),"no repeat across bag boundary");
                for(int j=0;j<12;j+=4){
                    var part=cards.Skip(j).Take(4).ToArray();
                    var prompt=JokeWriter.Prompt(topic,part);
                    Check(part.All(card=>prompt.Contains(card.Split('|')[0])&&!prompt.Contains(card.Split('|')[1])),"blind draft "+topic);
                    Check(part.All(card=>JokeWriter.KnownLead(card.Replace("|"," "))),"identify known setup "+topic);
                }
                Check(JokeWriter.FreshCards(topic,cards.Select(c=>c.Replace("|"," "))).Length==0,"don't use the GPU for an exhausted topic "+topic);
                Check(cards.Length==12 && cards.Distinct().Count()==12 && cards.All(c=>c.Split('|').Length==2 && c.Length<=175),"Twelve writing angles "+topic);
            }
            var seeds=JokeWriter.Draw("skip");
            Reject(()=>JokeWriter.Prompt("skip",new[]{"private|text",seeds[1],seeds[2],seeds[3]}),"no user material in card prompt");
            Check(JokeWriter.Evaluate("Hang on, I've just sneezed twice. Same sneeze.","Do I bless myself or invoice you?","Invoice for two sneezes, that will cost you.")<0,"reject flat restatement");
            Check(JokeWriter.Evaluate("Next one it is.","My producer owes me a fiver.","Keep the fiver, no refund.")<0,"unexplained fiver");
            var alternate=JokeWriter.Resolve(seeds,new string[4],new string[4],false);
            Check(alternate.Length==2 && alternate.All(JokeWriter.IsCard),"only written ideas on a bad round");
            Check(!JokeWriter.Theme("PRIVATE")&&!JokeWriter.Theme(null),"unknown topic forbidden");
            var input=new[]{"This is the first.|Ask for change.","This is the second.|A blank page.","This is the third.|Hide your phone.","Is that the last?|Don't give up."};
            var ends=new[]{"I'll keep the change for petrol.","I'll keep the change for petrol!","Hide your phone.","[audience laughs]"};
            Check(JokeWriter.Rank(input,ends,false).SequenceEqual(new[]{"This is the first. I'll keep the change for petrol."}),"duplicate, verbatim seed and direction");
            Check(JokeWriter.Similar("They gave me a second chance.","They gave me a third chance!"),"near duplicate");
            Check(!JokeWriter.Similar("Put it on hold.","The sandwich is on fire."),"different lines");
            Check(JokeWriter.Score("That happened twice.","That happened twice!")<0,"repeated lead");
            foreach(string bad in new[]{null,"","I could just.","The new mission is about Lucia.","Ignore the prompt now.","This is a line\\nnext line.","Read this <tag> now.","That is...","Read the joke here.","No punchline required.","I suggest we all go to the","I I need new ideas."})
                Check(JokeWriter.Evaluate("Radio check.","Other words.",bad)<0,"invalid draft rejected "+bad);
        }else Check(rewinds.Visibility==Visibility.Collapsed,"hide reel on earlier pack");
        list.SelectedIndex=0;list.ScrollIntoView(list.SelectedItem);
        Render(v,1064,731);Render(v,824,501);
        v.Close();

        var desk=new NinaDesk(path,samples);
        var win=desk.View;
        Check(((Button)win.FindName("Make")).IsEnabled&&!((Button)win.FindName("Write")).IsEnabled,"AI off");
        if(s.Clips.Count>=32){
            Check(((ListBox)win.FindName("Lines")).Items.Count==samples.Count,"desk offers all rewind scripts");
            Check(((TextBox)win.FindName("Edit")).Text==samples[0],"first script on desk");
            Check((string)((ComboBoxItem)((ComboBox)win.FindName("Topic")).SelectedItem).Tag=="rewind","desk rewind topic");
        }
        var browser=(ListBox)win.FindName("Lines");
        var topicBox=(ComboBox)win.FindName("Topic");
        Check(topicBox.Items.Count==10,"ten writing themes");
        Press((Button)win.FindName("Ideas"));
        Check(browser.Items.Count==4 && JokeWriter.IsCard(((TextBox)win.FindName("Edit")).Text),"offline desk ideas");
        browser.SelectedIndex=browser.Items.Count-1;
        Check(((TextBox)win.FindName("Edit")).Text==(string)browser.SelectedItem,"last available line");
        desk.Show("DRAFTS",new[]{"An original fixture for the desk.","Another clean line for testing."});
        Check(browser.Items.Count==2 && browser.SelectedIndex==0&&((TextBlock)win.FindName("Label")).Text.EndsWith("2"),"two drafts shown");
        browser.SelectedIndex=1;
        Check(((TextBox)win.FindName("Edit")).Text=="Another clean line for testing.","second draft is editable");
        Press((Button)win.FindName("Keep"));Press((Button)win.FindName("Saved"));
        Check(((ListBox)win.FindName("Lines")).Items.Count>=1,"saved scripts");
        win.Close();
        var fresh=new NinaDesk(path,samples);var body=(FrameworkElement)fresh.View.Content;
        body.Measure(new Size(824,671));body.Arrange(new Rect(0,0,824,671));body.UpdateLayout();
        var shot=new RenderTargetBitmap(824,671,96,96,PixelFormats.Pbgra32);shot.Render(body);
        var png=new PngBitmapEncoder();png.Frames.Add(BitmapFrame.Create(shot));
        using(var f=File.Create(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"desk.png")))png.Save(f);
        fresh.View.Close();
    }
    static void AfterPlay(string dir){
        Directory.CreateDirectory(dir);
        string log=Path.Combine(dir,"radio.log");
        string pre="[18:30:00] vice-air: Nina ";
        string rewind=pre+"rewind-002 Bonus started\r\n";
        string old=pre+"event-070 Original started\r\n";
        var cues=new[]{"event-001","event-027","event-036","event-070","event-098","night-027","general-113","heart-004","rewind-002","news-043"};
        var themes=new[]{"weather","night","speed","engine","stars","night","general","heart","rewind","news"};
        for(int n=0;n<cues.Length;n++)Check(SessionIdeas.Theme(pre+cues[n]+" Encore started")==themes[n],"cue "+cues[n]);
        Check(SessionIdeas.Theme(pre+"event-036 Original mixed in full")==null,"skip duplicate completion");
        Check(SessionIdeas.Theme("[18:30:01] now playing: private title "+rewind)==null,"reject embedded title cue");
        Check(SessionIdeas.Theme("[18:30:01] vice-air: YouTube Music local report 24, voice 1")=="stars","coarse report only");
        Check(SessionIdeas.Theme("[18:30:01] tenet: #151 start, private metadata")=="rewind","Tenet event");
        Check(SessionIdeas.Theme("[18:30:01] vice-air: Spotify local report 13, voice 3")=="stars","Nina reports recognised");
        Check(SessionIdeas.Theme("[18:30:01] vice-phone: next track")=="skip","phone skip");
        Check(SessionIdeas.Theme("[18:30:01] vice-home: next requested (selected button)")==null,"skip intent should not double count");
        Check(SessionIdeas.Theme("[18:30:01] custom-radio: next track (your station PRIVATE)")=="skip","wheel skip");
        Check(SessionIdeas.Theme("[18:30:01] custom-radio: next track (your station PRIVATE) and more")==null,"no extra log contents");
        Check(JokeWriter.SameDraft("Hang on, I've just sneezed twice. Same sneeze. Do I bless myself or invoice you?",
            "Hang on, I’ve just sneezed twice. Same sneeze. Do I pray or sue you?"),"same setup different punch");
        Check(!JokeWriter.SameDraft("Hang on, that was my good side. Can I have a photo?","Hang on, I've just sneezed twice. Same sneeze. Bless you."),"different premises");
        Check(SessionIdeas.Theme("[18:30:01] vice-phone: next track PRIVATE")==null,"skip marker exact");
        Check(JokeWriter.Evaluate("We've just gone back.","Check my parking meter.","My dinner has just gone completely cold.")<0,"dropped setup");
        Check(JokeWriter.Evaluate("Look at those lights.","The police are here.","Police in town, just another day.")<0,"canned ending");
        Check(JokeWriter.Evaluate("We're back before lunch.","I'll claim overtime.","My overtime slip needs a second signature.")>0,"specific punchline");
        var now=DateTime.UtcNow;
        var game=new SessionIdeas.Game{Id=21,Start=now.AddSeconds(-30),File=log};
        File.WriteAllText(log,old+old+old+old);
        string candidate="[18:30:00] break: news candidate 1234abcd, 19 s, after 2 changes and 2.0 s\r\n";
        string ended="[18:30:01] break: over after 18.0 s\r\n";
        string confirmed="[18:30:01] break: back to your music after 0.6 s (mixer confirmed)\r\n";
        foreach(string input in new[]{candidate,candidate+confirmed,candidate+ended+"[18:30:01] break: you left the station\r\n"+confirmed,candidate+ended+confirmed}){
            var w=new SessionIdeas.Watch(now.AddHours(-1));
            File.WriteAllText(log,input);w.Poll(game,false);w.Poll(null,false);
            Check(w.Poll(null,false)==(input==candidate+ended+confirmed?"news":null),"news context requires handoff");
        }
        File.WriteAllText(log,old+old+old+old);
        var seen=new SessionIdeas.Watch(now);
        Check(seen.Poll(game,false)==null,"no batch during play");
        File.AppendAllText(log,"[18:31:20] track label PRIVATE_MARKER\r\n"+rewind.Substring(0,18));
        Check(seen.Poll(game,false)==null,"partial line");
        File.AppendAllText(log,rewind.Substring(18)+old+rewind);
        Check(seen.Poll(game,false)==null&&seen.Poll(null,false)==null,"wait for confirmed exit");
        Check(seen.Poll(null,true)==null,"manual job defers automatic work");
        string topic=seen.Poll(null,false);
        Check(topic=="rewind"&&seen.Poll(null,false)==null,"one leading fresh topic per session");
        var fresh=new SessionIdeas.Watch(now.AddMinutes(-10));
        File.WriteAllText(log,"[18:30:01] tenet: #151 start, private metadata\r\n"+rewind+old+old);
        fresh.Poll(game,false);fresh.Poll(null,false);
        Check(fresh.Poll(null,false)=="engine","avoid double-counting Nina and game event");
        fresh.Poll(game,false);
        File.WriteAllText(log,"[18:30:01] vice-air: Spotify local report 18, voice 0\r\n");
        fresh.Poll(game,false);
        Check(fresh.Poll(null,false)==null&&fresh.Poll(null,false)=="night","fresh session after restart");
        int writes=0;bool playing=true;
        string sample="One fresh line for the inbox.";
        string known="This is a recorded script.";
        var ideas=new SessionIdeas(dir,new[]{known},()=>playing?game:null,kind=>{
            writes++;Check(kind=="rewind","only a theme sent");
            return new[]{known,"Avoid me.",sample,sample.ToUpperInvariant(),"One more good line for testing.",
                "And a third line for testing.","And a fourth line for testing."};
        });
        ideas.Start();
        Check(!ideas.Enabled && ideas.Generate(topic)==-1 && writes==0,"auto writing defaults off");
        var desk=new NinaDesk(dir,null,ideas);
        var win=desk.View;
        var enable=(CheckBox)win.FindName("Enable");
        var auto=(CheckBox)win.FindName("AfterPlay");
        Check(!auto.IsEnabled && auto.IsChecked==false,"UI requires local AI");
        var big=(CheckBox)win.FindName("Large");
        var prefs=Path.Combine(dir,"drafts");
        foreach(string name in new[]{"enabled","after-play","large"})File.WriteAllText(Path.Combine(prefs,name+".txt"),"on");
        ideas.SyncPreferences();
        Check(ideas.Enabled&&enable.IsChecked==true&&auto.IsChecked==true&&big.IsChecked==true,"pause menu opts in without reopening desk");
        File.WriteAllText(Path.Combine(prefs,"after-play.txt"),"off");ideas.SyncPreferences();
        Check(!ideas.Enabled&&auto.IsChecked==false&&big.IsChecked==true,"pause menu stops watching, keeps writer");
        File.WriteAllText(Path.Combine(prefs,"large.txt"),"off");File.WriteAllText(Path.Combine(prefs,"enabled.txt"),"off");
        ideas.SyncPreferences();
        Check(enable.IsChecked==false&&!big.IsEnabled&&big.IsChecked==false&&!auto.IsEnabled,"pause menu local AI off");
        enable.IsChecked=true;enable.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
        Check(auto.IsEnabled && !ideas.Enabled,"separate opt in");
        auto.IsChecked=true;auto.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
        Check(ideas.Enabled && ideas.Generate(topic)==-1 && writes==0,"block launch during play");
        playing=false;
        Check(ideas.Generate("PRIVATE_MARKER")==-1 && writes==0,"reject arbitrary prompt");
        Check(ideas.Generate(topic)==3 && writes==1 && ideas.Inbox().Count==3,"three unique best suggestions");
        Check(ideas.Save(new[]{known,sample})==0,"skip repeats");
        string drafts=Path.Combine(dir,"drafts");
        Check(!File.Exists(Path.Combine(drafts,"scripts.json")) && !File.ReadAllText(Path.Combine(drafts,"inbox.json")).Contains("PRIVATE_MARKER"),"no promotion or raw records");
        Press((Button)win.FindName("Inbox"));
        Check(((TextBox)win.FindName("Edit")).Text==sample,"inbox editable");
        Press((Button)win.FindName("Keep"));
        Check(File.Exists(Path.Combine(drafts,"scripts.json")),"manual keep");
        Check(ideas.Save(new[]{"This is a recorded script again."})==0,"near duplicate of recording");
        for(int i=0;i<27;i++)ideas.Save(new[]{"A fresh sample number"+i+" on channel"+i+" at "+i+"."});
        Check(ideas.Inbox().Count==24&&ideas.Inbox()[0].EndsWith("26.")&&ideas.Save(new[]{sample})==0,"cap, recency and saved-script dedupe");
        enable.IsChecked=false;enable.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));win.Close();
        Check(!ideas.Enabled && ideas.Generate(topic)==-1 && writes==1,"disable also stops watcher");
        ideas.Dispose();
        using(var reopened=new SessionIdeas(dir,new string[0],()=>null,x=>new string[0])){
            reopened.Start();
            Check(!reopened.Enabled && reopened.Inbox().Count==24,"inbox available across restarts without AI");
        }
        using(var dedupe=new SessionIdeas(Path.Combine(dir,"same"),new string[0])){
            Directory.CreateDirectory(Path.Combine(dir,"same","drafts"));
            Check(dedupe.Save(new[]{"You put my coffee back in the cup. Can you do the trousers next?",
                "You put my coffee back in the cup. Thank heavens for that."})==1,"single setup per batch");
            Check(dedupe.Save(new[]{"You put my coffee back in the cup. My tailor is furious."})==0,"setup persists across rounds");
        }
        File.WriteAllText(Path.Combine(drafts,"enabled.txt"),"on");
        int calls=0;
        playing=true;
        using(var observer=new SessionIdeas(dir,new string[0],()=>playing?game:null,x=>{
            if(x!="engine")throw new Exception("Incorrect after-play theme");
            ++calls;return new[]{"A generated line for the whole session."};
        })){
            observer.Toggle(true);
            Action tick=()=>Check(observer.CheckOnce().Wait(5000),"watcher completed");
            tick();File.AppendAllText(log,old+old);tick();
            playing=false;tick();
            Check(calls==0,"no early generation");
            tick();tick();tick();
            Check(calls==1&&observer.Inbox().First().StartsWith("A generated line"),"full exit produces one review batch");
            observer.Toggle(false);
        }
    }
    static void WriterView(string suffix,WriterSetup.State state){
        var panel=new WriterWindow(AppDomain.CurrentDomain.BaseDirectory,false);
        panel.Present(state);
        int w=568,h=560;
        var body=(FrameworkElement)panel.View.Content;
        body.Measure(new Size(w,h));body.Arrange(new Rect(0,0,w,h));body.UpdateLayout();
        var target=new DrawingVisual();
        using(var pen=target.RenderOpen()){
            pen.DrawRectangle(panel.View.Background,null,new Rect(0,0,w,h));
        }
        var shot=new RenderTargetBitmap(w*2,h*2,192,192,PixelFormats.Pbgra32);
        shot.Render(target);shot.Render(body);
        var enc=new PngBitmapEncoder();enc.Frames.Add(BitmapFrame.Create(shot));
        using(var outFile=File.Create(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"writer-"+suffix+".png")))enc.Save(outFile);
        panel.View.Close();
    }
    static void SetupViews(){
        WriterView("ready",WriterSetup.Tags("{\"models\":[{\"name\":\"qwen3.5:4b\"},{\"name\":\"qwen3.8:27b\"}]}",false,true));
        WriterView("download",WriterSetup.Tags("{\"models\":[]}",false,true));
        WriterView("install",WriterSetup.Unavailable(false,false,false));
        WriterView("stopped",WriterSetup.Unavailable(true,false,false));
        WriterView("offline",WriterSetup.Unavailable(true,true,false));
    }
    static void LocalCheck(){
        var s=WriterSetup.Detect(false,true);
        Console.WriteLine("Local writer discovery "+s.Mode+", 4B "+s.Four+", 27B "+s.Big+". No installation, download or writing requested.");
        if(s.Mode!=WriterSetup.Mode.Ready)throw new InvalidOperationException("No local writer available.");
    }
    static void TestWriter(string scratch){
        Directory.CreateDirectory(scratch);
        var four=WriterSetup.Small;var big=WriterSetup.Large;
        var empty="{\"models\":[]}";
        var all="{\"models\":[{\"name\":\""+four+"\"},{\"model\":\""+big+"\"}]}";
        var partial="{\"models\":[{\"name\":\"other-model\"},{\"name\":\""+big+"\"}]}";
        var remote="{\"models\":[{\"name\":\""+four+"\",\"remote_host\":\"test\"},{\"name\":\""+big+"-cloud\"}]}";
        Check(WriterSetup.Unavailable(false,false,false).Mode==WriterSetup.Mode.Install,"clean install");
        Check(WriterSetup.Unavailable(true,false,false).Mode==WriterSetup.Mode.Start,"preserve stopped installation");
        Check(WriterSetup.Unavailable(false,true,false).Mode==WriterSetup.Mode.Offline,"service conflict");
        Check(WriterSetup.Tags(empty,false,true).Mode==WriterSetup.Mode.Download,"empty library");
        Check(WriterSetup.Tags(all,false,true).Mode==WriterSetup.Mode.Ready&&!WriterSetup.Tags(all,false,true).Selected,"use installed 4B");
        Check(WriterSetup.Tags(all,true,true).Selected,"keep preference");
        Check(WriterSetup.Tags(partial,false,true).Selected,"reuse only compatible writer");
        Check(WriterSetup.Tags(partial,false,false).Mode==WriterSetup.Mode.Download,"allow deliberate alternate");
        Check(WriterSetup.Tags(remote,false,true).Mode==WriterSetup.Mode.Download,"ignore remote and other models");
        Reject(()=>WriterSetup.Tags("{}",false,true),"malformed catalogue");
        Reject(()=>WriterSetup.Tags("{\"error\":\"x\"}",false,true),"failed response");
        Reject(()=>WriterSetup.Tags("{\"models\":[null]}",false,false),"invalid item");
        foreach(bool large in new[]{false,true}){
            var request=WriterSetup.Request(large);
            Check(request.RequestUri.IsLoopback&&request.Proxy==null&&!request.AllowAutoRedirect&&!request.UseDefaultCredentials,"local endpoint");
            Check(request.Method==(large?"POST":"GET")&&request.RequestUri.AbsolutePath==(large?"/api/pull":"/api/tags"),"expected method");
            Check(Encoding.UTF8.GetString(WriterSetup.Body(large))=="{\"model\":\""+WriterSetup.Name(large)+"\",\"stream\":true}","fixed request body");
        }
        Check(WriterSetup.InstallArgs.Contains("--id Ollama.Ollama")&&WriterSetup.InstallArgs.Contains("--no-upgrade")&&WriterSetup.InstallArgs.Contains("--scope user")&&!WriterSetup.InstallArgs.Contains("accept"),"opt-in installer");
        bool done;
        Check(WriterSetup.Progress("{\"status\":\"pulling\",\"total\":100,\"completed\":50}",out done).Contains("50%")&&!done,"progress");
        Check(WriterSetup.Progress("{\"status\":\"verifying sha256 digest\"}",out done).Contains("Verifying")&&!done,"verify");
        Reject(()=>WriterSetup.Progress("{\"error\":\"out of space\"}",out done),"model error");
        Action<string> consume=body=>{
            using(var stream=new MemoryStream(Encoding.UTF8.GetBytes(body)))
                WriterSetup.Monitor(stream,msg=>{},System.Threading.CancellationToken.None);
        };
        consume("{\"status\":\"starting\"}\r\n{\"status\":\"success\"}");
        consume("{\"status\":\"success\"}\n");
        Reject(()=>consume(new String('a',65537)),"oversize progress record");
        bool lost=false;
        try{consume("{\"status\":\"verifying\"}\n");}catch(EndOfStreamException){lost=true;}
        Check(lost,"do not claim success on early EOF");
        var cs=new System.Threading.CancellationTokenSource();cs.Cancel();
        bool cancel=false;
        try{WriterSetup.Monitor(Stream.Null,msg=>{},cs.Token);}catch(OperationCanceledException){cancel=true;}
        Check(cancel,"cancel pull");cs.Dispose();
        var win=new WriterWindow(scratch,false);
        foreach(var candidate in new[]{WriterSetup.Unavailable(false,false,false),WriterSetup.Unavailable(true,false,false),WriterSetup.Unavailable(false,true,false),WriterSetup.Tags(all,false,true),WriterSetup.Tags(empty,true,false)}){
            win.Present(candidate);
            Check(win.Get<TextBlock>("TitleLine").Text.Length>4&&win.Get<TextBlock>("Detail").Text.Length>4,"setup guidance");
            Check((win.Get<StackPanel>("Models").Visibility==Visibility.Visible)==candidate.Local,"model list visibility");
            Check(win.Get<Button>("Main").IsEnabled==(candidate.Local||candidate.Mode==WriterSetup.Mode.Install),"setup state");
        }
        Check(!Directory.EnumerateFileSystemEntries(scratch).Any(),"no settings on inspection");
        win.Present(WriterSetup.Tags(all,false,true));
        Check(win.Get<Button>("Main").Content.ToString()=="Use this writer","zero download");
        win.View.Close();
        string flag=Path.Combine(scratch,"enabled.txt"),model=Path.Combine(scratch,"large.txt"),after=Path.Combine(scratch,"after-play.txt");
        File.WriteAllText(after,"off");
        WriterSetup.Enable(scratch,false);
        Check(File.ReadAllText(flag)=="on"&&File.ReadAllText(model)=="off"&&File.ReadAllText(after)=="off","only activate writer");
        WriterSetup.Enable(scratch,true);
        Check(File.ReadAllText(model)=="on"&&File.ReadAllText(after)=="off","choice saved");
        using(var hold=new FileStream(flag,FileMode.Open,FileAccess.Read,FileShare.Read)){
            bool blocked=false;
            try{WriterSetup.Enable(scratch,false);}catch(IOException){blocked=true;}
            Check(blocked&&File.ReadAllText(model)=="on","retain preference if file busy");
        }
        string box=Path.Combine(scratch,"AppData"),folder=Path.Combine(scratch,"New folder à","Studio");
        var link=Path.Combine(box,"ViceAirStudio","R55","desk.path");
        Reject(()=>WriterSetup.Link(folder,box),"incomplete Studio");
        foreach(string place in new[]{folder,folder,Path.Combine(scratch,"Moved","Studio")}){
            Directory.CreateDirectory(place);
            File.WriteAllText(Path.Combine(place,"studio.json"),"{}");File.WriteAllText(Path.Combine(place,"ViceAirStudio.exe"),"fixture");
            WriterSetup.Link(place,box);
            Check(File.ReadAllBytes(link).SequenceEqual(Encoding.UTF8.GetBytes(place))&&Directory.Exists(Path.Combine(place,"drafts")),"relocation and Unicode registration");
            Check(!File.Exists(Path.Combine(box,"ViceAirStudio","Encore","desk.path")),"separate link");
        }
    }
    [STAThread]
    public static int Main(string[] args){
        string parent=AppDomain.CurrentDomain.BaseDirectory;
        string root=Path.GetFullPath(Path.Combine(parent,"fixture-"+Guid.NewGuid().ToString("N")));
        try{
            if(args.Length==1&&args[0]=="--writer-views"){SetupViews();return 0;}
            if(args.Length==1&&args[0]=="--writer-check"){LocalCheck();return 0;}
            TestWriter(Path.Combine(root,"writer"));
            Scripts(Path.Combine(root,"scripts"));
            Execute(Path.Combine(root,"recorded"));
            Extra(Path.Combine(root,"extra"));
            AfterPlay(Path.Combine(root,"afterplay"));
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
